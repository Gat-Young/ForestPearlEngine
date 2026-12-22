//Windows.h 의 min / max 매크로가 std::min / std::max 와 충돌하지 않도록
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "FPAssetLoadingSystem.h"
#include "Renderers/RenderingDevice.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include "FPAssetLoader.h"
#include "Utility/FPSystemTimer.h"
#include "Utility/FPLogSystem.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <Windows.h>

namespace
{
	//FBX 파일 중복 확인 Key : Owner + 정규화한 파일 경로 (Windows 파일 시스템은 대소문자를 구분하지 않으므로 소문자로 통일)
	std::string MakeFbxKey(AssetOwner Owner, const std::string& FilePath)
	{
		std::string Normalized = std::filesystem::path(FilePath).lexically_normal().generic_string();
		std::transform(Normalized.begin(), Normalized.end(), Normalized.begin(), [](unsigned char C) { return static_cast<char>(std::tolower(C)); });

		std::string Key;
		Key.push_back(static_cast<char>('0' + static_cast<int>(Owner)));
		Key.push_back(':');
		Key.append(Normalized);
		return Key;
	}

	std::chrono::steady_clock::time_point MakeDeadline(float BudgetMs)
	{
		return std::chrono::steady_clock::now() + std::chrono::microseconds(static_cast<long long>(BudgetMs * 1000.0f));
	}

	void WriteLogLine(const std::string& Text)
	{
		std::cout << Text << std::endl;
		FPLogSystem::Get().WriteLog(Text);
	}
}

FPAssetLoadingSystem::~FPAssetLoadingSystem()
{
	Finalize();
}

void FPAssetLoadingSystem::Initialize()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	Settings = AssetLoader->GetLoadingSettings();

	if (Settings.WorkerThreadCount < 1) Settings.WorkerThreadCount = 1;
	if (Settings.FrameBudgetMs < 1.0f) Settings.FrameBudgetMs = 1.0f;
	if (Settings.MaxRegisterPerTick < 1) Settings.MaxRegisterPerTick = 1;
	if (Settings.MaxCompletedCount < 1) Settings.MaxCompletedCount = 1;

	Stage = FPAssetLoadingStage::Idle;
	bLoadingError = false;
}

const char* FPAssetLoadingSystem::GetStageName() const
{
	switch (Stage)
	{
	case FPAssetLoadingStage::Idle:				return "Idle";
	case FPAssetLoadingStage::RegisteringAssets:	return "Registering assets";
	case FPAssetLoadingStage::LoadingModels:		return "Loading models";
	case FPAssetLoadingStage::CreatingResources:	return "Creating resources";
	case FPAssetLoadingStage::Finalizing:			return "Finalizing";
	case FPAssetLoadingStage::Completed:			return "Completed";
	case FPAssetLoadingStage::Failed:				return "Failed";
	case FPAssetLoadingStage::Cancelled:			return "Cancelled";
	}
	return "";
}

////////////////////////////
//
// 시작 / 종료
//
bool FPAssetLoadingSystem::StartLoading()
{
	if (IsLoading()) return false;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	StartTime = std::chrono::steady_clock::now();
	bCancelRequested = false;
	bLoadingError = false;
	FirstError.clear();
	bRegistrationDone = false;
	bJobsBuilt = false;
	CreateJobs.clear();
	CreateJobCursor = 0;
	FbxRecords.clear();
	FbxTaskTotal = 0;
	FbxTaskDone = 0;
	TextureRecords.clear();
	TextureTaskTotal = 0;
	TextureTaskDone = 0;
	TextureJobsPending = 0;
	bTextureArrayJobsAdded = false;
	WorkerTextureTotalMs = 0.0;
	TextureFallbackCount = 0;
	FailedTaskCount = 0;
	AssetWarningCount = 0;
	CompletedTaskCount = 0;
	TotalTaskCount = 0;
	Progress = 0.0f;
	WorkerFbxTotalMs = 0.0;
	RegistrationMs = 0.0;
	TickCount = 0;
	AssetManager->ResetAssetCreateStats();

	if (!Settings.bAsync)
	{
		RunSynchronousLoading();
		return !bLoadingError;
	}

	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	RegistrationTotal = AssetLoader->GetTotalLoadEntryCount();
	RegistrationDone = AssetLoader->GetRegisteredLoadEntryCount();

	//비동기 Loading 이 진행되는 동안 Device 소실 복구가 아직 만들지 않은 Asset 을 한꺼번에 만들지 않도록 함
	AssetManager->SetAsyncLoadingActive(true);

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		bShutdown = false;
		bPaused = false;
		PendingTaskQueue.clear();
		CompletedTaskQueue.clear();
		PendingTextureQueue.clear();
		CompletedTextureQueue.clear();
		CompletedQueueBytes = 0;
		RunningTaskCount = 0;
	}

	for (unsigned int i = 0; i < Settings.WorkerThreadCount; ++i)
	{
		Workers.emplace_back(&FPAssetLoadingSystem::WorkerMain, this);
	}
	bWorkersStarted = true;

	Stage = FPAssetLoadingStage::RegisteringAssets;

	WriteLogLine("[FPAssetLoadingSystem] Loading 시작 : Worker Thread " + std::to_string(Settings.WorkerThreadCount) + "개 / Frame Budget " + std::to_string(Settings.FrameBudgetMs) + "ms / Manifest 항목 " + std::to_string(RegistrationTotal) + "개");
	return true;
}

void FPAssetLoadingSystem::RequestCancel()
{
	bCancelRequested = true;

	if (IsLoading())
	{
		Stage = FPAssetLoadingStage::Cancelled;
	}

	//대기 중인 Worker Thread 를 깨워 종료 조건을 확인하게 함
	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		PendingTaskQueue.clear();
		PendingTextureQueue.clear();
	}
	WorkerCV.notify_all();
}

void FPAssetLoadingSystem::StopWorkers(bool bCancelRunningTasks)
{
	if (bCancelRunningTasks) bCancelRequested = true;

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		bShutdown = true;
		PendingTaskQueue.clear();
		PendingTextureQueue.clear();
	}
	WorkerCV.notify_all();

	//Loading 완료 · 실패 · 종료 시 한 번만 join (정상 Loading 중에는 프레임마다 호출하지 않음)
	for (std::thread& Worker : Workers)
	{
		if (Worker.joinable()) Worker.join();
	}
	Workers.clear();
	bWorkersStarted = false;
}

void FPAssetLoadingSystem::PauseWorkers()
{
	std::unique_lock<std::mutex> Lock(QueueMutex);
	bPaused = true;

	//실행 중인 Task 가 모두 끝날 때까지 대기 (Worker 는 끝낼 때 notify_all)
	WorkerCV.wait(Lock, [this]() { return RunningTaskCount == 0; });
}

void FPAssetLoadingSystem::ResumeWorkers()
{
	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		bPaused = false;
	}
	WorkerCV.notify_all();
}

void FPAssetLoadingSystem::DiscardWorkerGpuResults()
{
	{
		std::lock_guard<std::mutex> Lock(QueueMutex);

		for (FPTextureLoadResult& Result : CompletedTextureQueue)
		{
			if (Result.Data.Kind == FPTextureCpuData::EKind::GpuReady && Result.Data.ShaderResourceView != nullptr)
			{
				static_cast<IUnknown*>(Result.Data.ShaderResourceView)->Release();
			}

			Result.Data = FPTextureCpuData{};
		}
	}

	static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->DiscardPrecreatedTextures();
}

void FPAssetLoadingSystem::Finalize()
{
	if (bWorkersStarted || !Workers.empty())
	{
		StopWorkers(IsLoading());
	}

	//Queue 를 비우기 전에 Worker 가 만든 GPU 객체부터 해제 (Worker 는 위에서 모두 종료되었으므로 이후 등록은 없음)
	if (FPGameInstance::Get().GetAssetManager() != nullptr) DiscardWorkerGpuResults();

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		PendingTaskQueue.clear();
		CompletedTaskQueue.clear();
		PendingTextureQueue.clear();
		CompletedTextureQueue.clear();
		CompletedQueueBytes = 0;
	}

	if (FPGameInstance::Get().GetAssetManager() != nullptr)
	{
		static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->SetAsyncLoadingActive(false);
	}
}

////////////////////////////
//
// Worker Thread
//
// CPU 데이터만 만든다 : FPAssetManager 의 공유 Map · RenderingDevice · Renderer 에 접근하지 않음
//   - FBX Task     : FBX 읽기 + Mesh 변환
//   - Texture Task : DDS 파일 읽기 / WIC 디코딩
//
void FPAssetLoadingSystem::WorkerMain()
{
	//WIC 디코딩을 위해 이 Thread 의 COM 초기화 (Thread 마다 필요)
	const HRESULT CoResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	for (;;)
	{
		enum class EWork { None, Fbx, Texture };
		EWork Work = EWork::None;

		FPFbxLoadTask FbxTask;
		FPTextureLoadTask TextureTask;

		{
			std::unique_lock<std::mutex> Lock(QueueMutex);

			//시작할 수 있는 작업이 있을 때까지 대기 (Main Thread 가 완료 Queue 를 소비하거나 새 Task 가 들어오면 깨어남). Busy Waiting 없음
			//  FBX     : 완료 Queue 에 자리가 있을 때만 (개수 · CPU 데이터 크기 한도)
			//  Texture : 크기 한도 안에서 (작고 많아서 개수 한도는 따로 둠)
			auto CanStartFbx = [this]()
			{
				if (PendingTaskQueue.empty()) return false;
				if (CompletedTaskQueue.empty()) return true;
				return (CompletedTaskQueue.size() + RunningTaskCount) < Settings.MaxCompletedCount && CompletedQueueBytes < Settings.MaxCompletedBytes;
			};

			auto CanStartTexture = [this]()
			{
				if (PendingTextureQueue.empty()) return false;
				if (CompletedTextureQueue.empty()) return true;
				return CompletedTextureQueue.size() < 256 && CompletedQueueBytes < Settings.MaxCompletedBytes;
			};

			WorkerCV.wait(Lock, [&]() { return bShutdown || (!bPaused && (CanStartFbx() || CanStartTexture())); });

			if (bShutdown) break;

			//오래 걸리는 FBX 를 먼저 시작하고, 없으면 Texture 로 빈 시간을 채움
			if (CanStartFbx())
			{
				FbxTask = std::move(PendingTaskQueue.front());
				PendingTaskQueue.pop_front();
				Work = EWork::Fbx;
			}
			else
			{
				TextureTask = std::move(PendingTextureQueue.front());
				PendingTextureQueue.pop_front();
				Work = EWork::Texture;
			}

			++RunningTaskCount;
		}

		//Mutex 를 푼 상태에서 읽기 · 변환 (오래 걸리는 구간)
		const std::chrono::steady_clock::time_point Begin = std::chrono::steady_clock::now();

		if (Work == EWork::Fbx)
		{
			FPFbxLoadResult Result;
			Result.Task = std::move(FbxTask);

			try
			{
				if (bCancelRequested)
				{
					Result.bCancelled = true;
					Result.Error = "Cancelled";
				}
				else
				{
					Result.bSuccess = FPAssetManager::LoadFbxCPUData(Result.Task.FilePath, Result.Task.FbxFileStem, Result.Meshes, Result.Error, &bCancelRequested);
					Result.bCancelled = !Result.bSuccess && Result.Error == "Cancelled";
				}
			}
			catch (const std::exception& Error)
			{
				Result.bSuccess = false;
				Result.Error = std::string("예외 : ") + Error.what();
			}
			catch (...)
			{
				Result.bSuccess = false;
				Result.Error = "알 수 없는 예외";
			}

			Result.ElapsedMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Begin).count();

			if (Result.bSuccess)
			{
				for (const FPMeshData& Mesh : Result.Meshes) Result.ByteSize += CalcMeshDataByteSize(Mesh);
			}
			else
			{
				Result.Meshes.clear();
			}

			{
				std::lock_guard<std::mutex> Lock(QueueMutex);
				CompletedQueueBytes += Result.ByteSize;
				CompletedTaskQueue.push_back(std::move(Result));
				--RunningTaskCount;
			}
		}
		else
		{
			FPTextureLoadResult Result;
			Result.Task = std::move(TextureTask);

			try
			{
				if (bCancelRequested)
				{
					Result.bCancelled = true;
					Result.Error = "Cancelled";
				}
				else
				{
					//기존 DDS FromFile 방식으로 GPU Texture 까지 만듦 (만들지 못하는 경우는 Kind == None 으로 돌아와 Main Thread 가 처리)
					FPAssetManager::CreateTextureOnWorker(Result.Task.FilePath, Result.Task.Type, Result.Task.bCubeMap, Result.Data);
					Result.bSuccess = true;
				}
			}
			catch (const std::exception& Error)
			{
				Result.bSuccess = false;
				Result.Error = std::string("예외 : ") + Error.what();
			}
			catch (...)
			{
				Result.bSuccess = false;
				Result.Error = "알 수 없는 예외";
			}

			Result.ElapsedMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Begin).count();

			{
				std::lock_guard<std::mutex> Lock(QueueMutex);
				CompletedQueueBytes += Result.ByteSize;
				CompletedTextureQueue.push_back(std::move(Result));
				--RunningTaskCount;
			}
		}

		//완료된 Task 가 늘었으니 Main Thread 가 소비할 수 있음 (다른 Worker 는 완료 Queue 상태를 다시 확인)
		WorkerCV.notify_all();
	}

	if (SUCCEEDED(CoResult)) CoUninitialize();
}

////////////////////////////
//
// Main Thread
//
void FPAssetLoadingSystem::CreateFbxTasks()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::vector<std::string> NewStaticMeshes = AssetManager->ConsumePendingStaticMeshNames();
	if (NewStaticMeshes.empty()) return;

	std::vector<FPFbxLoadTask> NewTasks;

	for (const std::string& StaticMeshName : NewStaticMeshes)
	{
		if (!AssetManager->HasStaticMeshData(StaticMeshName)) continue;

		FPStaticMeshData& StaticMeshData = AssetManager->GetStaticMeshData(StaticMeshName);

		//이미 CPU Mesh 데이터가 있는 NodeName 은 FBX 를 다시 읽지 않음 (기존 LoadFbxData 와 동일)
		if (AssetManager->HasMeshData(StaticMeshData.NodeName)) continue;

		const std::string FilePath = FPAssetManager::MakeFbxFilePath(StaticMeshData);
		const std::string Key = MakeFbxKey(StaticMeshData.Owner, FilePath);

		auto Found = FbxRecords.find(Key);
		if (Found != FbxRecords.end())
		{
			//같은 FBX 파일 : Task 를 더 만들지 않고 필요한 NodeName 만 추가 (이미 읽은 FBX 면 바로 존재 여부 확인)
			Found->second.RequestedNodeNames.push_back(StaticMeshData.NodeName);

			if (Found->second.State == FPAssetLoadingState::Ready && !AssetManager->HasMeshData(StaticMeshData.NodeName))
			{
				ReportAssetProblem("FBX 에 Mesh Node 가 없습니다 : " + Found->second.MeshPath + " (NodeName = " + StaticMeshData.NodeName + ")");
			}
			continue;
		}

		FbxRecord Record;
		Record.State = FPAssetLoadingState::Queued;
		Record.MeshPath = StaticMeshData.MeshPath;
		Record.RequestedNodeNames.push_back(StaticMeshData.NodeName);
		FbxRecords.emplace(Key, std::move(Record));

		FPFbxLoadTask Task;
		Task.TaskID = NextTaskID++;
		Task.Owner = StaticMeshData.Owner;
		Task.FilePath = FilePath;
		Task.MeshPath = StaticMeshData.MeshPath;
		Task.FbxFileStem = std::filesystem::path(StaticMeshData.MeshPath).stem().string();
		NewTasks.push_back(std::move(Task));
	}

	if (NewTasks.empty()) return;

	FbxTaskTotal += static_cast<unsigned int>(NewTasks.size());

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		for (FPFbxLoadTask& Task : NewTasks)
		{
			PendingTaskQueue.push_back(std::move(Task));
		}
	}
	WorkerCV.notify_all();
}

void FPAssetLoadingSystem::CreateTextureTasks()
{
	//Texture Worker 를 끈 경우 Task 를 만들지 않음 : BuildCreateJobs 의 안전망이 CPU 데이터 없이 Main Thread 에서 만듦
	if (!Settings.bTextureWorker) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::vector<std::string> NewTextures = AssetManager->ConsumePendingTextureNames();
	if (NewTextures.empty()) return;

	std::vector<FPTextureLoadTask> NewTasks;

	for (const std::string& TextureName : NewTextures)
	{
		if (!AssetManager->HasTextureInfoData(TextureName)) continue;

		//같은 이름은 한 번만 (PreLoad 등으로 GPU Texture 를 이미 만든 Texture 는 제외)
		if (TextureRecords.count(TextureName) > 0) continue;
		if (AssetManager->HasTextureData(TextureName)) continue;

		const FPTextureInfo& Info = AssetManager->GetTextureInfoData(TextureName);

		FPTextureLoadTask Task;
		Task.TaskID = NextTaskID++;
		Task.Name = TextureName;
		Task.Owner = Info.Owner;
		Task.FilePath = FPAssetManager::MakeTextureFilePath(Info);
		Task.Type = Info.Type;
		Task.bCubeMap = Info.CubeMap;

		TextureRecords[TextureName] = FPAssetLoadingState::Queued;
		NewTasks.push_back(std::move(Task));
	}

	if (NewTasks.empty()) return;

	TextureTaskTotal += static_cast<unsigned int>(NewTasks.size());

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		for (FPTextureLoadTask& Task : NewTasks)
		{
			PendingTextureQueue.push_back(std::move(Task));
		}
	}
	WorkerCV.notify_all();
}

void FPAssetLoadingSystem::ConsumeCompletedTextures()
{
	std::vector<FPTextureLoadResult> Results;

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		if (CompletedTextureQueue.empty()) return;

		while (!CompletedTextureQueue.empty())
		{
			CompletedQueueBytes -= std::min(CompletedQueueBytes, CompletedTextureQueue.front().ByteSize);
			Results.push_back(std::move(CompletedTextureQueue.front()));
			CompletedTextureQueue.pop_front();
		}
	}

	//Queue 에 자리가 생겼으니 대기 중인 Worker 를 깨움
	WorkerCV.notify_all();

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	for (FPTextureLoadResult& Result : Results)
	{
		++TextureTaskDone;
		WorkerTextureTotalMs += Result.ElapsedMs;
		CurrentLoadingAsset = Result.Task.Name;

		if (Result.bCancelled)
		{
			TextureRecords[Result.Task.Name] = FPAssetLoadingState::Cancelled;
			continue;
		}

		if (Result.bSuccess && Result.Data.Kind == FPTextureCpuData::EKind::GpuReady)
		{
			//Worker 가 만든 GPU Texture 를 넘겨받음 : 아래 작업이 실행될 때 MakeTexture 가 가져가 등록함
			AssetManager->AddPrecreatedTexture(Result.Task.Name, Result.Data.ShaderResourceView);
			Result.Data.ShaderResourceView = nullptr;
			TextureRecords[Result.Task.Name] = FPAssetLoadingState::CPUReady;
		}
		else
		{
			//Worker 가 만들지 않은 Texture (WIC · Mip 자동 생성이 필요한 DDS · 만들기 실패) 는 MakeTexture 가 기존처럼 파일에서 직접 만듦 (실패면 거기서 "텍스처 로드 실패" 출력)
			++TextureFallbackCount;
			TextureRecords[Result.Task.Name] = FPAssetLoadingState::CPUReady;

			if (!Result.bSuccess)
			{
				ReportAssetProblem("Texture Worker 실패 : " + Result.Task.Name + " : " + Result.Error);
			}
		}

		FPAssetCreateJob Job;
		Job.Kind = FPAssetCreateKind::Texture;
		Job.Name = Result.Task.Name;
		CreateJobs.push_back(std::move(Job));
		++TextureJobsPending;
	}
}

void FPAssetLoadingSystem::AddTextureArrayJobs()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//Texture Array 는 원본 Texture 의 GPU Resource 로 만들므로 모든 Texture 가 만들어진 뒤에 추가
	std::vector<FPAssetCreateJob> Jobs;
	const unsigned int OnlyTextureArray = ~FPAssetManager::AssetCreateKindBit(FPAssetCreateKind::TextureArray);
	AssetManager->CollectAssetCreateJobs(Jobs, FPAssetManager::FPAssetCreateJobFilter::NotCreated, false, false, OnlyTextureArray);

	for (FPAssetCreateJob& Job : Jobs)
	{
		CreateJobs.push_back(std::move(Job));
	}

	bTextureArrayJobsAdded = true;
}

void FPAssetLoadingSystem::ConsumeCompletedFbx()
{
	//Mutex 는 Queue 에서 꺼내는 동안에만 점유 (AddMeshData · GPU 작업은 Mutex 밖에서)
	std::vector<FPFbxLoadResult> Results;

	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		if (CompletedTaskQueue.empty()) return;

		while (!CompletedTaskQueue.empty())
		{
			CompletedQueueBytes -= std::min(CompletedQueueBytes, CompletedTaskQueue.front().ByteSize);
			Results.push_back(std::move(CompletedTaskQueue.front()));
			CompletedTaskQueue.pop_front();
		}
	}

	//Queue 에 자리가 생겼으니 대기 중인 Worker 를 깨움
	WorkerCV.notify_all();

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	for (FPFbxLoadResult& Result : Results)
	{
		const std::string Key = MakeFbxKey(Result.Task.Owner, Result.Task.FilePath);
		FbxRecord& Record = FbxRecords[Key];

		CurrentLoadingAsset = Result.Task.MeshPath;
		WorkerFbxTotalMs += Result.ElapsedMs;

		if (!Result.bSuccess)
		{
			++FbxTaskDone;
			Record.State = Result.bCancelled ? FPAssetLoadingState::Cancelled : FPAssetLoadingState::Failed;
			Record.Error = Result.Error;

			//바로 오류로 처리하지 않음 : 같은 NodeName 을 다른 FBX 가 제공하면 문제없음 (기존 동기 방식과 같은 동작). 모든 Task 가 끝난 뒤 VerifyFailedFbx 가 판정
			if (!Result.bCancelled) std::cerr << "[FPAssetLoadingSystem] 경고 : FBX Loading 실패 : " << Result.Task.MeshPath << " : " << Result.Error << "\n";
			continue;
		}

		Record.State = FPAssetLoadingState::CPUReady;

		//CPU Mesh 데이터를 이동 방식으로 AssetManager 에 등록 (Main Thread 만 공유 Map 을 수정)
		for (FPMeshData& Mesh : Result.Meshes)
		{
			const std::string NodeName = Mesh.NodeName;

			if (AssetManager->HasMeshData(NodeName))
			{
				ReportAssetProblem("Mesh NodeName 이 중복됩니다 : " + NodeName + " (FBX = " + Result.Task.MeshPath + ")");
				continue;
			}

			AssetManager->AddMeshData(NodeName, std::move(Mesh));

			//이 Mesh 의 GPU Buffer 생성은 다른 GPU 작업과 함께 프레임당 시간 제한 안에서 실행
			FPAssetCreateJob Job;
			Job.Kind = FPAssetCreateKind::MeshBuffer;
			Job.Name = NodeName;
			CreateJobs.push_back(std::move(Job));
		}

		//StaticMesh 가 요구한 NodeName 이 FBX 에 있는지 확인
		for (const std::string& RequestedNodeName : Record.RequestedNodeNames)
		{
			if (!AssetManager->HasMeshData(RequestedNodeName))
			{
				ReportAssetProblem("FBX 에 Mesh Node 가 없습니다 : " + Result.Task.MeshPath + " (NodeName = " + RequestedNodeName + ")");
			}
		}

		Record.State = FPAssetLoadingState::Ready;
		++FbxTaskDone;
	}
}

void FPAssetLoadingSystem::BuildCreateJobs()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//PreLoad 에서 이미 만든 Asset 은 건너뜀. FBX 는 Worker Thread Task 가 담당하고 Mesh Buffer 작업은 FBX 결과가 올 때 추가됨
	//Texture 는 Worker 가 CPU 데이터를 만든 뒤(ConsumeCompletedTextures), Texture Array 는 모든 Texture 가 만들어진 뒤(AddTextureArrayJobs) 추가하므로 여기서는 뺌
	const unsigned int ExcludeMask = FPAssetManager::AssetCreateKindBit(FPAssetCreateKind::Texture) | FPAssetManager::AssetCreateKindBit(FPAssetCreateKind::TextureArray);

	std::vector<FPAssetCreateJob> Jobs;
	AssetManager->CollectAssetCreateJobs(Jobs, FPAssetManager::FPAssetCreateJobFilter::NotCreated, false, false, ExcludeMask);

	//안전망 : Texture Task 를 만들지 못한 Texture (Task 기록이 없는 것) 는 CPU 데이터 없이 바로 만드는 작업으로 추가 (MakeTexture 가 파일에서 직접 만듦)
	{
		std::vector<FPAssetCreateJob> TextureJobs;
		AssetManager->CollectAssetCreateJobs(TextureJobs, FPAssetManager::FPAssetCreateJobFilter::NotCreated, false, false, ~FPAssetManager::AssetCreateKindBit(FPAssetCreateKind::Texture));

		for (FPAssetCreateJob& Job : TextureJobs)
		{
			if (TextureRecords.count(Job.Name) > 0) continue;

			TextureRecords[Job.Name] = FPAssetLoadingState::CPUReady;
			CreateJobs.push_back(std::move(Job));
			++TextureJobsPending;
		}
	}

	//FBX · Texture 결과로 이미 추가된 Mesh Buffer 작업은 뒤에 두고, 목록을 합침
	Jobs.insert(Jobs.end(), std::make_move_iterator(CreateJobs.begin() + static_cast<std::ptrdiff_t>(CreateJobCursor)), std::make_move_iterator(CreateJobs.end()));

	CreateJobs = std::move(Jobs);
	CreateJobCursor = 0;
	bJobsBuilt = true;
}

void FPAssetLoadingSystem::RunCreateJobs(std::chrono::steady_clock::time_point Deadline)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	bool bFirst = true;

	while (CreateJobCursor < CreateJobs.size())
	{
		//한 건 이상은 반드시 처리하고, 이후에는 Asset 작업 사이에서 시간을 검사
		if (!bFirst && std::chrono::steady_clock::now() >= Deadline) break;
		bFirst = false;

		const FPAssetCreateJob& Job = CreateJobs[CreateJobCursor];
		CurrentLoadingAsset = Job.Name;

		if (!AssetManager->ExecuteAssetCreateJob(Job))
		{
			//Device 소실 중의 실패는 Asset 오류가 아니므로 Cursor 를 넘기지 않고 복구 뒤에 같은 작업부터 다시 시도
			if (!RenderingDevice::GetRenderingDevice().CanUseDevice()) return;

			//설명 데이터가 없는 경우와 Font 는 기존처럼 오류. 그 밖의 GPU 생성 실패는 StrictAssetCheck 일 때만 오류 (등록하지 않고 계속)
			if (!AssetManager->IsAssetCreateFailed(Job) || Job.Kind == FPAssetCreateKind::Font || Settings.bStrictAssetCheck)
			{
				ReportError(std::string("Asset 설명 데이터가 없거나 GPU Resource 생성에 실패했습니다 : ") + FPAssetManager::GetAssetCreateKindName(Job.Kind) + " " + Job.Name);
			}
		}

		if (Job.Kind == FPAssetCreateKind::Texture && TextureJobsPending > 0) --TextureJobsPending;

		++CreateJobCursor;
	}
}

void FPAssetLoadingSystem::UpdateProgress()
{
	//진행률 단위 : Manifest 항목 등록 1건 / FBX Task 1건 / GPU Resource 생성 1건
	//GPU 작업 수는 등록이 끝나야 알 수 있으므로, 그 전에는 Manifest 항목 수만큼으로 추정함 (진행률은 줄어들지 않게 보정)
	const unsigned int JobTotal = bJobsBuilt ? static_cast<unsigned int>(CreateJobs.size()) : RegistrationTotal;
	const unsigned int JobDone = bJobsBuilt ? static_cast<unsigned int>(CreateJobCursor) : 0;

	TotalTaskCount = RegistrationTotal + FbxTaskTotal + TextureTaskTotal + JobTotal;
	CompletedTaskCount = RegistrationDone + FbxTaskDone + TextureTaskDone + JobDone;

	if (TotalTaskCount > 0)
	{
		const float NewProgress = std::min(1.0f, static_cast<float>(CompletedTaskCount) / static_cast<float>(TotalTaskCount));
		Progress = std::max(Progress, NewProgress);
	}
}

void FPAssetLoadingSystem::ReportAssetProblem(const std::string& Message)
{
	if (Settings.bStrictAssetCheck)
	{
		ReportError(Message);
		return;
	}

	//경고는 처음 몇 건만 출력하고 나머지는 개수만 세어 Loading 완료 Log 에 요약 (Log 가 Loading 속도를 늦추지 않도록)
	++AssetWarningCount;
	if (AssetWarningCount <= 5)
	{
		std::cerr << "[FPAssetLoadingSystem] 경고 : " << Message << "\n";
	}
}

void FPAssetLoadingSystem::ReportError(const std::string& Message)
{
	if (!bLoadingError)
	{
		bLoadingError = true;
		FirstError = Message;
	}

	++FailedTaskCount;
	std::cerr << "[FPAssetLoadingSystem] 오류 : " << Message << "\n";
	FPLogSystem::Get().WriteLog("[FPAssetLoadingSystem] 오류 : " + Message);
}

void FPAssetLoadingSystem::Tick(float DeltaTime)
{
	(void)DeltaTime;

	if (!IsLoading()) return;

	++TickCount;

	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	const std::chrono::steady_clock::time_point Deadline = MakeDeadline(Settings.FrameBudgetMs);

	//1. 완료된 FBX · Texture CPU 데이터 수신 (이동 등록이라 가벼움)
	ConsumeCompletedFbx();
	ConsumeCompletedTextures();

	//2. Manifest Asset 등록 (프레임당 제한된 개수 · 시간)
	if (!bRegistrationDone)
	{
		Stage = FPAssetLoadingStage::RegisteringAssets;

		const std::chrono::steady_clock::time_point Begin = std::chrono::steady_clock::now();

		unsigned int Registered = 0;
		bRegistrationDone = AssetLoader->RegisterLoadAssets(Settings.MaxRegisterPerTick, Deadline, &Registered);
		RegistrationDone = AssetLoader->GetRegisteredLoadEntryCount();
		CurrentLoadingAsset = AssetLoader->GetCurrentRegisteringAsset();

		RegistrationMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Begin).count();

		//방금 등록된 StaticMesh 의 FBX · Texture 의 파일 읽기 / 디코딩을 Worker Thread 에 넘김 (등록이 끝나기 전에도 시작됨)
		CreateFbxTasks();
		CreateTextureTasks();

		if (AssetLoader->HasLoadError())
		{
			ReportError("Manifest Asset 등록 오류 (위 [FPAssetLoader] 오류 Log 참고)");
		}

		if (bRegistrationDone && !bLoadingError)
		{
			BuildCreateJobs();
		}
	}

	//3. GPU Resource 생성 (등록이 끝난 뒤. 남은 시간만큼)
	if (bRegistrationDone && bJobsBuilt && !bLoadingError)
	{
		//모든 Texture 의 GPU Texture 가 만들어졌으면 Texture Array 작업 추가
		if (!bTextureArrayJobsAdded && TextureTaskDone == TextureTaskTotal && TextureJobsPending == 0)
		{
			AddTextureArrayJobs();
		}

		Stage = (CreateJobCursor < CreateJobs.size()) ? FPAssetLoadingStage::CreatingResources : FPAssetLoadingStage::LoadingModels;
		RunCreateJobs(Deadline);
	}

	UpdateProgress();

	if (bLoadingError)
	{
		Stage = FPAssetLoadingStage::Failed;
		StopWorkers(true);
		static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->SetAsyncLoadingActive(false);
		return;
	}

	CheckCompletion();
}

void FPAssetLoadingSystem::CheckCompletion()
{
	if (!bRegistrationDone || !bJobsBuilt) return;

	//PendingTaskQueue 가 비어 있다는 이유만으로 완료로 보지 않음 : Worker 가 처리 중인 Task · 완료 Queue · GPU 생성 대기 · FBX 등록 상태를 모두 확인
	{
		std::lock_guard<std::mutex> Lock(QueueMutex);
		if (!PendingTaskQueue.empty() || RunningTaskCount > 0 || !CompletedTaskQueue.empty()) return;
		if (!PendingTextureQueue.empty() || !CompletedTextureQueue.empty()) return;
	}

	if (FbxTaskDone < FbxTaskTotal) return;
	if (TextureTaskDone < TextureTaskTotal || TextureJobsPending > 0 || !bTextureArrayJobsAdded) return;
	if (CreateJobCursor < CreateJobs.size()) return;

	for (const auto& Pair : FbxRecords)
	{
		if (Pair.second.State != FPAssetLoadingState::Ready && Pair.second.State != FPAssetLoadingState::Failed) return;
	}

	//실패한 FBX 가 있으면 요청된 Mesh Node 가 모두 다른 FBX 로 채워졌는지 확인
	if (VerifyFailedFbx())
	{
		Stage = FPAssetLoadingStage::Failed;
		StopWorkers(true);
		static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->SetAsyncLoadingActive(false);
		return;
	}

	CompleteLoading();
}

bool FPAssetLoadingSystem::VerifyFailedFbx()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	bool bError = false;

	for (const auto& Pair : FbxRecords)
	{
		const FbxRecord& Record = Pair.second;
		if (Record.State != FPAssetLoadingState::Failed) continue;

		for (const std::string& NodeName : Record.RequestedNodeNames)
		{
			if (!AssetManager->HasMeshData(NodeName))
			{
				ReportAssetProblem("FBX Loading 실패 : " + Record.MeshPath + " : " + Record.Error + " (NodeName = " + NodeName + ")");
				if (bLoadingError) bError = true;
				break;
			}
		}
	}

	return bError;
}

void FPAssetLoadingSystem::CompleteLoading()
{
	Stage = FPAssetLoadingStage::Finalizing;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//StartLevel 은 Level 등록이 모두 끝난 지금 확인
	const std::string& StartLevel = AssetManager->GetStartLevelName();
	if (!AssetManager->HasLevelData(StartLevel))
	{
		ReportError("시작 Level 이 등록되어 있지 않습니다 : " + StartLevel + " (GameProject.json 의 StartLevel · GameAssets.json 의 Levels 확인)");
		Stage = FPAssetLoadingStage::Failed;
		StopWorkers(true);
		AssetManager->SetAsyncLoadingActive(false);
		return;
	}

	//Loading 완료 : Worker Thread 를 한 번만 종료 (join)
	StopWorkers(false);
	AssetManager->SetAsyncLoadingActive(false);

	Progress = 1.0f;
	Stage = FPAssetLoadingStage::Completed;

	const double TotalMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - StartTime).count();

	std::ostringstream Oss;
	Oss << "[FPAssetLoadingSystem] Loading 완료 : 전체 " << TotalMs << "ms / Tick " << TickCount << "회"
		<< " / Manifest 등록(Main Thread) " << RegistrationMs << "ms"
		<< " / FBX " << FbxTaskTotal << "개 Worker 누적 " << WorkerFbxTotalMs << "ms"
		<< " / Texture " << TextureTaskTotal << "개 Worker 누적 " << WorkerTextureTotalMs << "ms (Main 직접 생성 " << TextureFallbackCount << "개)"
		<< " / Asset 경고 " << AssetWarningCount << "건"
		<< " / " << AssetManager->MakeAssetCreateStatsText();
	WriteLogLine(Oss.str());
}

////////////////////////////
//
// 동기 방식 (Settings.bAsync = false) : 기존 구조와 같은 순서로 모두 등록하고 만든 뒤 끝냄
//
void FPAssetLoadingSystem::RunSynchronousLoading()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	Stage = FPAssetLoadingStage::RegisteringAssets;

	const std::chrono::steady_clock::time_point RegisterBegin = std::chrono::steady_clock::now();
	AssetLoader->RegisterAllLoadAssets();
	RegistrationMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - RegisterBegin).count();

	//동기 방식에서는 FBX · Texture Task 를 쓰지 않으므로 새 StaticMesh · Texture 기록을 비움
	AssetManager->ConsumePendingStaticMeshNames();
	AssetManager->ConsumePendingTextureNames();

	if (AssetLoader->HasLoadError())
	{
		ReportError("Manifest Asset 등록 오류 (위 [FPAssetLoader] 오류 Log 참고)");
		Stage = FPAssetLoadingStage::Failed;
		return;
	}

	Stage = FPAssetLoadingStage::CreatingResources;

	//PreLoad 에서 만든 Asset 은 건너뛰고 나머지를 모두 만듦 (FBX 도 이 안에서 동기로 읽음)
	std::vector<FPAssetCreateJob> Jobs;
	AssetManager->CollectAssetCreateJobs(Jobs, FPAssetManager::FPAssetCreateJobFilter::NotCreated, true, false);

	for (const FPAssetCreateJob& Job : Jobs)
	{
		AssetManager->ExecuteAssetCreateJob(Job);
	}

	//FBX 를 읽어 LoadedMeshData 가 채워진 뒤 Mesh Buffer 생성
	std::vector<FPAssetCreateJob> MeshJobs;
	AssetManager->CollectAssetCreateJobs(MeshJobs, FPAssetManager::FPAssetCreateJobFilter::NotCreated, false, true);
	for (const FPAssetCreateJob& Job : MeshJobs)
	{
		if (Job.Kind == FPAssetCreateKind::MeshBuffer || Job.Kind == FPAssetCreateKind::OceanMeshBuffer)
		{
			AssetManager->ExecuteAssetCreateJob(Job);
		}
	}

	const std::string& StartLevel = AssetManager->GetStartLevelName();
	if (!AssetManager->HasLevelData(StartLevel))
	{
		ReportError("시작 Level 이 등록되어 있지 않습니다 : " + StartLevel + " (GameProject.json 의 StartLevel · GameAssets.json 의 Levels 확인)");
		Stage = FPAssetLoadingStage::Failed;
		return;
	}

	Progress = 1.0f;
	Stage = FPAssetLoadingStage::Completed;

	const double TotalMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - StartTime).count();

	std::ostringstream Oss;
	Oss << "[FPAssetLoadingSystem] 동기 Loading 완료 : 전체 " << TotalMs << "ms / Manifest 등록 " << RegistrationMs << "ms / " << AssetManager->MakeAssetCreateStatsText();
	WriteLogLine(Oss.str());
}

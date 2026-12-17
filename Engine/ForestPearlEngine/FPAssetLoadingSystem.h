#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include "FPGameInstanceSubSystem.h"
#include "FPAssetLoadingCommon.h"

//비동기 Asset Loading 시스템
//
//  Asset 데이터를 장기적으로 보관하지 않음 : Asset 은 FPAssetManager 가, Manifest 등록은 FPAssetLoader 가 맡고,
//  이 클래스는 "Loading 작업의 생성 · 진행 · 동기화" 만 관리함
//
//  Worker Thread (CPU 데이터 생성)
//    - FBX     : ufbx 읽기 / 삼각형화 / Tangent / 중복 정점 제거 / BoundingBox
//    - Texture : DDS 파일 읽기 / WIC 디코딩 (GPU Texture 생성 · Mip 생성은 Main Thread)
//    PendingTaskQueue --(꺼내서 처리)--> CompletedTaskQueue
//  Main Thread (Tick : 프레임마다 제한된 시간만 사용)
//    Manifest Asset 등록 -> FBX · Texture Task 생성 -> 완료 결과 수신 (이동 등록) -> GPU Resource 생성 -> 완료 판단
//
//  Worker Thread 는 FPAssetManager 의 공유 Map · RenderingDevice · Renderer 에 접근하지 않음
class FPAssetLoadingSystem : public FPGameInstanceSubSystem
{
	public:
		FPAssetLoadingSystem() = default;
		~FPAssetLoadingSystem() override;

		//FPAssetLoader 가 GameProject.json 에서 읽은 FPAssetLoadingSettings 를 가져옴 (Thread 는 StartLoading 에서 만듦)
		void Initialize();

		//Loading 시작 : 비동기면 Worker Thread 를 만들고 Tick 이 진행, 동기 모드면 이 함수 안에서 모두 처리하고 끝냄
		//시작할 수 없으면 false
		bool StartLoading();

		//Main Thread 에서 프레임마다 호출 : FrameBudgetMs 안에서 가능한 만큼만 진행
		void Tick(float DeltaTime);

		//Worker Thread 를 모두 종료 (join) 하고 Queue 를 비움. 여러 번 호출해도 안전
		void Finalize();

		//Device 소실 복구용 : Worker 가 새 Task 를 시작하지 못하게 하고, 실행 중인 Task 가 끝날 때까지 기다림 (Worker 가 옛 Device 로 Resource 를 만드는 동안 Device 를 교체하면 안 되므로)
		void PauseWorkers();
		void ResumeWorkers();

		//Worker 가 옛 Device 로 미리 만들어 둔 GPU Texture (완료 Queue · AssetManager 에 넘겨받은 것) 를 모두 해제
		//해제된 Texture 는 MakeTexture 가 파일에서 다시 만듦. PauseWorkers 뒤, Device 를 해제하기 전에 호출
		void DiscardWorkerGpuResults();

		//Loading 취소 : 새 Task 등록 · 실행을 중단하고 실행 중인 FBX 읽기도 가능한 지점에서 중단
		void RequestCancel();

		bool IsLoading() const { return Stage != FPAssetLoadingStage::Idle && Stage != FPAssetLoadingStage::Completed && Stage != FPAssetLoadingStage::Failed && Stage != FPAssetLoadingStage::Cancelled; }
		bool IsLoadingComplete() const { return Stage == FPAssetLoadingStage::Completed; }
		bool HasLoadingError() const { return bLoadingError; }
		bool IsCancelled() const { return Stage == FPAssetLoadingStage::Cancelled; }

		//진행률 (0 ~ 1). 작업 개수 비율이라 실제 남은 시간과는 다름. 줄어들지 않도록 보정함
		float GetLoadingProgress() const { return Progress; }
		unsigned int GetTotalTaskCount() const { return TotalTaskCount; }
		unsigned int GetCompletedTaskCount() const { return CompletedTaskCount; }
		unsigned int GetFailedTaskCount() const { return FailedTaskCount; }

		FPAssetLoadingStage GetStage() const { return Stage; }
		const char* GetStageName() const;
		const std::string& GetCurrentLoadingAsset() const { return CurrentLoadingAsset; }
		const std::string& GetFirstError() const { return FirstError; }

		const FPAssetLoadingSettings& GetSettings() const { return Settings; }

	private:
		//FBX 파일 하나의 Loading 기록 (Main Thread 전용)
		struct FbxRecord
		{
			FPAssetLoadingState State = FPAssetLoadingState::Queued;
			std::string MeshPath;
			std::vector<std::string> RequestedNodeNames;
			std::string Error;		//FBX Loading 실패 원인 (실패해도 요청된 Mesh Node 가 다른 FBX 로 모두 채워지면 오류로 보지 않음 : CheckCompletion 에서 판정)
		};

		void WorkerMain();

		//새로 등록된 Texture 에서 Texture Task 생성 (PreLoad 등으로 이미 만든 Texture 는 제외)
		void CreateTextureTasks();

		//CompletedTextureQueue 의 결과를 가져와 CPU 데이터를 AssetManager 에 등록하고 GPU Texture 생성 작업을 추가
		void ConsumeCompletedTextures();

		//모든 Texture 가 만들어진 뒤 Texture Array(원본 Texture 의 GPU Resource 가 필요) 생성 작업을 한 번 추가
		void AddTextureArrayJobs();

		//새로 등록된 StaticMesh 에서 FBX Task 생성 (FBX 파일 단위 중복 방지)
		void CreateFbxTasks();

		//CompletedTaskQueue 의 결과를 가져와 AssetManager 에 등록하고 Mesh Buffer 생성 작업을 추가
		void ConsumeCompletedFbx();

		//GPU Resource 생성 작업 목록을 만듦 (Manifest 등록이 끝난 뒤 한 번)
		void BuildCreateJobs();

		//시간 제한(Deadline) 안에서 GPU Resource 생성 작업을 실행
		void RunCreateJobs(std::chrono::steady_clock::time_point Deadline);

		//Loading 완료 조건을 모두 확인하고 완료 처리
		void CheckCompletion();

		//실패한 FBX 의 Mesh Node 가 다른 FBX 로도 채워지지 않았으면 오류로 보고. 오류가 있으면 true
		bool VerifyFailedFbx();

		void CompleteLoading();
		void ReportError(const std::string& Message);

		//Asset 데이터 문제 (Mesh Node 누락 · NodeName 중복 · 읽지 못한 FBX) : bStrictAssetCheck 이면 오류, 아니면 경고로 세어 계속 진행
		void ReportAssetProblem(const std::string& Message);
		void UpdateProgress();
		void StopWorkers(bool bCancelRunningTasks);

		//동기 방식 : 모든 Asset 을 등록하고 GPU Resource 까지 이 함수 안에서 생성
		void RunSynchronousLoading();

	private:
		FPAssetLoadingSettings Settings;

		//////////////////////////////
		// Thread 동기화 (아래 Queue · 카운터는 QueueMutex 로 보호)
		std::vector<std::thread> Workers;
		std::mutex QueueMutex;
		std::condition_variable WorkerCV;
		std::deque<FPFbxLoadTask> PendingTaskQueue;
		std::deque<FPFbxLoadResult> CompletedTaskQueue;
		std::deque<FPTextureLoadTask> PendingTextureQueue;
		std::deque<FPTextureLoadResult> CompletedTextureQueue;
		size_t CompletedQueueBytes = 0;			//CompletedTaskQueue + CompletedTextureQueue 의 CPU 데이터 크기
		unsigned int RunningTaskCount = 0;
		bool bShutdown = false;
		bool bPaused = false;		//Device 복구 중 : Worker 가 새 Task 를 시작하지 않음

		std::atomic<bool> bCancelRequested{ false };

		//////////////////////////////
		// Main Thread 전용 상태
		FPAssetLoadingStage Stage = FPAssetLoadingStage::Idle;
		bool bLoadingError = false;
		bool bRegistrationDone = false;
		bool bJobsBuilt = false;
		bool bWorkersStarted = false;

		std::unordered_map<std::string, FbxRecord> FbxRecords;		//Key = Owner + 정규화한 FBX 파일 경로
		unsigned int NextTaskID = 0;
		unsigned int FbxTaskTotal = 0;								//만든 FBX Task 수
		unsigned int FbxTaskDone = 0;								//결과를 받아 등록까지 끝낸 FBX Task 수

		std::unordered_map<std::string, FPAssetLoadingState> TextureRecords;	//Key = Texture 이름
		unsigned int TextureTaskTotal = 0;
		unsigned int TextureTaskDone = 0;
		unsigned int TextureJobsPending = 0;						//만들기를 기다리는 Texture GPU 작업 수
		bool bTextureArrayJobsAdded = false;

		std::vector<FPAssetCreateJob> CreateJobs;
		size_t CreateJobCursor = 0;

		unsigned int RegistrationTotal = 0;
		unsigned int RegistrationDone = 0;

		unsigned int TotalTaskCount = 0;
		unsigned int CompletedTaskCount = 0;
		unsigned int FailedTaskCount = 0;
		float Progress = 0.0f;

		std::string CurrentLoadingAsset;
		std::string FirstError;
		unsigned int AssetWarningCount = 0;

		//성능 측정
		std::chrono::steady_clock::time_point StartTime;
		double WorkerFbxTotalMs = 0.0;
		double WorkerTextureTotalMs = 0.0;
		unsigned int TextureFallbackCount = 0;	//CPU 데이터 없이 Main Thread 가 파일에서 직접 만든 Texture 수
		double RegistrationMs = 0.0;
		unsigned int TickCount = 0;
};

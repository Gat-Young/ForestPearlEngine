#include "FPGameInstance.h"
#include "FPWorld.h"
#include "FPGameTimer.h"
#include "FPGameProjectClassRegistry.h"
#include "Systems/InputSystem.h"
#include "FPAssetManager.h"
#include "FPMeshRenderProxyList.h"
#include "FPTextRenderProxyList.h"
#include "FPCameraRenderProxyList.h"
#include "FPAssetLoader.h"
#include "FPGameProjectSetting.h"
#include "FPViewPortClient.h"
#include "FPGizmoRenderProxyList.h"
#include "FPLightRenderProxyList.h"
#include "FPSkyLightRenderProxyList.h"
#include "FPMeshNormalRenderProxyList.h"
#include "FPSceneCaptureRenderProxyList.h"
#include "FPPlanarReflectionRenderProxyList.h"
#include "FPCascadeShadowRenderProxyList.h"
#include "FPOceanRenderProxyList.h"
#include "FPDecalRenderProxyList.h"
#include "FPCanvasRenderProxyList.h"
#include "FPWidgetComponentRenderProxyList.h"
#include "FPEffectSystemManager.h"
#include "FPEffectRenderList.h"
#include "FPAudioSystem.h"
#include "FPAssetLoadingSystem.h"
#include "FPBloomRenderProxyList.h"

auto Cast_SizeT = [](GameInstanceSubSystemName Name) -> size_t {return static_cast<size_t>(Name); };

FPGameInstance::FPGameInstance()
{
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::GameTimer)] = new FPGameTimer();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::ClassRegister)] = new FPGameProjectClassRegistry();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::InputSystem)] = new FPInputSystem();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::AssetManager)] = new FPAssetManager();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::AssetLoader)] = new FPAssetLoader();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::MeshRenderList)] = new FPMeshRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::TextRenderList)] = new FPTextRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::GizmoRenderList)] = new FPGizmoRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::LightRenderList)] = new FPLightRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::SkyLightRenderList)] = new FPSkyLightRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::NormalRenderList)] = new FPMeshNormalRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::CameraList)] = new FPCameraRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::GameProjectSetting)] = new FPGameProjectSetting();
	//GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::ViewPortClient)] = new FPViewPortClient();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::SceneCaptureList)] = new FPSceneCaptureRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::PlanarReflectionList)] = new FPPlanarReflectionRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::CascadeShadowRenderList)] = new FPCascadeShadowRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::OceanRenderList)] = new FPOceanRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::DecalRenderList)] = new FPDecalRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::CanvasRenderList)] = new FPCanvasRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::WidgetComponentRenderList)] = new FPWidgetComponentRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::EffectSystemManager)] = new FPEffectSystemManager();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::EffectRenderList)] = new FPEffectRenderList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::AudioSystem)] = new FPAudioSystem();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::BloomRenderList)] = new FPBloomRenderProxyList();
	GameInstanceSubSystem[Cast_SizeT(GameInstanceSubSystemName::AssetLoadingSystem)] = new FPAssetLoadingSystem();

}

FPGameInstance::~FPGameInstance() = default;

//Level을 열고 생성
void FPGameInstance::OpenLevel(std::string LevelName)
{
	//World 순회 중에는 객체를 제거할 수 없으므로 Tick 이 끝난 뒤에 전환
	if (GameWorld.World != nullptr && GameWorld.World->ShouldDeferOperations())
	{
		PendingLevelName = LevelName;
		return;
	}

	if (GameWorld.World != nullptr)
	{
		//월드 전환 : 기존 World 및 관련 리소스가 해제되기 전에 EffectSystem Reset 수행
		static_cast<FPEffectRenderList*>(GetEffectRenderList())->Clear();
		static_cast<FPEffectSystemManager*>(GetEffectSystemManager())->Reset();

		//World가 reset되기 전에 Actor 정리 절차(UnLoadData)가 실제로 수행되도록 함
		GameWorld.World->UnLoadData();

		GameWorld.World.reset();
	}

	GameWorld.WorldName = LevelName;

	GameWorld.World = std::make_unique<FPWorld>();

	GameWorld.World->SetOuter(this);

	GameWorld.World->OpenLevel(LevelName);
}

FPWorld* FPGameInstance::GetWorld()
{
	return GameWorld.World.get();
}

void FPGameInstance::Initialize()
{
	GameWorld.World->Initialize();
}

void FPGameInstance::BeginPlay()
{
	GameWorld.World->BeginPlay();
}

void FPGameInstance::Tick()
{
	// 입력 수집 -> IA 실행 : GameTimer 가 멈춰도 (메뉴 · 자유 카메라) 실행되며, 게임 시뮬레이션보다 먼저 정확히 한 번 실행됨
	FPInputSystem* InputSystem = static_cast<FPInputSystem*>(GetInputSystem());
	InputSystem->TickInputSystem();
	InputSystem->DispatchInput();

	static_cast<FPGameTimer*>(GetGameTimer())->Tick();
	GameWorld.World->Tick();

	if (!PendingLevelName.empty())
	{
		const std::string LevelName = std::move(PendingLevelName);
		PendingLevelName.clear();

		//시작 Level 을 열 때와 같은 순서
		OpenLevel(LevelName);
		Initialize();
		BeginPlay();
	}

	//World Tick 이후 등록된 모든 EffectSystem의 Update 수행
	static_cast<FPEffectSystemManager*>(GetEffectSystemManager())->Update(static_cast<FPGameTimer*>(GetGameTimer())->DeltaTime());

	//AudioComponent와 Camera의 World Transform이 모두 갱신된 이후 AudioSystem Update
	static_cast<FPAudioSystem*>(GetAudioSystem())->Update(static_cast<FPGameTimer*>(GetGameTimer())->DeltaTime());
}

void FPGameInstance::UnLoadData()
{
	GameWorld.World->UnLoadData();
}

void FPGameInstance::Finalize()
{
	static_cast<FPEffectSystemManager*>(GetEffectSystemManager())->Finalize();

	GameWorld.World->Finalize();
}

FPGameInstanceSubSystem* FPGameInstance::GetInstanceSubSystem(GameInstanceSubSystemName SubSystemName)
{
	return GameInstanceSubSystem[Cast_SizeT(SubSystemName)];
}

FPGameInstanceSubSystem* FPGameInstance::GetClassRegister()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::ClassRegister);
}

FPGameInstanceSubSystem* FPGameInstance::GetGameTimer()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::GameTimer);
}

FPGameInstanceSubSystem* FPGameInstance::GetAssetManager()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::AssetManager);
}

FPGameInstanceSubSystem* FPGameInstance::GetAssetLoader()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::AssetLoader);
}

FPGameInstanceSubSystem* FPGameInstance::GetInputSystem()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::InputSystem);
}

FPGameInstanceSubSystem* FPGameInstance::GetTextRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::TextRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetCameraList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::CameraList);
}

FPGameInstanceSubSystem* FPGameInstance::GetBloomRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::BloomRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetMeshRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::MeshRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetOceanRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::OceanRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetDecalRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::DecalRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetCanvasRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::CanvasRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetWidgetComponentRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::WidgetComponentRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetEffectSystemManager()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::EffectSystemManager);
}

FPGameInstanceSubSystem* FPGameInstance::GetEffectRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::EffectRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetAudioSystem()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::AudioSystem);
}

FPGameInstanceSubSystem* FPGameInstance::GetAssetLoadingSystem()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::AssetLoadingSystem);
}

FPGameInstanceSubSystem* FPGameInstance::GetGameProjectSetting()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::GameProjectSetting);
}

FPGameInstanceSubSystem* FPGameInstance::GetViewPortClient()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::ViewPortClient);
}

FPGameInstanceSubSystem* FPGameInstance::GetGizmoRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::GizmoRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetLightRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::LightRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetSkyLightRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::SkyLightRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetNormalRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::NormalRenderList);
}

FPGameInstanceSubSystem* FPGameInstance::GetSceneCaptureList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::SceneCaptureList);
}

FPGameInstanceSubSystem* FPGameInstance::GetPlanarReflectionList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::PlanarReflectionList);
}

FPGameInstanceSubSystem* FPGameInstance::GetCascadeShadowRenderList()
{
	return GetInstanceSubSystem(GameInstanceSubSystemName::CascadeShadowRenderList);
}

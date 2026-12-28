#pragma once
#include "Object/Object.h"
#include <string>
#include <memory>

class GameTimer;
class FPGameInstanceSubSystem;
class FPEffectSystemManager;
class FPEffectRenderList;

enum class GameInstanceSubSystemName : size_t
{
	GameTimer,
	ClassRegister,
	InputSystem,
	AssetManager,
	AssetLoader,
	MeshRenderList,
	TextRenderList,
	GizmoRenderList,
	NormalRenderList,
	LightRenderList,
	SkyLightRenderList,
	CameraList,
	GameProjectSetting,
	ViewPortClient,
	SceneCaptureList,
	PlanarReflectionList,
	CascadeShadowRenderList,
	OceanRenderList,
	DecalRenderList,
	CanvasRenderList,
	WidgetComponentRenderList,
	EffectSystemManager,
	EffectRenderList,
	AudioSystem,
	BloomRenderList,
	AssetLoadingSystem,

	GameInstanceSubSystemList_MAX
};

class FPGameInstance : public FPObject
{
	private:
		FPGameInstance();
		virtual ~FPGameInstance() override;
		FPGameInstance(const FPGameInstance&) = delete;
		FPGameInstance& operator=(const FPGameInstance&) = delete;

		//////////////////////////////////////////
		// GamePlay시 하나만 존재해야하는 객체들

		//World
		struct WorldContext
		{
			std::string WorldName = "";
			std::unique_ptr<FPWorld> World = nullptr;
		};
		WorldContext GameWorld;

		//OpenLevel 이 호출될 때마다 증가 : Level 객체를 참조하는 Cache 를 무효화할 시점을 판단
		unsigned int LevelSerial = 0;

		//World Tick 중에 요청되어 Tick 이 끝난 뒤 열 Level (없으면 빈 문자열)
		std::string PendingLevelName = "";

		//GameInstanceSubSystem이 들어있는 배열
		FPGameInstanceSubSystem* GameInstanceSubSystem[static_cast<size_t>(GameInstanceSubSystemName::GameInstanceSubSystemList_MAX)];

	public:
		static FPGameInstance& Get() { static FPGameInstance Instance; return Instance; };

		//레벨 전환. World Tick 중에 호출하면 World 를 바로 지우지 않고 Tick 이 끝난 뒤 수행
		void OpenLevel(std::string LevelName);
		unsigned int GetLevelSerial() const { return LevelSerial; }

		//월드 반환
		FPWorld* GetWorld() override;

		//GameInstanceSubSystem 반환
		FPGameInstanceSubSystem* GetInstanceSubSystem(GameInstanceSubSystemName SubSystemName);
		FPGameInstanceSubSystem* GetClassRegister();
		FPGameInstanceSubSystem* GetGameTimer();
		FPGameInstanceSubSystem* GetAssetManager();
		FPGameInstanceSubSystem* GetAssetLoader();
		FPGameInstanceSubSystem* GetInputSystem();
		FPGameInstanceSubSystem* GetTextRenderList();
		FPGameInstanceSubSystem* GetCameraList();
		FPGameInstanceSubSystem* GetBloomRenderList();
		FPGameInstanceSubSystem* GetMeshRenderList();
		FPGameInstanceSubSystem* GetGameProjectSetting();
		FPGameInstanceSubSystem* GetViewPortClient();
		FPGameInstanceSubSystem* GetGizmoRenderList();
		FPGameInstanceSubSystem* GetLightRenderList();
		FPGameInstanceSubSystem* GetSkyLightRenderList();
		FPGameInstanceSubSystem* GetNormalRenderList();
		FPGameInstanceSubSystem* GetSceneCaptureList();
		FPGameInstanceSubSystem* GetPlanarReflectionList();
		FPGameInstanceSubSystem* GetCascadeShadowRenderList();
		FPGameInstanceSubSystem* GetOceanRenderList();
		FPGameInstanceSubSystem* GetDecalRenderList();
		FPGameInstanceSubSystem* GetCanvasRenderList();
		FPGameInstanceSubSystem* GetWidgetComponentRenderList();
		FPGameInstanceSubSystem* GetEffectSystemManager();
		FPGameInstanceSubSystem* GetEffectRenderList();
		FPGameInstanceSubSystem* GetAudioSystem();
		FPGameInstanceSubSystem* GetAssetLoadingSystem();
	

		void Initialize();
		void BeginPlay();
		void Tick();
		void UnLoadData();
		void Finalize();


};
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
		std::string PendingLevelName;	//World 순회 중에 요청된 Level (Tick 이후에 전환)

		//GameInstanceSubSystem이 들어있는 배열
		FPGameInstanceSubSystem* GameInstanceSubSystem[static_cast<size_t>(GameInstanceSubSystemName::GameInstanceSubSystemList_MAX)];

	public:
		static FPGameInstance& Get() { static FPGameInstance Instance; return Instance; };

		//레벨 전환
		void OpenLevel(std::string LevelName);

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
#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/Systems/KeyStateEnum.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPInputMappingContext;
class FPInputAction;

class UI : public FPActor
{
private:
	std::vector<FPTextComponent*> TextComponets;
	FPInputMappingContext* IMC;
	FPInputAction* IA = nullptr;
	bool bShow = true;
	bool AlwaysOn = true;
	unsigned int time = 0;

	//UI 요소들
	FPTextComponent* FPSText;
	FPTextComponent* CameraInfoText;	// 스프링암 길이 + 회전 중심 위치
	FPTextComponent* CameraRotText;		// 카메라 회전 (프리셋 회전 · 화살표 회전 · 스프링암 실제 회전)

	//게임 상태 (KMGameMode 를 읽기만)
	bool bResultShow = false;			// 결과 상태일 때만
	FPTextComponent* PhaseText;			// 항상 : 상태 + 전투 남은 시간
	FPTextComponent* AimText;			// 항상 : 카메라가 보는 방향 (배 기준) + Space 로 쏠 뱃전
	FPTextComponent* ResultTitle;		// 승리 / 패배 / 무승부
	FPTextComponent* ResultScore;		// 점수
	FPTextComponent* ResultDetail;		// 쏜 수 · 맞힌 수 · 크리티컬 · 명중률

	FPTextComponent* Text1;
	FPTextComponent* Text2;
	FPTextComponent* Text3;
	FPTextComponent* Text4;
	FPTextComponent* Text5;
	FPTextComponent* Text6;
	FPTextComponent* Text7;
	FPTextComponent* Text8;
	FPTextComponent* Text9;

	//장치 / GPU 및 시스템 정보 출력
	FPTextComponent* SystemTitle;
	FPTextComponent* GPUDescriptionText;
	FPTextComponent* FeatText;
	FPTextComponent* ResText;

	FPTextComponent* GridText;
	FPTextComponent* AxisText;
	FPTextComponent* CullText;
	FPTextComponent* DepthText;
	FPTextComponent* FillText;

	FPTextComponent* NormalText;

	FPTextComponent* LightText;

	FPTextComponent* TorchText;

	FPTextComponent* SeasonText;

	bool GridOn = true;
	bool AxisOn = true;
	bool ZEnable = true;
	bool isCull = true;
	bool isFill = true;
	bool bNormal = false;
	bool TorchOn = false;
	int LightCnt = 0;
	int LightCntMAX = 4;

	int SeasonCnt = 0;

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void CalFPS(int x, int y);
	void SystemInfo(int x, int y, FPVector4 col);
	void AdapterInfo(int index, int x, int& y, FPVector4 col);
	void ShowInfo();
	void ShowCameraInfo();	// 카메라 조정값 표시 (FPS 아래 한 줄)
	void ShowGameState();	// 상태 줄 (카메라 줄 아래) + 결과 화면
	void ShowAim();			// 조준 줄 (상태 줄 아래)
	void SetUIContext(bool* actieve, int x, int y, FPVector4 color, std::basic_string<TCHAR> text);
	void SetActiveViewHelp(struct FInputValue Value);
	void SetActiveDepthStencilBuffer(struct FInputValue Value);
	void SetGridOn(struct FInputValue Value);
	void SetAxisOn(struct FInputValue Value);

	void SetCull(struct FInputValue Value);
	void SetFill(struct FInputValue Value);
	void SetNormalLine(struct FInputValue Value);

	void SetDirectionalLightColor(struct FInputValue Value);
	void OnTorch(struct FInputValue Value);

	void ChangeSeason(float SeasonCnt);
};
#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/Systems/KeyStateEnum.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "KMCannon/KMHud.h"
#include "KMCannon/AimHud.h"
#include "KMCannon/PhaseImageHud.h"
#include "KMCannon/BattleTimeHud.h"
#include "KMCannon/ScorePopupHud.h"
#include "KMCannon/ResultHud.h"

class FPInputMappingContext;
class FPInputAction;

class UI : public FPActor
{
private:
	std::vector<FPTextComponent*> TextComponets;
	FPInputMappingContext* IMC;
	FPInputAction* IA = nullptr;
	bool bShow = false;
	bool AlwaysOn = false;
	bool bHideAllHeld = false;	//오른Shift + I 눌린 상태 (누른 순간만 UI 전체 끄기 · 켜기)
	bool bAllHidden = false;	//UI 전체 꺼짐
	bool bDrawCallLogHeld = false;	//오른Shift + G 눌린 상태 (누른 순간만 렌더 DrawCall 로그 켜기 · 끄기)
	bool bShowBeforeHide = true;	//끄기 전 bShow (F1 도움말) → 켤 때 되돌림
	unsigned int time = 0;

	//UI 요소들
	FPTextComponent* FPSText;

	KMHud Hud;		//게임 HUD : 카메라 줄 · 상태 줄 · 결과
	AimHud Aim;		//조준 줄 · 크로스헤어
	PhaseImageHud PhaseImages;	//상태별 UI 이미지 (P0 ~ P7 · ESC 설정창)
	BattleTimeHud BattleTime;	//전투 남은 시간 숫자 (숫자 시트)
	ScorePopupHud ScorePopups;	//전투 중 배 위 +100 / -50
	ResultHud Result;			//결과 화면 이미지 · 숫자 · 명예의 전당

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
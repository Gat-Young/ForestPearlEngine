#pragma once
#include "ResultRecord.h"
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "AimHud.h"
#include "HealthHud.h"
#include "PhaseImageHud.h"
#include "PlayerAttackUIWidget.h"
#include "GameResultUIWidget.h"
#include "TimerUIWidget.h"
#include <memory>
#include <vector>

class FPWorld;
class KMGameMode;

class KMHud : public FPActor
{
public:
	void Initialize() override;
	void BeginPlay() override {}
	void Tick() override;
	void SetActiveViewHelp(struct FInputValue Value);
	void SetActiveDepthStencilBuffer(struct FInputValue Value);

	void SetCull(struct FInputValue Value);
	void SetFill(struct FInputValue Value);
	void SetNormalLine(struct FInputValue Value);

	void SetDirectionalLightColor(struct FInputValue Value);
	void OnTorch(struct FInputValue Value);

	void ChangeSeason(float SeasonCnt);

private:
	bool bAllHidden = false;
	bool bHideAllHeld = false;
	bool bShowBeforeHide = false;
	void ShowCameraInfo(FPWorld* World);	//카메라 조정값 (ShipModel_<Id>.cpp 의 Camera 에 옮겨 적는 값)
	void ShowGameState(FPWorld* World);		//상태 줄 + 결과 화면
	void ShowStartPrompt(const KMGameMode* Mode);	//타이틀 하단 안내 문구

	bool bShow = false;
	bool bResultShow = false;			//결과 상태일 때만
	FPTextComponent* CameraInfoText = nullptr;	//스프링암 길이 + 회전 중심 위치
	FPTextComponent* PhaseText = nullptr;		//상태 + 전투 남은 시간
	FPTextComponent* StartPrompt = nullptr;		//타이틀(로비) 하단 "- 아무 버튼이나 눌러서 시작 -"
	bool bPromptShow = false;					//로비일 때만 (시작하면 타이틀 이미지와 함께 서서히 사라짐)
	FPTextComponent* ResultTitle = nullptr;		//승리 / 패배 / 무승부
	FPTextComponent* ResultScore = nullptr;		//점수
	FPTextComponent* ResultDetail = nullptr;	//쏜 수 · 맞힌 수 · 크리티컬 · 명중률 · 맞은 수
	FPTextComponent* ResultSave = nullptr;		//R : 기록 저장 / 번호 입력 칸
	FPTextComponent* ResultMessage = nullptr;	//저장됨 · 실패 · 안내
	bool bRankingShow = false;			//결과 화면 + L 랭킹 열림
	FPTextComponent* RankingTitle = nullptr;
	FPTextComponent* RankingLines[ResultRecord::RANK_MAX] = {};	//1위 ~ RANK_MAX 위

	AimHud Aim;		//조준 줄 · 크로스헤어
	HealthHud Health;			//체력 바 : 플레이어 (오른쪽 아래) · 전투 중인 적 (위 가운데)
	PhaseImageHud PhaseImages;	//상태별 UI 이미지 (P1 ~ P7 · ESC 설정창)
	PlayerAttackUIWidget AttackWheel;
	TimerUIWidget BattleTimer;
	GameWinUIWidget GameWin;
	GameLoseUIWidget GameLose;

	void UpdateMatchWidgets(KMGameMode* Mode, const FPVector2& ScreenSize);

	bool ZEnable = true;
	bool isCull = true;
	bool isFill = true;
	bool bNormal = false;
	bool TorchOn = false;
	int LightCnt = 0;
	int LightCntMAX = 4;

	int SeasonCnt = 0;

	unsigned int time = 0;
	FPTextComponent* FPSText = nullptr;
	FPTextComponent* Text1 = nullptr;
	FPTextComponent* SystemTitle = nullptr;
	FPTextComponent* GPUDescriptionText = nullptr;
	FPTextComponent* FeatText = nullptr;
	FPTextComponent* ResText = nullptr;
	FPTextComponent* CullText = nullptr;
	FPTextComponent* DepthText = nullptr;
	FPTextComponent* FillText = nullptr;
	FPTextComponent* NormalText = nullptr;
	FPTextComponent* LightText = nullptr;
	FPTextComponent* TorchText = nullptr;
	FPTextComponent* SeasonText = nullptr;

	std::vector<std::unique_ptr<FPTextComponent>> OwnedText;
	FPTextComponent* MakeText(bool* Active, int X, int Y, FPVector4 Color, float FontScale);
	void CalFPS(int x, int y);
	void SystemInfo(int x, int y, FPVector4 col);
	void ShowInfo();
};

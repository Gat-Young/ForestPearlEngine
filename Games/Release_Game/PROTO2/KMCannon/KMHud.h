#pragma once
#include "ResultRecord.h"

class FPWorld;
class FPTextComponent;
class KMGameMode;

//게임 HUD (조준 줄 · 크로스헤어는 AimHud)
//  카메라 정보 줄 (y 15) · 상태 줄 (y 29) · 결과 화면 (결과 상태일 때만)
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름
class KMHud
{
public:
	void Initialize();
	void Tick(FPWorld* World);
	void SetHidden(bool bHide) { bHidden = bHide; AlwaysOn = !bHide; }	//UI 전체 끄기 (결과 · 랭킹 글자는 Tick 에서)
	void SetShow(bool bOn) { bShow = bOn; }	//F1 도움말 켜짐 (UI 가 매 프레임 넘겨줌)
private:
	bool bHidden = false;
	void ShowCameraInfo(FPWorld* World);	//카메라 조정값 (ShipModel_<Id>.cpp 의 Camera 에 옮겨 적는 값)
	void ShowGameState(FPWorld* World);		//상태 줄 + 결과 화면
	void ShowStartPrompt(const KMGameMode* Mode);	//타이틀 하단 안내 문구

	bool AlwaysOn = true;
	bool bShow = true;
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
};

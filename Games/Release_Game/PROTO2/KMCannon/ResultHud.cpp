#include "ResultHud.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>

namespace
{
	//이미지 : 텍스처 이름 · 크기 (픽셀, DDS 그대로) · 쓰는 위치 키
	struct FImageDef { const char* Texture; float W, H; int Layout; };
	const FImageDef IMAGE_DEF[] = {
		{ "RES_Grade_S_dds", 332, 504, 0 }, { "RES_Grade_A_dds", 332, 504, 0 }, { "RES_Grade_B_dds", 332, 504, 0 },
		{ "RES_Grade_C_dds", 332, 504, 0 }, { "RES_Grade_D_dds", 332, 504, 0 },
		{ "RES_Panel_dds", 548, 544, 1 }, { "RES_Number_dds", 684, 196, 2 }, { "RES_Best_dds", 660, 296, 3 },
		{ "RES_NewRecord_dds", 264, 100, 3 }, { "RES_Rank_dds", 816, 692, 4 },
	};
	const char* GRADE_SHEET = "RES_GradeSheet_dds";	//작은 등급 도장 5 칸 (수 우 미 양 가 = S A B C D), 가로로 같은 너비
	const char* GRADES = "SABCD";

	//숫자 자리 (각 이미지 안 픽셀 : 이미지를 다시 뽑으면 다시 재기). 높이 = 숫자 높이, MaxW = 넘치면 줄임
	//결과 패널 (RES_Panel)
	const float SCORE_X = 273, SCORE_Y = 172, SCORE_H = 64, SCORE_MAXW = 440;	//"점수" 아래 큰 숫자 (가운데)
	const float ROW_RIGHT = 490, ROW_H = 34;									//명중 · 명중률 · 피격 (오른쪽 맞춤)
	const float HITS_Y = 331, ACC_Y = 408, DAMAGED_Y = 476;
	//번호 칸 (RES_Number)
	const float NUM_X = 341, NUM_Y = 121, NUM_H = 38, NUM_MAXW = 380;
	//최고 기록 (RES_Best)
	const float BEST_X = 165, BEST_H = 26, BEST_MAXW = 270;						//왼쪽 맞춤
	const float BEST_SCORE_Y = 132, BEST_NUMBER_Y = 187, BEST_TIME_Y = 242;
	const float BEST_STAMP_X = 548, BEST_STAMP_Y = 190, BEST_STAMP_SIZE = 130;
	//신기록 표시 (RES_NewRecord) : 배너 안 제목 오른쪽. 크기 = 원래 크기 × 이 값, 두근거림 = 크기 ± PULSE · 초당 PULSE_SPEED (라디안)
	const float NEW_X = 560, NEW_Y = 52, NEW_SCALE = 0.5f, NEW_PULSE = 0.06f, NEW_PULSE_SPEED = 5.0f;
	//명예의 전당 (RES_Rank) : 열 가운데 x · 줄 가운데 y
	const float RANK_COL_NO = 110, RANK_COL_GRADE = 222, RANK_COL_SCORE = 348, RANK_COL_NUMBER = 466, RANK_COL_ACC = 586, RANK_COL_TIME = 705;
	const float RANK_ROW_Y[ResultRecord::RANK_MAX] = { 220, 264, 307, 348, 390, 431, 472, 514, 556, 597 };
	const float RANK_H = 20, RANK_MAXW = 100, RANK_STAMP_SIZE = 38;
	const int RANK_MEDALS = 3;	//1 ~ 3위는 메달 그림이 순위 → 숫자 안 씀

	//색 (시트 흰 글자 × Tint)
	const FPVector4 WHITE = { 1.0f, 1.0f, 1.0f, 1.0f };
	const FPVector4 GOLD = { 1.0f, 0.85f, 0.45f, 1.0f };	//점수 · 저장된 번호
	const FPVector4 RED = { 1.0f, 0.35f, 0.3f, 1.0f };		//피격

	std::string ToNarrow(const std::wstring& W)	//참가 번호 = 숫자만 → 한 글자씩 그대로
	{
		std::string S;
		for (wchar_t C : W) S += (char)C;
		return S;
	}

	double Round2(float V) { return std::round(V * 100.0) / 100.0; }	//json 에 0.9 처럼 깔끔하게

	int GradeIndex(char G)
	{
		const char* P = G ? strchr(GRADES, G) : nullptr;
		return P ? (int)(P - GRADES) : -1;
	}
}

ResultHud::~ResultHud()
{
	//Canvas 먼저 (자식 목록 정리할 때 자식이 살아 있어야 함) → 이미지 · 재질. 글자는 SpriteText 가 지움
	delete Canvas;
	for (FPImage* I : Images) delete I;
	delete BestStamp.Image; delete BestStamp.Mat;
	for (FRankLine& L : Lines) { delete L.Stamp.Image; delete L.Stamp.Mat; }
}

ResultHud::FStamp ResultHud::MakeStamp()
{
	FPAssetManager* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FStamp St;
	St.Mat = Assets->MakeMaterial("UISpriteMaterial", true);
	St.Image = new FPImage();
	St.Image->SetMaterial(St.Mat);
	St.Image->SetTextureName(GRADE_SHEET);
	St.Image->SetVisibility(false);
	Canvas->AddChild(St.Image);
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(St.Image)) { Slot->AnchorMin = { 0.5f, 0.5f }; Slot->AnchorMax = { 0.5f, 0.5f }; Slot->Alignment = { 0.5f, 0.5f }; }
	return St;
}

void ResultHud::Initialize()
{
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();

	//붙이는 순서 = 그리는 순서 : 결과 패널들 → 그 숫자 → 명예의 전당 → 그 숫자
	auto AddImage = [this](EImage I)
	{
		Images[I] = new FPImage();
		Images[I]->SetTextureName(IMAGE_DEF[I].Texture);
		Images[I]->SetVisibility(false);
		Canvas->AddChild(Images[I]);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Images[I])) { Slot->AnchorMin = { 0.5f, 0.5f }; Slot->AnchorMax = { 0.5f, 0.5f }; Slot->Alignment = { 0.5f, 0.5f }; }
	};
	for (int i = 0; i < RANK; i++) AddImage((EImage)i);
	ScoreText.Initialize(Canvas, 8);	//"-12345" 까지
	HitsText.Initialize(Canvas, 5);
	AccText.Initialize(Canvas, 4);		//"100%"
	DamagedText.Initialize(Canvas, 4);
	NumberText.Initialize(Canvas, ResultRecord::NUMBER_MAX);
	BestScore.Initialize(Canvas, 8);
	BestNumber.Initialize(Canvas, ResultRecord::NUMBER_MAX);
	BestTime.Initialize(Canvas, 10);	//"12-18 04:35" (공백은 글자 아님)
	BestStamp = MakeStamp();

	AddImage(RANK);
	for (FRankLine& L : Lines)
	{
		L.No.Initialize(Canvas, 2);
		L.Score.Initialize(Canvas, 8);
		L.Number.Initialize(Canvas, ResultRecord::NUMBER_MAX);
		L.Acc.Initialize(Canvas, 4);
		L.Time.Initialize(Canvas, 5);	//"04:35"
		L.Stamp = MakeStamp();
	}
	LoadLayout(true);
}

void ResultHud::LoadLayout(bool bAddMissing)
{
	std::string Path = FPPathManager::Get().GetAssetPath("Model/KM/UI_Layout.json");
	nlohmann::json J = nlohmann::json::parse(std::ifstream(Path), nullptr, false);
	if (J.is_discarded() || !J.is_object())	//형식이 틀림 → 기본값 · 이전 위치 유지 (파일은 안 덮어씀)
	{
		std::cout << "[ResultHud] UI_Layout.json 형식 오류 → 이전 위치 유지" << std::endl;
		return;
	}
	bool bAdded = false;
	for (FLayout& L : Layouts)
	{
		if (!J.contains(L.Key))
		{
			if (bAddMissing) { J[L.Key] = { { "X", Round2(L.X) }, { "Y", Round2(L.Y) }, { "S", Round2(L.S) } }; bAdded = true; }	//Round2 : float 그대로 쓰면 0.8999999 처럼 적힘
			continue;
		}
		L.X = J[L.Key].value("X", L.X);
		L.Y = J[L.Key].value("Y", L.Y);
		L.S = J[L.Key].value("S", L.S);
	}
	if (bAdded) std::ofstream(Path) << J.dump(2);
}

void ResultHud::HideAll()
{
	for (FPImage* I : Images) I->SetVisibility(false);
	for (SpriteText* T : { &ScoreText, &HitsText, &AccText, &DamagedText, &NumberText, &BestScore, &BestNumber, &BestTime }) T->Hide();
	BestStamp.Image->SetVisibility(false);
	for (FRankLine& L : Lines)
	{
		for (SpriteText* T : { &L.No, &L.Score, &L.Number, &L.Acc, &L.Time }) T->Hide();
		L.Stamp.Image->SetVisibility(false);
	}
}

void ResultHud::PlaceImage(EImage Img, ELayout L, float Scale)
{
	const FLayout& Lay = Layouts[L];
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Images[Img]))
	{
		Slot->Size = { IMAGE_DEF[Img].W * Lay.S * Scale, IMAGE_DEF[Img].H * Lay.S * Scale };
		Slot->Position = { Lay.X * Scale, Lay.Y * Scale };
	}
	Images[Img]->SetVisibility(true);
}

void ResultHud::ToScreen(ELayout L, EImage Img, float Px, float Py, float& OutX, float& OutY) const
{
	const FLayout& Lay = Layouts[L];
	OutX = Lay.X + (Px - IMAGE_DEF[Img].W * 0.5f) * Lay.S;
	OutY = Lay.Y + (Py - IMAGE_DEF[Img].H * 0.5f) * Lay.S;
}

void ResultHud::SetStamp(FStamp& St, char Grade, ELayout L, EImage Img, float Px, float Py, float Size, float Scale)
{
	int G = GradeIndex(Grade);
	if (G < 0) { St.Image->SetVisibility(false); return; }
	St.Mat->SetParameter(FPShaderType::PS, "UIConstantBuffer", "UVRect", FPVector4(G / 5.0f, 0.0f, 1.0f / 5.0f, 1.0f));
	float X, Y;
	ToScreen(L, Img, Px, Py, X, Y);
	float S = Size * Layouts[L].S;
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(St.Image)) { Slot->Size = { S * Scale, S * Scale }; Slot->Position = { X * Scale, Y * Scale }; }
	St.Image->SetVisibility(true);
}

void ResultHud::Tick(FPWorld* World)
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	bool bResult = Mode != nullptr && Mode->GetState().Phase == EPhase::Result && !Mode->IsPaused();
	if (!bResult)
	{
		if (bLastShown) HideAll();
		bLastShown = false;
		Canvas->UnregisterAsRootCanvas();
		return;
	}
	bLastShown = true;
	//보일 때만 Canvas 등록 : 엔진이 등록된 Canvas 는 안 보여도 매 프레임 자식 배치 · 정렬 · 화면 크기 RT 지우기 · 합성을 함 (프레임 크게 떨어짐)
	if (!bHidden) Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → 가장 위 (UI::Tick 순서)

	//다시 읽기 키 (오른Shift + O) : PhaseImageHud 와 같은 키 → 같은 파일을 둘 다 다시 읽음
	bool bPrevReload = bReloadHeld;
	bReloadHeld = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) && (GetAsyncKeyState('O') & 0x8000);
	if (bReloadHeld && !bPrevReload) LoadLayout(false);

	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	float Scale = (std::min)(W / 2560.0f, H / 1440.0f);	//PhaseImageHud 와 같은 비율
	Canvas->SetCanvasSize({ W, H });

	const ResultRecord& Record = Mode->GetRecord();
	const std::vector<ResultRecord::RankRow>& Rows = Record.GetRows();
	bool bRank = Record.IsRankingOpen();
	float X, Y;
	char Buf[32];

	//결과 패널들 (랭킹이 열리면 숨김)
	if (!bRank)
	{
		Images[RANK]->SetVisibility(false);
		for (FRankLine& L : Lines)
		{
			for (SpriteText* T : { &L.No, &L.Score, &L.Number, &L.Acc, &L.Time }) T->Hide();
			L.Stamp.Image->SetVisibility(false);
		}

		int G = GradeIndex(Mode->GetState().Grade);	//P+6 로 바로 오면 없음 → 인장 안 그림
		for (int i = GRADE_S; i <= GRADE_D; i++)
		{
			if (i == G) PlaceImage((EImage)i, L_GRADE, Scale);
			else Images[i]->SetVisibility(false);
		}

		PlaceImage(PANEL, L_PANEL, Scale);
		Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
		if (PlayerShip != nullptr)
		{
			const KMPlayerState& P = PlayerShip->PlayerState;
			ToScreen(L_PANEL, PANEL, SCORE_X, SCORE_Y, X, Y);
			ScoreText.Set(std::to_string(P.Score), X, Y, SCORE_H * Layouts[L_PANEL].S, 0, Scale, SCORE_MAXW * Layouts[L_PANEL].S, GOLD);
			ToScreen(L_PANEL, PANEL, ROW_RIGHT, HITS_Y, X, Y);
			HitsText.Set(std::to_string(P.Hits), X, Y, ROW_H * Layouts[L_PANEL].S, 1, Scale);
			snprintf(Buf, sizeof(Buf), "%.0f%%", P.Shots > 0 ? 100.0f * P.Hits / P.Shots : 0.0f);
			ToScreen(L_PANEL, PANEL, ROW_RIGHT, ACC_Y, X, Y);
			AccText.Set(Buf, X, Y, ROW_H * Layouts[L_PANEL].S, 1, Scale);
			ToScreen(L_PANEL, PANEL, ROW_RIGHT, DAMAGED_Y, X, Y);
			DamagedText.Set(std::to_string(P.Damaged), X, Y, ROW_H * Layouts[L_PANEL].S, 1, Scale, 0.0f, RED);
		}

		//번호 칸 : 이번 결과가 저장됐을 때만 (P+6 로 바로 오면 저장 안 함). 저장된 번호 = 금색
		if (Record.IsSaved())
		{
			PlaceImage(NUMBER, L_NUMBER, Scale);
			ToScreen(L_NUMBER, NUMBER, NUM_X, NUM_Y, X, Y);
			if (Record.GetNumber().empty()) NumberText.Hide();
			else NumberText.Set(ToNarrow(Record.GetNumber()), X, Y, NUM_H * Layouts[L_NUMBER].S, 0, Scale, NUM_MAXW * Layouts[L_NUMBER].S, Record.IsNumberSaved() ? GOLD : WHITE);
		}
		else { Images[NUMBER]->SetVisibility(false); NumberText.Hide(); }

		//최고 기록 : 저장된 기록이 있을 때만
		if (!Rows.empty())
		{
			const ResultRecord::RankRow& B = Rows[0];
			float Hs = BEST_H * Layouts[L_BEST].S, Ws = BEST_MAXW * Layouts[L_BEST].S;
			PlaceImage(BEST, L_BEST, Scale);
			ToScreen(L_BEST, BEST, BEST_X, BEST_SCORE_Y, X, Y);
			BestScore.Set(std::to_string(B.Score), X, Y, Hs, -1, Scale, Ws, GOLD);
			ToScreen(L_BEST, BEST, BEST_X, BEST_NUMBER_Y, X, Y);
			BestNumber.Set(B.Number.empty() ? "-" : B.Number, X, Y, Hs, -1, Scale, Ws);
			ToScreen(L_BEST, BEST, BEST_X, BEST_TIME_Y, X, Y);
			BestTime.Set(B.When.size() >= 16 ? B.When.substr(5, 11) : B.When, X, Y, Hs, -1, Scale, Ws);	//"12-18 04:35"
			SetStamp(BestStamp, B.Grade, L_BEST, BEST, BEST_STAMP_X, BEST_STAMP_Y, BEST_STAMP_SIZE, Scale);

			//신기록 : 이번 판이 1위면 배너 제목 옆에 두근거리며 (상태 시간 기준 → 일시정지 중엔 멈춤)
			if (Record.IsNewBest())
			{
				float Pulse = NEW_SCALE * Layouts[L_BEST].S * (1.0f + NEW_PULSE * std::sin(Mode->GetState().PhaseTime * NEW_PULSE_SPEED));
				ToScreen(L_BEST, BEST, NEW_X, NEW_Y, X, Y);
				if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Images[NEW_BEST]))
				{
					Slot->Size = { IMAGE_DEF[NEW_BEST].W * Pulse * Scale, IMAGE_DEF[NEW_BEST].H * Pulse * Scale };
					Slot->Position = { X * Scale, Y * Scale };
				}
				Images[NEW_BEST]->SetVisibility(true);
			}
			else Images[NEW_BEST]->SetVisibility(false);
		}
		else
		{
			Images[BEST]->SetVisibility(false);
			Images[NEW_BEST]->SetVisibility(false);
			for (SpriteText* T : { &BestScore, &BestNumber, &BestTime }) T->Hide();
			BestStamp.Image->SetVisibility(false);
		}
		return;
	}

	//명예의 전당 (L) : 결과 패널들은 숨기고 보드만
	for (int i = 0; i < RANK; i++) Images[i]->SetVisibility(false);
	for (SpriteText* T : { &ScoreText, &HitsText, &AccText, &DamagedText, &NumberText, &BestScore, &BestNumber, &BestTime }) T->Hide();
	BestStamp.Image->SetVisibility(false);

	PlaceImage(RANK, L_RANK, Scale);
	float Hs = RANK_H * Layouts[L_RANK].S, Ws = RANK_MAXW * Layouts[L_RANK].S;
	for (int i = 0; i < ResultRecord::RANK_MAX; i++)
	{
		FRankLine& L = Lines[i];
		if (i >= (int)Rows.size())
		{
			for (SpriteText* T : { &L.No, &L.Score, &L.Number, &L.Acc, &L.Time }) T->Hide();
			L.Stamp.Image->SetVisibility(false);
			continue;
		}
		const ResultRecord::RankRow& R = Rows[i];
		float Ry = RANK_ROW_Y[i];
		if (i >= RANK_MEDALS) { ToScreen(L_RANK, RANK, RANK_COL_NO, Ry, X, Y); L.No.Set(std::to_string(i + 1), X, Y, Hs, 0, Scale, Ws); }
		else L.No.Hide();
		SetStamp(L.Stamp, R.Grade, L_RANK, RANK, RANK_COL_GRADE, Ry, RANK_STAMP_SIZE, Scale);
		ToScreen(L_RANK, RANK, RANK_COL_SCORE, Ry, X, Y);
		L.Score.Set(std::to_string(R.Score), X, Y, Hs, 0, Scale, Ws, i == 0 ? GOLD : WHITE);
		ToScreen(L_RANK, RANK, RANK_COL_NUMBER, Ry, X, Y);
		L.Number.Set(R.Number.empty() ? "-" : R.Number, X, Y, Hs, 0, Scale, Ws);
		ToScreen(L_RANK, RANK, RANK_COL_ACC, Ry, X, Y);
		L.Acc.Set(R.Acc, X, Y, Hs, 0, Scale, Ws);
		ToScreen(L_RANK, RANK, RANK_COL_TIME, Ry, X, Y);
		L.Time.Set(R.When.size() >= 16 ? R.When.substr(11, 5) : R.When, X, Y, Hs, 0, Scale, Ws);	//"04:35"
	}
}

void ResultHud::SetHidden(bool bHide)
{
	bHidden = bHide;	//다시 켤 때 등록은 Tick 이 보일 때만 함
	if (bHide) Canvas->UnregisterAsRootCanvas();
}

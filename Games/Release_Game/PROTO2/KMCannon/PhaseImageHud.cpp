#include "PhaseImageHud.h"
#include "KMGameMode.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include <Windows.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
	//밀어내기 : 자기 상태가 끝날 때 숨지 않고 SlideY 만큼 (2560×1440 기준 픽셀, 위 - · 아래 +) SLIDE_SPEED 로 움직인 뒤 숨는 이미지
	const float SLIDE_SPEED = 88.0f;	//초당 픽셀 (2560×1440 기준). 88 = 176 px 를 2 초 (P2 길이) 에
	float GetSlideY(const std::string& Name)
	{
		if (Name == "P1_3_upR_dds") return -176.0f;		//P1 위 검정 띠 (높이 176) → 위로
		if (Name == "P1_2_bottomR_dds") return 176.0f;	//P1 아래 검정 띠 (높이 176) → 아래로
		return 0.0f;
	}

	//상태 안 시간표 : 그 상태에 들어온 뒤 (PhaseTime) 몇 초에 서서히 켜고 · 끌지 (음수 = 안 함 → 들어오자마자 보임 · 안 사라짐)
	struct FTimeline { float InStart = -1, OutStart = -1; };
	const float FADE_IN_TIME = 1.0f;	//서서히 켜지는 시간 (초)
	const float FADE_OUT_TIME = 1.0f;	//서서히 사라지는 시간 (초)
	FTimeline GetTimeline(const std::string& Name)
	{
		if (Name == "P3_1_ready_dds") return { 3.0f, -1.0f };	//P3 : 3 초 뒤 서서히 켬
		if (Name == "P5_1_Fight_dds") return { -1.0f, 3.0f };	//P5 : 바로 보이고 3 초 뒤 서서히 사라짐
		if (Name == "P6_1_ready_dds") return { 5.0f, -1.0f };	//P6 : 5 초 뒤 서서히 켬
		return {};												//P4_1_ready 등 : 들어오자마자 보이고 그대로
	}
	float TimelineOpacity(const FTimeline& T, float Time)
	{
		float A = 1.0f;
		if (T.InStart >= 0) A = (std::min)((std::max)((Time - T.InStart) / FADE_IN_TIME, 0.0f), 1.0f);
		if (T.OutStart >= 0) A = (std::min)(A, (std::max)(1.0f - (Time - T.OutStart) / FADE_OUT_TIME, 0.0f));
		return A;
	}

	//파일 이름 "<키>_<순서>_..." 에서 키 · 순서 읽기. 규칙에 안 맞으면 false
	bool ParseName(const std::string& Stem, int EscKey, int& OutKey, int& OutOrder)
	{
		size_t A = Stem.find('_');
		if (A == std::string::npos) return false;
		size_t B = Stem.find('_', A + 1);
		std::string Key = Stem.substr(0, A);
		std::string Order = Stem.substr(A + 1, (B == std::string::npos ? Stem.size() : B) - A - 1);
		if (Order.empty() || !std::all_of(Order.begin(), Order.end(), ::isdigit)) return false;
		std::transform(Key.begin(), Key.end(), Key.begin(), ::toupper);

		if (Key == "ESC") OutKey = EscKey;
		else if (Key.size() == 2 && Key[0] == 'P' && Key[1] >= '0' && Key[1] < '0' + (int)EPhase::COUNT) OutKey = Key[1] - '0';
		else return false;
		OutOrder = std::stoi(Order);
		return true;
	}

	//DDS 머리에서 크기 읽기 (높이 = 12, 너비 = 16 바이트 위치)
	bool ReadDdsSize(const std::string& Path, float& OutW, float& OutH)
	{
		std::ifstream File(Path, std::ios::binary);
		char Head[20] = {};
		if (!File.read(Head, sizeof(Head)) || std::string(Head, 4) != "DDS ") return false;
		uint32_t H = 0, W = 0;
		memcpy(&H, Head + 12, 4);
		memcpy(&W, Head + 16, 4);
		OutW = (float)W; OutH = (float)H;
		return true;
	}
}

PhaseImageHud::~PhaseImageHud()
{
	//Canvas 는 자식을 지우지 않음 → 만든 쪽에서 지움
	for (Entry& E : Entries) delete E.Image;
	delete Canvas;
}

void PhaseImageHud::Initialize()
{
	//이미지 목록 : 텍스처 json 은 Loader_KMCannon 이 같은 폴더를 통째로 불러 둠
	std::error_code Err;
	std::vector<std::pair<Entry, std::pair<std::string, std::pair<float, float>>>> Found;	//(키 · 순서, (텍스처 이름, 크기))
	for (const auto& File : std::filesystem::directory_iterator(FPPathManager::Get().GetAssetPath("Texture/KM/UI"), Err))
	{
		if (File.path().extension() != ".json") continue;
		if (File.path().stem().string().find("_num") != std::string::npos) continue;	//숫자 시트 (P5_1_num 등) = 통째로 안 그림, BattleTimeHud 가 잘라 씀
		Entry E;
		if (!ParseName(File.path().stem().string(), ESC_KEY, E.Key, E.Order)) continue;

		nlohmann::json J = nlohmann::json::parse(std::ifstream(File.path()), nullptr, false);
		if (J.is_discarded() || !J.contains("Name") || !J.contains("Path")) continue;
		float W = 0, H = 0;
		std::string Path = J["Path"].get<std::string>();
		if (!ReadDdsSize(FPPathManager::Get().GetAssetPath("TextureResource/" + Path), W, H))
		{
			std::cout << "[PhaseImageHud] DDS 크기 못 읽음 : " << Path << std::endl;
			continue;
		}
		Found.push_back({ E, { J["Name"].get<std::string>(), { W, H } } });
	}
	//키 (상태 → ESC) · 순서 작은 것부터 → 나중에 넣은 것이 위에 그려짐
	std::sort(Found.begin(), Found.end(), [](const auto& A, const auto& B)
		{ return A.first.Key != B.first.Key ? A.first.Key < B.first.Key : A.first.Order < B.first.Order; });

	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();
	for (auto& F : Found)
	{
		Entry E = F.first;
		E.W = F.second.second.first;
		E.H = F.second.second.second;
		E.Name = F.second.first;
		E.SlideY = GetSlideY(E.Name);
		E.Image = new FPImage();
		E.Image->SetTextureName(F.second.first);
		E.Image->SetVisibility(false);
		Canvas->AddChild(E.Image);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(E.Image))	//화면 가운데 (크기는 Tick 에서 해상도 비율로)
		{
			Slot->AnchorMin = { 0.5f, 0.5f };
			Slot->AnchorMax = { 0.5f, 0.5f };
			Slot->Alignment = { 0.5f, 0.5f };
		}
		Entries.push_back(E);
	}
	std::cout << "[PhaseImageHud] UI 이미지 " << Entries.size() << " 개" << std::endl;

	//UI_Layout.json 에 없는 이미지는 0, 0 으로 채워 저장 → 한 파일에서 모든 이미지 위치를 고칠 수 있게
	std::string LayoutPath = FPPathManager::Get().GetAssetPath("Model/KM/UI_Layout.json");
	nlohmann::json J = nlohmann::json::parse(std::ifstream(LayoutPath), nullptr, false);
	if (J.is_discarded() || !J.is_object()) J = nlohmann::json::object();
	bool bAdded = false;
	for (const Entry& E : Entries)
	{
		if (J.contains(E.Name)) continue;
		J[E.Name] = { { "X", 0 }, { "Y", 0 } };
		bAdded = true;
	}
	if (bAdded) std::ofstream(LayoutPath) << J.dump(2);
	LoadLayout();
}

void PhaseImageHud::LoadLayout()
{
	std::string LayoutPath = FPPathManager::Get().GetAssetPath("Model/KM/UI_Layout.json");
	nlohmann::json J = nlohmann::json::parse(std::ifstream(LayoutPath), nullptr, false);
	if (J.is_discarded() || !J.is_object())	//형식이 틀림 → 이전 위치 유지, 고친 뒤 다시 읽기 키
	{
		std::cout << "[PhaseImageHud] UI_Layout.json 형식 오류 → 이전 위치 유지" << std::endl;
		return;
	}
	for (Entry& E : Entries)
	{
		const nlohmann::json& P = J.contains(E.Name) ? J[E.Name] : nlohmann::json::object();
		E.X = P.value("X", 0.0f);
		E.Y = P.value("Y", 0.0f);
	}
	std::cout << "[PhaseImageHud] UI_Layout.json 읽음" << std::endl;
}

void PhaseImageHud::ApplyLayout(float ScreenW, float ScreenH)
{
	//2560×1440 기준 비율 (가로 · 세로 중 작은 쪽 = 비율 유지, 안 잘림)
	Scale = (std::min)(ScreenW / 2560.0f, ScreenH / 1440.0f);
	Canvas->SetCanvasSize({ ScreenW, ScreenH });
	for (Entry& E : Entries) ApplySlot(E);
}

void PhaseImageHud::ApplySlot(Entry& E)
{
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(E.Image)) { Slot->Size = { E.W * Scale, E.H * Scale }; Slot->Position = { E.X * Scale, (E.Y + E.SlideOffset) * Scale }; }
}

void PhaseImageHud::FadeOut(const std::string& Name, float Seconds)
{
	for (Entry& E : Entries)
	{
		if (E.Name != Name) continue;
		E.FadeTime = E.FadeLeft = Seconds;
		E.Image->SetOpacity(1.0f);
		E.Image->SetVisibility(Seconds > 0);	//0 초 = 바로 숨김
	}
}

void PhaseImageHud::Tick(FPWorld* World)
{
	//사라지는 중인 이미지 : 게임 시간으로 투명도 1 → 0, 끝나면 숨기고 투명도 되돌림
	float Dt = World->GetGameTimer()->DeltaTime();
	for (Entry& E : Entries)
	{
		if (E.FadeLeft <= 0) continue;
		E.FadeLeft -= Dt;
		E.Image->SetOpacity((std::max)(E.FadeLeft, 0.0f) / E.FadeTime);
		if (E.FadeLeft > 0) continue;
		E.Image->SetVisibility(false);
		E.Image->SetOpacity(1.0f);
	}

	//밀려나는 중인 이미지 : 게임 시간으로 SLIDE_SPEED 만큼씩 SlideY 까지 이동, 끝나면 숨기고 제자리로
	for (Entry& E : Entries)
	{
		if (!E.bSliding) continue;
		float Dist = std::fabs(E.SlideY);
		float Moved = (std::min)(std::fabs(E.SlideOffset) + SLIDE_SPEED * Dt, Dist);
		E.SlideOffset = E.SlideY < 0 ? -Moved : Moved;
		if (Moved >= Dist)
		{
			E.bSliding = false;
			E.SlideOffset = 0;
			E.Image->SetVisibility(false);
		}
		ApplySlot(E);
	}

	//다시 읽기 키 (오른Shift + O) : 누른 순간 한 번만 UI_Layout.json 읽음
	bool bPrevReload = bReloadHeld;
	bReloadHeld = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) && (GetAsyncKeyState('O') & 0x8000);
	bool bReloaded = bReloadHeld && !bPrevReload;
	if (bReloaded) LoadLayout();

	//해상도가 바뀌었거나 다시 읽었을 때만 크기 · 위치 계산
	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	if (bReloaded || W != LastW || H != LastH)
	{
		LastW = W; LastH = H;
		ApplyLayout(W, H);
	}

	//상태 · 일시정지가 바뀐 때만 보이기 · 숨기기
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	int Phase = Mode != nullptr ? (int)Mode->GetState().Phase : -1;
	bool bPaused = Mode != nullptr && Mode->IsPaused();

	//시간표 있는 이미지 : 지금 상태 것만 매 프레임 투명도 (상태 들어온 뒤 시간 기준)
	if (Mode != nullptr)
	{
		float Time = Mode->GetState().PhaseTime;
		for (Entry& E : Entries)
		{
			if (E.Key != Phase) continue;
			FTimeline T = GetTimeline(E.Name);
			if (T.InStart >= 0 || T.OutStart >= 0) E.Image->SetOpacity(TimelineOpacity(T, Time));
		}
	}

	if (Phase == LastPhase && bPaused == bLastPaused) return;
	bool bPhaseChanged = Phase != LastPhase;
	int PrevPhase = LastPhase;
	LastPhase = Phase; bLastPaused = bPaused;
	for (Entry& E : Entries)	//설정창 중에도 상태 이미지는 그대로 (ESC 가 위에 덮음)
	{
		bool bShow = E.Key == ESC_KEY ? bPaused : E.Key == Phase;
		if (bShow && E.FadeLeft > 0) { E.FadeLeft = 0; E.Image->SetOpacity(1.0f); }	//다시 그 상태 → 사라지기 취소
		if (bShow && E.bSliding) { E.bSliding = false; E.SlideOffset = 0; ApplySlot(E); }	//다시 그 상태 → 밀어내기 취소
		//자기 상태가 막 끝남 + SlideY 있음 → 숨기지 않고 밀어내기 시작
		if (bPhaseChanged && E.Key == PrevPhase && E.SlideY != 0) E.bSliding = true;
		E.Image->SetVisibility(bShow || E.FadeLeft > 0 || E.bSliding);
	}

	//상태가 바뀐 순간 연출 (일시정지 켜고 끌 때는 아님)
	if (bPhaseChanged && Phase == (int)EPhase::LobbyToSail) FadeOut("P1_1_Title_dds", Mode->GetPhaseDuration());	//P2 동안 P1 타이틀 사라짐
}

void PhaseImageHud::SetHidden(bool bHide)
{
	if (bHide) Canvas->UnregisterAsRootCanvas();
	else Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → 켤 때 순서 지켜서 부름 (UI::Tick)
}

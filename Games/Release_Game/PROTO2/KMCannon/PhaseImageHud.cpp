#include "PhaseImageHud.h"
#include "../GameFont.h"
#include "TimerUIWidget.h"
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
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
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
		else if (Key.size() == 2 && Key[0] == 'P' && Key[1] >= '1' && Key[1] < '1' + (int)EPhase::COUNT) OutKey = Key[1] - '1';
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
	delete Canvas;
	for (Entry& E : Entries) delete E.Image;
}

void PhaseImageHud::Initialize()
{
	//이미지 목록 : 텍스처 json 은 Loader_KMCannon 이 같은 폴더를 통째로 불러 둠
	std::error_code Err;
	std::vector<std::pair<Entry, std::pair<std::string, std::pair<float, float>>>> Found;	//(키 · 순서, (텍스처 이름, 크기))
	for (const auto& File : std::filesystem::directory_iterator(FPPathManager::Get().GetAssetPath("Texture/KM/UI"), Err))
	{
		if (File.path().extension() != ".json") continue;
		Entry E;
		if (!ParseName(File.path().stem().string(), ESC_KEY, E.Key, E.Order)) continue;

		nlohmann::json J = nlohmann::json::parse(std::ifstream(File.path()), nullptr, false);
		if (J.is_discarded() || !J.contains("Name") || !J.contains("Path")) continue;
		const std::string TextureName = J["Name"].get<std::string>();
		if (TextureName == TimerUIWidget::PanelTexture || TextureName == "p5_2_proto2-timer-label-ko-panel-size_dds") continue;
		float W = 0, H = 0;
		std::string Path = J["Path"].get<std::string>();
		if (!ReadDdsSize(FPPathManager::Get().GetAssetPath("TextureResource/" + Path), W, H))
		{
			std::cout << "[PhaseImageHud] DDS 크기 못 읽음 : " << Path << std::endl;
			continue;
		}
		Found.push_back({ E, { TextureName, { W, H } } });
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
	InitializeControls();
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

// 메뉴 테두리와 버튼은 유지하고 항해 조작표는 글자로 표시
void PhaseImageHud::InitializeControls()
{
	const TCHAR* Labels[ControlCount][2] = {
		{ _T("L 스틱 좌우"), _T("선회") },
		{ _T("D-Pad ↑↓"), _T("항해 속도 1~3단계 · 기본 2단계") },
		{ _T("R 스틱"), _T("시점 회전") },
		{ _T("A 유지"), _T("돌진 · 놓으면 선택 속도로 복귀") },
		{ _T("LT 유지"), _T("조준") },
		{ _T("LT + R 스틱"), _T("조준 목표 이동") },
		{ _T("RT"), _T("발사 · 조준 중 표적 발사") }
	};
	ControlPanel.SetTextureName("LoadingWhite");
	ControlPanel.SetTintColor({ 0.06f, 0.12f, 0.2f, 1 });
	Canvas->AddChild(&ControlPanel);
	for (int i = 0; i < ControlCount; ++i)
	{
		Keycaps[i].SetTextureName("LoadingWhite");
		Keycaps[i].SetTintColor({ 0.98f, 0.9f, 0.72f, 1 });
		Keys[i].SetFont(GameFont::NAME);
		Keys[i].SetCenterHorizontally(true);
		Keys[i].SetColor({ 0.06f, 0.12f, 0.2f, 1 });
		Keys[i].SetText(Labels[i][0]);
		Actions[i].SetFont(GameFont::NAME);
		Actions[i].SetColor({ 1, 0.97f, 0.9f, 1 });
		Actions[i].SetText(Labels[i][1]);
		Canvas->AddChild(&Keycaps[i]);
		Canvas->AddChild(&Keys[i]);
		Canvas->AddChild(&Actions[i]);
	}
	ShowControls(false);
}

void PhaseImageHud::PlaceControls(const Entry& E, float Scale)
{
	auto Place = [&](FPWidget& Widget, float X, float Y, float W, float H)
	{
		auto* Slot = Canvas->GetSlot(&Widget);
		Slot->AnchorMin = Slot->AnchorMax = { 0.5f, 0.5f };
		Slot->Alignment = { 0, 0.5f };
		Slot->Position = { (E.X + X - E.W * 0.5f) * Scale, (E.Y + Y - E.H * 0.5f) * Scale };
		Slot->Size = { W * Scale, H * Scale };
	};
	Place(ControlPanel, 46, 386, 500, 264);
	for (int i = 0; i < ControlCount; ++i)
	{
		const float Y = 275.0f + i * 37;
		Place(Keycaps[i], 63, Y, 154, 30);
		Place(Keys[i], 63, Y, 154, 19);
		Place(Actions[i], 236, Y, 306, 19);
		Keys[i].SetFontScale(0.5f * Scale);
		Actions[i].SetFontScale(0.52f * Scale);
	}
}

void PhaseImageHud::ShowControls(bool bShow)
{
	ControlPanel.SetVisibility(bShow);
	for (int i = 0; i < ControlCount; ++i)
	{
		Keycaps[i].SetVisibility(bShow);
		Keys[i].SetVisibility(bShow);
		Actions[i].SetVisibility(bShow);
	}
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
	float Scale = (std::min)(ScreenW / 2560.0f, ScreenH / 1440.0f);
	Canvas->SetCanvasSize({ ScreenW, ScreenH });
	for (Entry& E : Entries)
	{
		if (E.Key == ESC_KEY && E.Order == 2) PlaceControls(E, Scale);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(E.Image)) { Slot->Size = { E.W * Scale, E.H * Scale }; Slot->Position = { E.X * Scale, E.Y * Scale }; }
	}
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

	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	if (W != LastW || H != LastH)
	{
		LastW = W; LastH = H;
		ApplyLayout(W, H);
	}

	//상태 · 일시정지가 바뀐 때만 보이기 · 숨기기
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	const bool bFreeCam = Mode && Mode->GetInputMode() == EGameInputMode::FreeCam;
	int Phase = Mode && !bFreeCam ? (int)Mode->GetState().Phase : -1;
	bool bMenuOpen = Mode != nullptr && Mode->IsMenuOpen();
	if (Phase == LastPhase && bMenuOpen == bLastMenuOpen) return;
	bool bPhaseChanged = Phase != LastPhase;
	LastPhase = Phase; bLastMenuOpen = bMenuOpen;
	ShowControls(bMenuOpen);
	for (Entry& E : Entries)
	{
		const bool bShow = E.Key == Phase;
		if (bShow && E.FadeLeft > 0) { E.FadeLeft = 0; E.Image->SetOpacity(1.0f); }	//다시 그 상태 → 사라지기 취소
		E.Image->SetVisibility(E.Key == ESC_KEY ? bMenuOpen : !bMenuOpen && !bFreeCam && (bShow || E.FadeLeft > 0));
	}

	//상태가 바뀐 순간 연출 (일시정지 켜고 끌 때는 아님)
	if (!bMenuOpen && bPhaseChanged && Phase == (int)EPhase::LobbyToSail) FadeOut("P1_1_Title_dds", Mode->GetPhaseDuration());	//P2 동안 P1 타이틀 사라짐
}

void PhaseImageHud::SetHidden(bool bHide)
{
	if (bHide) Canvas->UnregisterAsRootCanvas();
	else Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → 켤 때 순서 지켜서 부름 (KMHud::Tick)
}

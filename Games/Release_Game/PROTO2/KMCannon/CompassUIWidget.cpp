#include "CompassUIWidget.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "../Ship.h"
#include "../GameFont.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace
{
	constexpr float TOP = 12.0f;
	constexpr float WIDTH = 1120.0f;
	constexpr float ROW_TOP = 38.0f;
	constexpr float ROW_HEIGHT = 34.0f;
	constexpr float MARKER_WIDTH = 88.0f;
	constexpr int BASE_ROWS = 3;

	float Bearing(const FPVector3& Direction)
	{
		return RadToDeg(std::atan2(Direction.x, Direction.z));
	}

	const char* IconFor(const std::string& ModelId)
	{
		if (ModelId == "shipPinnacePBR") return "CompassShip_Pinnace";
		if (ModelId == "frigate") return "CompassShip_Frigate";
		if (ModelId == "panokseon") return "CompassShip_Panokseon";
		if (ModelId == "turtleship") return "CompassShip_TurtleShip";
		if (ModelId == "turtleshipHD") return "CompassShip_TurtleShipHD";
		return "CompassShip_Pinnace";
	}

	void ConfigureText(FPTextBlock& Text)
	{
		Text.SetFont(GameFont::NAME);
		Text.SetCenterHorizontally(true);
	}
}

CompassUIWidget::CompassUIWidget()
{
	const FPVector4 TickColor = { 0.90f, 0.66f, 0.28f, 1.0f };
	for (auto& Tick : Ticks)
	{
		Tick.SetTextureName("LoadingWhite");
		Tick.SetTintColor(TickColor);
		AddChild(&Tick);
	}
	CenterTick.SetTextureName("LoadingWhite");
	CenterTick.SetTintColor({ 1.0f, 0.75f, 0.26f, 1.0f });
	AddChild(&CenterTick);

	const TCHAR* Labels[] = { _T("N"), _T("NE"), _T("E"), _T("SE"), _T("S"), _T("SW"), _T("W"), _T("NW") };
	for (int i = 0; i < 8; ++i)
	{
		ConfigureText(Directions[i]);
		Directions[i].SetColor({ 1.0f, 0.83f, 0.47f, 1.0f });
		Directions[i].SetText(Labels[i]);
		AddChild(&Directions[i]);
	}
	ConfigureText(HeadingText);
	HeadingText.SetColor({ 1.0f, 0.75f, 0.26f, 1.0f });
	AddChild(&HeadingText);
	for (int i = 0; i < 11; ++i) AddMarker();
}

CompassUIWidget::~CompassUIWidget()
{
	RemoveAllChildren();
}

void CompassUIWidget::AddMarker()
{
	Marker& M = Markers.emplace_back();
	for (auto* Image : { &M.BearingTick, &M.Connector })
	{
		Image->SetTextureName("LoadingWhite");
		Image->SetTintColor({ 1.0f, 0.75f, 0.26f, 0.75f });
		AddChild(Image);
	}
	AddChild(&M.Icon);
	ConfigureText(M.Distance);
	AddChild(&M.Distance);
}

float CompassUIWidget::Update(const FPVector2& ScreenSize, Ship& Player, const std::vector<EnemyShip*>& Enemies)
{
	if (ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f || !Player.GetPlayerCamera())
	{
		Hide();
		return 0.0f;
	}
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);
	SetCanvasSize(ScreenSize);
	auto Place = [&](FPWidget& Widget, float X, float Y, float W, float H)
	{
		auto* Slot = GetSlot(&Widget);
		Slot->AnchorMin = Slot->AnchorMax = Slot->Alignment = { 0.5f, 0.0f };
		Slot->Position = { X * Scale, (TOP + Y) * Scale };
		Slot->Size = { W * Scale, H * Scale };
	};

	const FPVector3 Forward = Rotate(Player.GetPlayerCamera()->GetComponentQuat(), FPVector3(0.0f, 0.0f, 1.0f));
	if (Forward.x * Forward.x + Forward.z * Forward.z > 0.0001f)
	{
		Heading = Bearing(Forward);
		bHasHeading = true;
	}
	else if (!bHasHeading)
	{
		Heading = Player.GetActorRotation().y;
	}
	auto BearingX = [&](float Angle)
	{
		float Delta = std::remainder(Angle - Heading, 360.0f);
		if (Delta >= 180.0f) Delta -= 360.0f;
		return Delta * (WIDTH * 0.5f - 18.0f) / 180.0f;
	};

	const int Degrees = (static_cast<int>(std::lround(Heading)) % 360 + 360) % 360;
	if (Degrees != DisplayedHeading)
	{
		DisplayedHeading = Degrees;
		TCHAR Text[16];
		_stprintf_s(Text, _T("%03d°"), Degrees);
		HeadingText.SetText(Text);
	}
	HeadingText.SetFontScale(0.44f * Scale);
	Place(HeadingText, 0.0f, 0.0f, 54.0f, 19.0f);
	Place(CenterTick, 0.0f, 30.0f, 2.0f, 8.0f);
	for (int i = 0; i < 24; ++i)
	{
		const float X = BearingX(i * 15.0f);
		const bool bMajor = i % 3 == 0;
		Place(Ticks[i], X, 28.0f, 1.0f, bMajor ? 7.0f : 4.0f);
		if (bMajor)
		{
			auto& Label = Directions[i / 3];
			Label.SetFontScale(0.48f * Scale);
			Place(Label, X, 15.0f, 36.0f, 18.0f);
		}
	}

	std::array<std::vector<float>, BASE_ROWS> Rows;
	const FPVector3 PlayerLocation = Player.GetActorLocation();
	auto Next = Markers.begin();
	int RowCount = BASE_ROWS;
	for (auto* Enemy : Enemies)
	{
		const auto* Model = Enemy->GetModel();
		if (!Model || !Model->IsShown() || Enemy->GetHealth().IsDead() || Enemy->IsSinking()) continue;
		if (Next == Markers.end())
		{
			AddMarker();
			Next = std::prev(Markers.end());
		}

		FPVector3 Offset = Enemy->GetActorLocation() - PlayerLocation;
		Offset.y = 0.0f;
		const float Distance = Offset.Length();
		const float AnchorX = Distance > 0.001f ? BearingX(Bearing(Offset)) : 0.0f;
		constexpr float Limit = (WIDTH - MARKER_WIDTH) * 0.5f;
		const float Preferred = std::clamp(AnchorX, -Limit, Limit);
		float X = Preferred;
		int Row = BASE_ROWS;
		auto FindRow = [&](float Candidate)
		{
			for (int i = 0; i < BASE_ROWS; ++i)
			{
				const bool bFree = std::none_of(Rows[i].begin(), Rows[i].end(),
					[&](float Other) { return std::abs(Candidate - Other) < MARKER_WIDTH; });
				if (bFree) return i;
			}
			return BASE_ROWS;
		};
		Row = FindRow(X);
		if (Row == BASE_ROWS)
		{
			//세 행이 모두 겹치면 가장 가까운 빈 가로 위치에 마커를 배치
			float Best = WIDTH;
			for (float Candidate = -Limit; Candidate <= Limit; Candidate += MARKER_WIDTH * 0.5f)
			{
				const int CandidateRow = FindRow(Candidate);
				const float Shift = std::abs(Candidate - Preferred);
				if (CandidateRow == BASE_ROWS || Shift >= Best) continue;
				Best = Shift;
				X = Candidate;
				Row = CandidateRow;
			}
		}
		//기본 행을 모두 채운 레벨에서는 추가 행을 사용
		if (Row < BASE_ROWS) Rows[Row].push_back(X);
		else Row = RowCount++;

		Marker& M = *Next++;
		const char* Texture = IconFor(Model->GetShipType());
		if (M.TextureName != Texture)
		{
			M.TextureName = Texture;
			M.Icon.SetTextureName(Texture);
		}
		const bool bKilometers = Distance >= 1000.0f;
		const int Value = static_cast<int>(std::lround(bKilometers ? Distance / 10.0f : Distance));
		if (M.DistanceValue != Value || M.bKilometers != bKilometers)
		{
			TCHAR Text[32];
			if (bKilometers) _stprintf_s(Text, _T("%d.%02dkm"), Value / 100, Value % 100);
			else _stprintf_s(Text, _T("%dm"), Value);
			M.Distance.SetText(Text);
			M.DistanceValue = Value;
			M.bKilometers = bKilometers;
		}
		const float Y = ROW_TOP + Row * ROW_HEIGHT;
		M.Icon.SetVisibility(true);
		M.Distance.SetVisibility(true);
		M.Distance.SetFontScale(0.42f * Scale);
		Place(M.Icon, X - 26.0f, Y, 30.0f, 30.0f);
		Place(M.Distance, X + 15.0f, Y + 7.0f, 56.0f, 17.0f);
		const bool bShifted = std::abs(AnchorX - X) > 0.5f;
		M.BearingTick.SetVisibility(bShifted);
		M.Connector.SetVisibility(bShifted);
		if (bShifted)
		{
			Place(M.BearingTick, AnchorX, 34.0f, 2.0f, 5.0f);
			Place(M.Connector, (AnchorX + X) * 0.5f, Y, std::abs(AnchorX - X), 1.0f);
		}
	}
	for (; Next != Markers.end(); ++Next)
	{
		Next->Icon.SetVisibility(false);
		Next->Distance.SetVisibility(false);
		Next->BearingTick.SetVisibility(false);
		Next->Connector.SetVisibility(false);
	}
	const float Height = ROW_TOP + RowCount * ROW_HEIGHT;
	if (!bShown) RegisterAsRootCanvas();
	bShown = true;
	return (TOP + Height) * Scale;
}

void CompassUIWidget::Hide()
{
	if (bShown) UnregisterAsRootCanvas();
	bShown = false;
	bHasHeading = false;
}

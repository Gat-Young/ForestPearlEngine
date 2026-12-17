#include "SpriteText.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <algorithm>
#include <cstdio>

namespace
{
	//시트 안 글자 칸 (픽셀). Base = 그 줄의 바닥선 → 같은 줄 글자끼리 위아래가 맞음
	//  ponytail: 칸 간격이 고르지 않은 시트라 손으로 잰 값. 시트를 다시 뽑으면 여기도 다시 재기
	struct FGlyph { char C; float X0, X1, Y0, Y1, Base; };

	//Basic : P5_1_num (흰 고딕). 숫자 = 윗줄, 기호 = 아랫줄 (바닥선 545)
	const FGlyph BASIC_GLYPHS[] = {
		{ '0', 45, 142, 216, 333, 333 }, { '1', 186, 241, 216, 333, 333 }, { '2', 294, 381, 216, 333, 333 },
		{ '3', 423, 513, 216, 333, 333 }, { '4', 555, 650, 216, 333, 333 }, { '5', 692, 780, 216, 333, 333 },
		{ '6', 820, 912, 216, 333, 333 }, { '7', 951, 1034, 216, 333, 333 }, { '8', 1074, 1166, 216, 333, 333 },
		{ '9', 1207, 1298, 216, 333, 333 },
		{ '%', 460, 574, 424, 546, 545 }, { ':', 639, 670, 446, 532, 545 }, { '-', 1102, 1157, 484, 507, 545 },
		{ '.', 180, 210, 513, 544, 545 }, { '+', 951, 1031, 447, 527, 545 },
	};
	//Brush : P5_9_number (붓글씨 + 금 테두리). 0 ~ 5 윗줄, 6 ~ 9 · + · - 아랫줄. 세로는 줄 띠 통째 (글자마다 높낮이가 그대로 살아남)
	const FGlyph BRUSH_GLYPHS[] = {
		{ '0', 67, 246, 106, 370, 370 }, { '1', 302, 413, 106, 370, 370 }, { '2', 471, 672, 106, 370, 370 },
		{ '3', 683, 860, 106, 370, 370 }, { '4', 886, 1090, 106, 370, 370 }, { '5', 1098, 1288, 106, 370, 370 },
		{ '6', 52, 227, 404, 668, 668 }, { '7', 276, 448, 404, 668, 668 }, { '8', 485, 666, 404, 668, 668 },
		{ '9', 698, 858, 404, 668, 668 }, { '+', 897, 1078, 404, 668, 668 }, { '-', 1105, 1287, 404, 668, 668 },
	};

	//시트 : Cap = Height 가 가리키는 높이 (시트 픽셀), Gap = 글자 사이 (숫자 높이 × 이 값, 붓글씨는 기울어서 살짝 겹침)
	struct FSheet { const char* Texture; float W, H; const FGlyph* Glyphs; int Count; float Cap, Pad, Gap; };
	const FSheet SHEETS[] = {
		{ "P5_1_num_dds", 1344, 756, BASIC_GLYPHS, (int)(sizeof(BASIC_GLYPHS) / sizeof(FGlyph)), 117.0f, 4.0f, 0.08f },
		{ "P5_9_number_dds", 1344, 756, BRUSH_GLYPHS, (int)(sizeof(BRUSH_GLYPHS) / sizeof(FGlyph)), 264.0f, 3.0f, -0.06f },
	};
	const float SPACE = 0.35f;		//공백 너비 = 숫자 높이 × 이 값

	const FGlyph* Find(const FSheet& S, char C)
	{
		for (int i = 0; i < S.Count; i++) if (S.Glyphs[i].C == C) return &S.Glyphs[i];
		return nullptr;
	}
}

SpriteText::~SpriteText()
{
	//Canvas 는 자식을 지우지 않음 → 만든 쪽에서 지움. 재질은 FPImage 가 안 지움 (직접 넣은 재질)
	for (FPImage* G : Glyphs) delete G;
	for (FPMaterialInterface* M : Mats) delete M;
}

void SpriteText::Initialize(FPCanvasPanel* InCanvas, int MaxGlyph, ESpriteFont InFont)
{
	Canvas = InCanvas;
	Font = InFont;
	FPAssetManager* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	for (int i = 0; i < MaxGlyph; i++)
	{
		FPMaterialInterface* M = Assets->MakeMaterial("UISpriteMaterial", true);
		FPImage* G = new FPImage();
		G->SetMaterial(M);
		G->SetTextureName(SHEETS[(int)Font].Texture);
		G->SetVisibility(false);
		Canvas->AddChild(G);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(G))	//화면 가운데 기준
		{
			Slot->AnchorMin = { 0.5f, 0.5f };
			Slot->AnchorMax = { 0.5f, 0.5f };
			Slot->Alignment = { 0.5f, 0.5f };
		}
		Glyphs.push_back(G);
		Mats.push_back(M);
	}
}

void SpriteText::Hide()
{
	if (LastKey.empty()) return;
	for (FPImage* G : Glyphs) G->SetVisibility(false);
	LastKey.clear();
}

void SpriteText::Set(const std::string& Text, float X, float Y, float Height, int Align, float Scale, float MaxWidth, const FPVector4& Color)
{
	char Key[160];
	snprintf(Key, sizeof(Key), "%s|%.2f|%.2f|%.2f|%d|%.4f|%.1f|%.2f,%.2f,%.2f,%.2f", Text.c_str(), X, Y, Height, Align, Scale, MaxWidth, Color.x, Color.y, Color.z, Color.w);
	if (LastKey == Key) return;
	LastKey = Key;
	const FSheet& Sh = SHEETS[(int)Font];

	//줄 너비 (2560 기준 픽셀) → 너무 넓으면 줄임
	float GlyphScale = Height / Sh.Cap;	//시트 픽셀 → 화면 (2560 기준) 픽셀
	float Total = 0;
	int N = 0;
	for (char C : Text)
	{
		const FGlyph* G = Find(Sh, C);
		if (C != ' ' && G == nullptr) continue;
		Total += (N++ > 0 ? Sh.Gap * Height : 0) + (G ? (G->X1 - G->X0 + Sh.Pad * 2) * GlyphScale : SPACE * Height);
	}
	if (MaxWidth > 0 && Total > MaxWidth) { float f = MaxWidth / Total; GlyphScale *= f; Height *= f; Total = MaxWidth; }

	float Cur = Align < 0 ? X : (Align == 0 ? X - Total * 0.5f : X - Total);
	size_t k = 0;
	bool bFirst = true;
	for (char C : Text)
	{
		const FGlyph* G = Find(Sh, C);
		if (C != ' ' && G == nullptr) continue;
		if (!bFirst) Cur += Sh.Gap * Height;
		bFirst = false;
		if (G == nullptr) { Cur += SPACE * Height; continue; }	//공백
		if (k >= Glyphs.size()) break;

		float X0 = G->X0 - Sh.Pad, X1 = G->X1 + Sh.Pad, Y0 = G->Y0 - Sh.Pad, Y1 = G->Y1 + Sh.Pad;
		Mats[k]->SetParameter(FPShaderType::PS, "UIConstantBuffer", "UVRect", FPVector4(X0 / Sh.W, Y0 / Sh.H, (X1 - X0) / Sh.W, (Y1 - Y0) / Sh.H));
		float CellW = (X1 - X0) * GlyphScale, CellH = (Y1 - Y0) * GlyphScale;
		float OffY = ((G->Y0 + G->Y1) * 0.5f - G->Base + Sh.Cap * 0.5f) * GlyphScale;	//숫자 가운데 기준 위아래 (기호는 바닥선 맞춤)
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Glyphs[k]))
		{
			Slot->Size = { CellW * Scale, CellH * Scale };
			Slot->Position = { (Cur + CellW * 0.5f) * Scale, (Y + OffY) * Scale };
		}
		Glyphs[k]->SetTintColor(Color);
		Glyphs[k]->SetVisibility(true);
		Cur += CellW;
		k++;
	}
	for (; k < Glyphs.size(); k++) Glyphs[k]->SetVisibility(false);
}

#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>
#include <vector>

class FPCanvasPanel;
class FPImage;
class FPMaterialInterface;

//숫자 시트 종류 : Basic = P5_1_num (흰 고딕, 0 ~ 9 + - : % .) · Brush = P5_9_number (붓글씨 금 테두리, 0 ~ 9 + -)
enum class ESpriteFont { Basic, Brush };

//숫자 시트 글자 줄 : 시트에서 글자 칸만 잘라 한 글자 = FPImage 하나로 그림
//  쓸 수 있는 글자 = 시트에 있는 것 + 공백 (그 밖은 건너뜀)
//  글자마다 UISpriteMaterial 을 따로 가짐 (UVRect = 시트 안 칸 위치)
//  위치 · 크기 = 2560×1440 기준, 화면 가운데에서 떨어진 픽셀 (오른쪽 · 아래 +). Scale = 지금 해상도 비율
//  BattleTimeHud (남은 시간) · ResultHud (결과 · 랭킹) 가 씀. 캔버스는 쓰는 쪽이 만들고 크기도 맞춤
class SpriteText
{
public:
	~SpriteText();
	void Initialize(FPCanvasPanel* InCanvas, int MaxGlyph, ESpriteFont InFont = ESpriteFont::Basic);	//Canvas 에 글자 이미지를 MaxGlyph 개 붙임 (붙인 순서 = 그리는 순서)
	//X · Y = 기준점 (Align -1 = 줄 왼쪽 끝, 0 = 가운데, 1 = 오른쪽 끝 · 세로는 숫자 가운데). Height = 숫자 높이
	//MaxWidth > 0 = 줄이 그보다 넓으면 그 너비에 맞게 통째로 줄임
	void Set(const std::string& Text, float X, float Y, float Height, int Align, float Scale,
		float MaxWidth = 0.0f, const FPVector4& Color = FPVector4(1.0f, 1.0f, 1.0f, 1.0f));
	void Hide();

private:
	FPCanvasPanel* Canvas = nullptr;
	ESpriteFont Font = ESpriteFont::Basic;
	std::vector<FPImage*> Glyphs;
	std::vector<FPMaterialInterface*> Mats;
	std::string LastKey;	//지난번 Set 값 전부 → 같으면 다시 계산 안 함
};

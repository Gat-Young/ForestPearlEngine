#pragma once

//PROTO2 의 글자 설정 : 모든 FPTextComponent 가 같은 Font Asset(Assets/Font/JeonjuBold.json = jeonju_bold.sfont)을 씀
//.sfont 는 만들 때 크기(줄 간격 36px)가 정해진 Bitmap Font 라서, 기존 UI 의 줄 간격(15 ~ 20px)에 맞추려면 FontScale 로 줄여서 씀
namespace GameFont
{
	constexpr const char* NAME = "JeonjuBold";

	constexpr float SCALE_HUD = 0.4f;		//디버그 · 조준 · 단계 문구 (줄 간격 15px 안팎 : 36 × 0.4 = 14.4px)
	constexpr float SCALE_RESULT = 0.5f;	//결과 · 랭킹 문구 (줄 간격 18 ~ 20px : 36 × 0.5 = 18px)
	constexpr float SCALE_PROMPT = 0.9f;	//타이틀 하단 안내 문구 (1080p 높이 기준 : 36 × 0.9 = 32px. 다른 해상도는 높이 비율만큼 곱함)
}

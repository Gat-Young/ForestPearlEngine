#pragma once
#include "../GameStruct.h"	//ShipMaxHealth
#include <algorithm>

//배 체력 : 플레이어 Ship 과 EnemyShip 이 똑같이 가짐 (체력 바 위젯은 Current · Max 만 읽음)
//  죽음 (Current 0) 처리는 아직 없음 : 0 에서 멈출 뿐 침몰 · 승패 판정은 KMGameMode 에 나중에
struct ShipHealth
{
	float Max = ShipMaxHealth;
	float Current = ShipMaxHealth;

	void Init(float InMax) { Max = InMax > 0.0f ? InMax : 1.0f; Current = Max; }	//최대 체력을 정하고 가득 채움
	void Reset() { Current = Max; }													//처음부터 하기
	void TakeDamage(float Damage) { if (Damage > 0.0f) Current = (std::max)(0.0f, Current - Damage); }
	bool IsDead() const { return Current <= 0.0f; }
	float Ratio() const { return Max > 0.0f ? Current / Max : 0.0f; }	//0 ~ 1
};

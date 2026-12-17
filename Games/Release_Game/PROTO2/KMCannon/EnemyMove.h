#pragma once
#include "ForestPearlEngine/Define/FPMath.h"

class EnemyShip;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 이동 방식 (EnemyShip 이 지금 방식 하나에 맡김. 오른Shift + / 로 교체 → KMGameMode)
//
//  EnemyFormationMove : 진형 고정. 자리 = 플레이어 위치 + 레벨 상대 위치. 앞쪽 ENTRY_FROM 에서 미끄러져 등장
//  EnemySteerMove     : 조향. 플레이어 둘레 궤도대를 맴돌며 뱃머리 방향으로만 감 · 충돌 피하기 · 도망
//
enum class EEnemyMove { Formation, Steer, COUNT };

class EnemyMove
{
public:
	virtual ~EnemyMove() = default;
	virtual const char* Name() const = 0;

	//이 방식을 쓰기 시작할 때 (처음 · 방식 교체 · 안 보일 때 자리로). bSnap = 바로 자리로, 아니면 지금 위치 · 방향에서 이어서
	virtual void Start(EnemyShip& Ship, bool bSnap) = 0;
	virtual void BeginEntry(EnemyShip& Ship, float Duration) = 0;	//P+4 : 멀리서 나타나 자리로
	virtual void EndEntry(EnemyShip& Ship, bool bSnap) = 0;			//등장 끝 (bSnap = 안 보일 때 바로 자리로)
	virtual void Tick(EnemyShip& Ship, float dt) = 0;				//매 프레임 (안 보일 때도 불림)
	virtual FPVector3 Velocity() const = 0;							//지금 속도 (다른 적이 충돌 피할 때 씀)
	virtual void Scare(EnemyShip& Ship) {}							//짧은 시간에 여러 발 맞음 → 빠르게 도망 (기본 = 안 함 : 진형 고정)
};

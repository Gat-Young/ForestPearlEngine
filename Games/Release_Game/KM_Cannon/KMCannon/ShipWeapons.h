#pragma once
#include "API_KMCannon.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPWorld;

//////////////////////////////////////////////////////////////////////////////
//
// 배의 무기 : 어느 포를 어떻게 쏠지 정하는 곳 (엔진 컨트롤러 아님, Ship 이 하나 가짐)
//
//  Input_KMCannon  : 무슨 키가 눌렸나
//  ShipWeapons     : 무엇을 쏠까       ← 여기 (나중에 포 선택 · 쿨타임 등)
//  API_KMCannon    : 실제로 쏘기
//
class ShipWeapons
{
public:
	void Init(FPWorld* InWorld) { World = InWorld; }
	int Fire(API_KMCannon::ESide Side, bool bLight);		//배 전체 / 한쪽 뱃전 일제 사격, 쏜 개수
	int FireToward(const FPVector3& Target, bool bLight);	//Target 쪽을 볼 수 있는 포만, 쏜 개수

private:
	FPWorld* World = nullptr;
};

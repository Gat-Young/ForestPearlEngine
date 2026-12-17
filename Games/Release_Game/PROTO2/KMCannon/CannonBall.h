#pragma once
#include "../GameStruct.h"
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class HitIndicator;
class FPSceneComponent;
class FPStaticMeshComponent;
class FPMaterialInterface;
class CannonFireFX;
class FPRibbonMeshComponent;
class ShipModel;
class KMSound;

//포탄 종류 : 순서 = CannonBall.cpp 의 AMMO 표 순서
enum class AmmoType { Round, COUNT };

//맞은 표면 : 순서 = CannonFireFX.cpp 의 IMPACT 표 열 순서
enum class SurfaceType { Ground, Water, Air, Ship, COUNT };	//Air = 수명 끝 (공중에서 사라짐), Ship = 배에 맞음

//쏜 쪽 : 플레이어 · 적 모두 Frigate 로 쏘므로 클래스가 아니라 배마다 갖는 값 (연기 꼬리 = 적만, 나중에 피아 판정)
enum class ETeam { Player, Enemy };

//////////////////////////////////////////////////////////////////////////////
//
// 포탄 : 총구에서 튀어나가 중력으로 포물선을 그리며 날아감
//
//  - 레벨 JSON 에 한 개 놓는 월드 액터 (CannonFireFX 와 같은 방식 : 월드 원점, 자식 상대 위치 = 월드 위치)
//  - 대포가 Launch(총구 위치, 방향) 을 부름
//  - 풀 : BALL_MAX 개를 돌려씀 (땅에 닿거나 수명 끝 → SetActive(false) → 다음 발사에 재사용)
//
//  매 프레임 (오일러 적분)
//    v ← v + g·dt        (g = (0, -9.8, 0))
//    p ← p + v·dt
//
class CannonBall : public FPActor
{
private:
	struct Ball
	{
		FPStaticMeshComponent* Mesh = nullptr;
		FPRibbonMeshComponent* FlameRibbon = nullptr;
		FPMaterialInterface* Material = nullptr;	//쏠 때 타입 색으로 바꿈 (포탄마다 따로)
		AmmoType Type = AmmoType::Round;
		ETeam Team = ETeam::Player;
		FPVector3 Pos, Vel, Start, InitialVelocity;
		FShipCannonConfig Config;
		unsigned Mark = 0;
		float Duration = 0;
		bool bWater = false;		//위치, 속도 (m/s)
		float Age = 0;			//쏜 뒤 지난 시간 (초)
		float TrailDist = 0;	//지난 꼬리 퍼프 뒤로 날아간 거리 (m)
		bool  bLive = false;
		int   Whoosh = -1;	//날아가는 소리 칸 (KMSound, -1 = 없음)
	};

	static constexpr int BALL_MAX = 192;	//배 포구 34개 일제 사격 + 여유

	FPSceneComponent* Root = nullptr;		//월드 원점
	Ball Balls[BALL_MAX];
	CannonFireFX* FireFX = nullptr;		//착탄 이펙트 (레벨에 놓인 월드 액터)
	KMSound* Sound = nullptr;			//소리 (레벨에 놓인 월드 액터, 없으면 소리 없음)
	void Kill(Ball& b);				//포탄 끝 : 숨기고 날아가는 소리 돌려줌
	std::vector<ShipModel*> Ships;		//맞을 수 있는 배 (플레이어 · 적 모두. 쏜 쪽 팀은 안 맞음) : EnsureShips 가 프레임마다 모음
	float ShipsStamp = -1.0f;
	void EnsureShips();
	void UpdateFlightRibbons();
	HitIndicator* Marks = nullptr;

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	//쏜 순간 한 번 : Pos = 총구 (월드), Dir = 포신 방향 (월드, 정규화), Team = 쏜 쪽. 빈 칸 없으면 무시
	void KillAll();	//날아가는 포탄 전부 끝 (처음부터 하기)
	bool Launch(const FPVector3& Pos, const FPVector3& Dir, ETeam Team, const FShipCannonConfig& Config, unsigned Mark = 0, AmmoType Type = AmmoType::Round);
	//맞은 자리 처리 : 포탄이 떨어질 때 · 화면 중심 히트스캔이 같이 씀. Dir = 날아온 방향
	//HitShip 이 있으면 배 명중 (이펙트 · 불 · 점수 · 내 배면 흔들림), 없으면 Surface 착탄 (물이면 근처 배 흔들림)
	void Impact(AmmoType Type, ETeam Team, const FPVector3& Pos, const FPVector3& Dir, ShipModel* HitShip, SurfaceType Surface, float Damage, EShipHitFace Face);
	static float GetGravity();
	static FPVector3 Position(const FPVector3& Start, const FPVector3& Velocity, float Time);
	static ShipModel* Sweep(const std::vector<ShipModel*>& Models, ETeam Team, const FPVector3& From,
		const FPVector3& To, float& Fraction, EShipHitFace& Face);
	static float GetWaterY();	//물 높이 : 착탄 예고 (HitIndicator) 가 같은 값으로 계산
	static bool Landing(const FPVector3& Pos, const FPVector3& Vel, FPVector3& OutPos, float& OutTime);	//Pos 에서 Vel 로 쏜 포탄이 수면에 닿는 자리 (y = 물 높이) · 시간
	static bool CanReach(const FPVector3& Pos, const FPVector3& Aim, float Speed);
	static FPVector3 ArcDir(const FPVector3& Pos, const FPVector3& Aim, float Speed);
};

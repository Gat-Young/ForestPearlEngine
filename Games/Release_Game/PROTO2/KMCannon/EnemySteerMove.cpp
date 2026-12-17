#include "EnemySteerMove.h"
#include "EnemyShip.h"
#include "../Ship.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
	//조향 방식 (조정은 여기)
	//  자리(타겟) = 플레이어 둘레의 자기 궤도대 안 한 점. 각도 · 반지름이 천천히 오감 → 맴돌며 다가왔다 물러남
	//  배는 뱃머리 방향으로만 가고, 회전 · 속도는 플레이어 기준 ± 편차 (플레이어와 비슷하게 움직여야 안 어색함)

	//회전 · 속도 : 플레이어 기준
	const float TURN_SPEED_VAR = 2.0f;		//회전 속도 차이 (도/초) : 플레이어 ShipTurnSpeed ± 이 값 사이 랜덤
	const float SPEED_VAR = 1.5f;			//속도 차이 (m/초) : 플레이어 속도 ± 이 값 사이
	const float MIN_SPEED = 3.0f;			//최저 속도 (m/초) : 멈춘 채 제자리에서 돌지 않게
	const float FLEE_SPEED = 4.0f;			//도망칠 땐 플레이어보다 이만큼까지 빠르게 (m/초)
	const float CATCHUP_SPEED = 3.0f;		//자리에서 CATCHUP_DIST 넘게 멀어지면 (플레이어가 크게 돈 뒤 등) 이만큼까지 빠르게 (m/초)
	const float CATCHUP_DIST = 50.0f;		//(m)
	const float ACCEL = 1.0f;				//속도 바뀌는 빠르기 (m/초²)
	const float SPEED_GAIN = 0.15f;			//자리가 1 m 떨어질 때마다 더하는 속도 (1/초)
	const float ARRIVE_DIST = 25.0f;		//자리에서 이 거리 안이면 뱃머리를 진형 방향 (플레이어 방향) 으로 (m)
	const float FRAME_DELAY = 2.0f;			//궤도가 플레이어 방향을 늦게 따라가는 정도 (초) : 플레이어가 돌아도 휙 안 돎

	//궤도대 : 레벨 자리 (모델 location) 기준. 각도 · 반지름 = 레벨 자리 그대로, 거기서 아래만큼 오감
	const float SIDE_SWING = 10.0f;			//좌우로 오가는 폭 (m, 궤도 따라)
	const float RADIUS_SWING = 12.0f;		//가까워졌다 멀어졌다 폭 (m)
	const float RADIUS_MIN = 40.0f;			//이보다 가까이는 안 옴 (m)
	const float SWING_PERIOD_MIN = 80.0f;	//한 번 오가는 시간 (초) 최소 ~ 최대 사이 랜덤 (짧으면 플레이어 속도 ± 로 못 따라감)
	const float SWING_PERIOD_MAX = 120.0f;

	//떨어지기 · 도망
	//충돌 피하기 (다른 적 · 플레이어) : 지금 속도로 LOOKAHEAD 초 가면 SAFE_DIST 보다 가까워지나 미리 봄 (배 3 + 플레이어 = 몇 쌍뿐이라 가벼움)
	//  가까워지면 → 자리를 비켜 가는 쪽으로 밀어서 뱃머리를 돌려 피함 (옆으로 미끄러지지 않음)
	//            → 상대가 앞에 있으면 감속, 뒤 · 옆이면 BURST_TIME 동안 빠르게 지나감 (플레이어 W 처럼)
	const float SAFE_DIST = 50.0f;			//배끼리 이 거리 (중심 사이) 안으로 안 들어오게 (m). 배 길이 ≈ 40 m. 진형 간격 (≈ 50 m) 보다 작아야 평소엔 안 피함
	const float DANGER_SCALE = 0.6f;		//SAFE_DIST × 이 값 안으로 DANGER_TIME 초 안에 닥치면 감속 · 빠르게 지나가기까지 (그 전엔 돌기만)
	const float DANGER_TIME = 3.0f;
	const float LOOKAHEAD = 6.0f;			//몇 초 앞까지 미리 보나 (초). 회전이 느리니 길게
	const float AVOID_PUSH = 60.0f;			//비켜 가는 쪽으로 자리를 미는 거리 (m) : 클수록 크게 돌아 피함
	const float BURST_SPEED = 5.0f;			//빠르게 지나갈 때 더하는 속도 (m/초)
	const float BURST_TIME = 2.0f;			//(초)
	const float FLEE_DIST = 35.0f;			//플레이어가 이 거리 안으로 오면 도망 (m)
	const float FLEE_TIME = 6.0f;			//도망 시간 (초)
	const float FLEE_EXTRA = 40.0f;			//도망 = 지금 거리 + 이만큼 먼 곳으로 (m)
	//맞아서 도망 : 짧은 시간에 여러 발 맞으면 (발 수 · 시간 = EnemyShip.cpp SCARE_HITS · SCARE_WINDOW) 그 배만 플레이어 반대쪽으로 빠르게
	const float SCARE_SPEED = 12.0f;		//플레이어보다 이만큼까지 빠르게 (m/초)
	const float SCARE_TIME = 5.0f;			//(초)
	const float SCARE_TURN_MUL = 1.5f;		//도는 속도 배수 (빨리 등 돌리게)
	const float RETURN_SPEED = 6.0f;		//도망 끝나고 자리로 돌아올 때 플레이어보다 이만큼까지 빠르게 (m/초). 자리 ARRIVE_DIST 안에 오면 평소대로
	const float FLEE_GRACE = 8.0f;			//등장 끝나고 이 시간 동안은 안 도망 (자리 잡으며 플레이어 곁을 지나갈 수 있어서) (초)

	//등장
	const float FAST_ACCEL = 10.0f;			//등장 · 충돌 피할 때 가속 · 감속 (m/초²) : 빠르게 와서 자리 앞에서 멈추려면 커야 함
	const float LEADER_SPEED_MAX = 40.0f;	//플레이어 속도 추정 최대 (순간이동 때 튀는 값 막기)
	const float ENTRY_DIST = 240.0f;		//등장 시작 = 자리에서 자기 각도 방향 (플레이어 → 자리 쪽) 으로 이만큼 바깥 (m). 배마다 방사형으로 들어와서 서로 안 엇갈림 // 데이터읽어오도록 변경 예정 //@TODO
	const float ENTRY_CENTER_SHIFT = 25.0f;	//가운데 배는 옆으로 이만큼 비껴 들어옴 (도착 뒤 그쪽으로 돌게) (m)

	float RandRange(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
	float WrapDeg(float d) { return fmodf(fmodf(d + 180.0f, 360.0f) + 360.0f, 360.0f) - 180.0f; }	//-180 ~ 180
	float HeadingOf(const FPVector3& V) { return atan2f(V.x, V.z) * 180.0f / PI; }
	//앞 = (sin, cos) 이므로 배 기준 +x → (cos, -sin), +z → (sin, cos)
	FPVector3 TurnByYaw(const FPVector3& V, float YawDeg)
	{
		float r = YawDeg * PI / 180.0f, c = cosf(r), s = sinf(r);
		return { V.x * c + V.z * s, V.y, -V.x * s + V.z * c };
	}
	//Cur 를 Want 쪽으로 Delay 초 늦게, 최대 Rate 도/초
	float TurnToward(float Cur, float Want, float dt, float Delay, float Rate)
	{
		float Step = WrapDeg(Want - Cur) * (1.0f - expf(-dt / Delay));
		float Max = Rate * dt;
		return WrapDeg(Cur + (std::max)(-Max, (std::min)(Step, Max)));
	}
}

//궤도대 = 레벨 자리 (플레이어 배 기준) 의 각도 · 반지름
void EnemySteerMove::InitOrbit(EnemyShip& Ship)
{
	FPVector3 Rel = Ship.GetSlot(); Rel.y = 0;
	BaseRadius = (std::max)(Rel.Length(), RADIUS_MIN);
	BaseAngle = HeadingOf(Rel);
}

void EnemySteerMove::RollVariation(EnemyShip& Ship)
{
	FPActor* Leader = Ship.GetLeader();
	float PlayerTurn = (Leader != nullptr) ? static_cast<::Ship*>(Leader)->ShipTurnSpeed : 15.0f;
	TurnRate = (std::max)(1.0f, PlayerTurn + RandRange(-TURN_SPEED_VAR, TURN_SPEED_VAR));
	SideW = 2.0f * PI / RandRange(SWING_PERIOD_MIN, SWING_PERIOD_MAX);
	RadiusW = 2.0f * PI / RandRange(SWING_PERIOD_MIN, SWING_PERIOD_MAX);
	SidePhase = RandRange(0.0f, 2.0f * PI);
	RadiusPhase = RandRange(0.0f, 2.0f * PI);
	SwingTime = 0;
	FleeTimer = ScareTimer = 0;
	bScareReturn = false;
}

void EnemySteerMove::ResetToSlot(EnemyShip& Ship)
{
	Yaw = FrameYaw = Ship.LeaderYaw();
	Speed = 0;
	FleeTimer = 0;
	if (Ship.GetLeader() != nullptr) PrevLeaderPos = Ship.GetLeader()->GetActorLocation();
	Ship.SetSailingLocation(Spot(Ship));
	FPVector3 R = Ship.GetActorRotation();
	Ship.SetActorRotation({ R.x, Yaw, R.z });
}

void EnemySteerMove::Start(EnemyShip& Ship, bool bSnap)
{
	InitOrbit(Ship);
	RollVariation(Ship);
	EntryBoost = 0;
	EntryTime = EntryDuration = 0;
	if (bSnap) { ResetToSlot(Ship); return; }

	//지금 위치 · 방향에서 이어서 (보이는 중 방식 교체)
	FrameYaw = Ship.LeaderYaw();
	Yaw = Ship.GetActorRotation().y;
	Speed = 0;
	UTurnSide = 0;
	if (Ship.GetLeader() != nullptr) PrevLeaderPos = Ship.GetLeader()->GetActorLocation();
}

void EnemySteerMove::Tick(EnemyShip& Ship, float dt)
{
	if (dt <= 0.0f || Ship.GetLeader() == nullptr) return;
	if (Ship.IsShown()) Steer(Ship, dt);
	else PrevLeaderPos = Ship.GetLeader()->GetActorLocation();	//안 보일 땐 안 움직임
}

FPVector3 EnemySteerMove::Velocity() const
{
	float r = Yaw * PI / 180.0f;
	return { sinf(r) * Speed, 0.0f, cosf(r) * Speed };
}

//자리(타겟) 쪽으로 뱃머리를 돌리며 뱃머리 방향으로만 이동 → 옆으로 미끄러지지 않음
void EnemySteerMove::Steer(EnemyShip& Ship, float dt)
{
	//플레이어 속도 : 지난 프레임과 위치 차이로
	FPActor* Leader = Ship.GetLeader();
	FPVector3 LP = Leader->GetActorLocation();
	FPVector3 LV = (LP - PrevLeaderPos) * (1.0f / dt); LV.y = 0;
	float LeaderSpeed = LV.Length();
	if (LeaderSpeed > LEADER_SPEED_MAX) { LV = LV * (LEADER_SPEED_MAX / LeaderSpeed); LeaderSpeed = LEADER_SPEED_MAX; }
	PrevLeaderPos = LP;

	SwingTime += dt;
	FrameYaw = TurnToward(FrameYaw, Ship.LeaderYaw(), dt, FRAME_DELAY, TurnRate);	//궤도는 플레이어 방향을 늦게

	FPVector3 Me = Ship.GetActorLocation(); Me.y = 0;
	FPVector3 FromPlayer = Me - FPVector3(LP.x, 0, LP.z);
	float PlayerDist = FromPlayer.Length();

	//도망 : 플레이어가 가까이 오면 (등장 중 제외) 잠깐 멀리
	if (EntryBoost <= 0 && EntryTime > EntryDuration + FLEE_GRACE && PlayerDist < FLEE_DIST && FleeTimer <= 0)
	{
		FleeTimer = FLEE_TIME;
		FleeAway = (PlayerDist > 0.01f) ? FromPlayer * (1.0f / PlayerDist) : TurnByYaw({ 0, 0, 1 }, Yaw);
	}
	if (FleeTimer > 0) FleeTimer -= dt;
	if (ScareTimer > 0) ScareTimer -= dt;

	FPVector3 Target = (FleeTimer > 0) ? FPVector3(LP.x, 0, LP.z) + FleeAway * (PlayerDist + FLEE_EXTRA) : Spot(Ship);
	Target.y = 0;

	//충돌 피하기 : 상대마다 가장 가까워지는 때 · 거리를 미리 계산 (등속 가정)
	float r0 = Yaw * PI / 180.0f;
	FPVector3 MyVel(sinf(r0) * Speed, 0.0f, cosf(r0) * Speed);
	auto Avoid = [&](const FPVector3& OtherPos, const FPVector3& OtherVel)
	{
		FPVector3 D = Me - OtherPos; D.y = 0;			//상대 → 나
		FPVector3 V = MyVel - OtherVel; V.y = 0;
		float vv = V.x * V.x + V.z * V.z;
		float t = (vv > 0.0001f) ? (std::max)(0.0f, (std::min)(-(D.x * V.x + D.z * V.z) / vv, LOOKAHEAD)) : 0.0f;
		FPVector3 C = D + V * t;						//그때 상대 → 나
		float cd = C.Length();
		if (cd >= SAFE_DIST) return;
		if (cd < 0.01f) C = FPVector3(cosf(r0), 0.0f, -sinf(r0)), cd = 1.0f;	//정면충돌이면 오른쪽으로
		float w = (SAFE_DIST - cd) / SAFE_DIST * (1.0f - 0.5f * t / LOOKAHEAD);	//가깝고 빨리 닥칠수록 세게
		Target = Target + C * (AVOID_PUSH * w / cd);
		//정말 가까우면 : 상대가 내 앞쪽이면 감속, 아니면 빠르게 지나감
		if (cd > SAFE_DIST * DANGER_SCALE || t > DANGER_TIME) return;
		bool bAhead = (-D.x * sinf(r0) - D.z * cosf(r0)) > 0.0f;
		if (bAhead) bAvoidBrake = true;
		else if (BurstTimer <= 0) BurstTimer = BURST_TIME;
	};
	bAvoidBrake = false;
	for (EnemyShip* o : Ship.GetOthers())
	{
		if (o == nullptr || !o->IsShown()) continue;
		Avoid(o->GetActorLocation(), o->GetMove().Velocity());
	}
	Avoid(FPVector3(LP.x, 0, LP.z), LV);
	if (BurstTimer > 0) BurstTimer -= dt;

	FPVector3 To = Target - Me;
	float Dist = To.Length();

	//방향 : 멀면 자리 쪽, 가까울수록 진형 방향 (= 플레이어와 나란히)
	float Want = FrameYaw;
	if (Dist > 0.01f && FleeTimer <= 0)
	{
		float w = (std::min)(Dist / ARRIVE_DIST, 1.0f);
		Want = FrameYaw + w * WrapDeg(HeadingOf(To) - FrameYaw);
	}
	else if (Dist > 0.01f) Want = HeadingOf(To);
	//거의 뒤로 돌아야 하면 (등장 뒤 U턴 등) 플레이어 반대쪽으로 돎 → 플레이어 곁을 스치지 않음
	//  도는 방향은 U턴 시작할 때 한 번만 정함 (플레이어가 거의 바로 뒤면 좌우 판정이 매 프레임 뒤집혀 제자리에서 떨기만 함)
	if (fabsf(WrapDeg(Want - Yaw)) > 150.0f)
	{
		if (UTurnSide == 0)
		{
			float yr = Yaw * PI / 180.0f;
			float PlayerOnRight = -FromPlayer.x * cosf(yr) + FromPlayer.z * sinf(yr);	//(플레이어 − 나) · 오른쪽(cos, −sin)
			UTurnSide = (PlayerOnRight > 0) ? -1.0f : 1.0f;	//요 + = 오른쪽으로 돎
		}
		Want = Yaw + UTurnSide * 179.0f;
	}
	else if (fabsf(WrapDeg(Want - Yaw)) < 90.0f) UTurnSide = 0;	//거의 다 돌았으면 풀기
	Yaw = TurnToward(Yaw, Want, dt, 1.0f, ScareTimer > 0 ? TurnRate * SCARE_TURN_MUL : TurnRate);

	//속도 : 플레이어 속도 + 자리 쪽으로 당김 → 뱃머리 방향 성분만. 플레이어 속도 ± SPEED_VAR (도망 땐 + FLEE_SPEED) 안
	float r = Yaw * PI / 180.0f;
	FPVector3 Forward(sinf(r), 0.0f, cosf(r));
	bool bFast = EntryBoost > 0 || Speed > LeaderSpeed + CATCHUP_SPEED + 1.0f || BurstTimer > 0 || bAvoidBrake || ScareTimer > 0;	//등장 · 등장 속도가 남았을 때 · 피하기 = 세게 가감속 (안 그러면 자리를 지나침)
	float Accel = bFast ? FAST_ACCEL : ACCEL;
	if (bScareReturn && FleeTimer <= 0 && Dist < ARRIVE_DIST) bScareReturn = false;	//자리에 다 돌아옴
	float Up = (EntryBoost > 0) ? EntryBoost : (FleeTimer > 0 ? (ScareTimer > 0 ? SCARE_SPEED : FLEE_SPEED) : (bScareReturn ? RETURN_SPEED : (Dist > CATCHUP_DIST ? CATCHUP_SPEED : SPEED_VAR)));
	if (FleeTimer <= 0) Up = (std::min)(Up, sqrtf(1.6f * Accel * Dist));	//남은 거리 안에 멈출 수 있는 속도까지만 (v² = 2·a·d, 여유 0.8)
	float PullLen = (FleeTimer > 0) ? Up : (std::min)(Dist * SPEED_GAIN, Up);
	FPVector3 Pull = (Dist > 0.01f) ? To * (PullLen / Dist) : FPVector3(0, 0, 0);
	FPVector3 WantVel = LV + Pull;
	float WantSpeed = WantVel.x * Forward.x + WantVel.z * Forward.z;
	float Low = (EntryBoost > 0) ? MIN_SPEED : (std::max)(MIN_SPEED, LeaderSpeed - SPEED_VAR);
	WantSpeed = (std::max)(WantSpeed, Low);
	if (EntryBoost <= 0) WantSpeed = (std::min)(WantSpeed, LeaderSpeed + Up);
	if (EntryBoost <= 0 && BurstTimer > 0 && !bAvoidBrake) WantSpeed = (std::max)(WantSpeed, LeaderSpeed + BURST_SPEED);	//빠르게 지나감
	if (EntryBoost <= 0 && bAvoidBrake) WantSpeed = Low;	//앞에 있으면 최저 속도로
	float dv = Accel * dt;
	Speed += (std::max)(-dv, (std::min)(WantSpeed - Speed, dv));

	Ship.SetSailingLocation(Ship.GetActorLocation() + Forward * (Speed * dt));
	FPVector3 Rot = Ship.GetActorRotation();
	Ship.SetActorRotation({ Rot.x, Yaw, Rot.z });

	EntryTime += dt;
	if (EntryBoost > 0 && EntryTime >= EntryDuration) EntryBoost = 0;	//등장 시간 끝 = 평소 속도로
}

void EnemySteerMove::Scare(EnemyShip& Ship)
{
	if (Ship.GetLeader() == nullptr || EntryBoost > 0) return;	//등장 중엔 무시
	FPVector3 Away = Ship.GetActorLocation() - Ship.GetLeader()->GetActorLocation(); Away.y = 0;
	float L = Away.Length();
	FleeAway = (L > 0.01f) ? Away * (1.0f / L) : TurnByYaw({ 0, 0, 1 }, Yaw);
	FleeTimer = ScareTimer = SCARE_TIME;
	bScareReturn = true;	//기존 도망 길을 그대로 쓰고 속도 · 회전만 더 빠르게
	UTurnSide = 0;
}

void EnemySteerMove::BeginEntry(EnemyShip& Ship, float Duration)
{
	Start(Ship, true);	//전투마다 새로 뽑고 자리에
	//자기 각도 방향으로 멀리 (가운데 배는 옆 배들이 덜 있는 쪽으로 조금 비껴서 → 도착 뒤 그쪽 바깥으로 돎)
	FPVector3 Local = TurnByYaw({ 0, 0, ENTRY_DIST }, BaseAngle);
	if (fabsf(BaseAngle) < 5.0f)
	{
		float Sum = 0;
		for (EnemyShip* o : Ship.GetOthers()) if (o != nullptr) Sum += HeadingOf(o->GetSlot());
		Local.x += (Sum > 0 ? -1.0f : 1.0f) * ENTRY_CENTER_SHIFT;
	}
	Ship.SetSailingLocation(Spot(Ship) + TurnByYaw(Local, FrameYaw));
	FPVector3 To = Spot(Ship) - Ship.GetActorLocation();
	Yaw = HeadingOf(To);		//자리 쪽을 보고 시작
	FPVector3 R = Ship.GetActorRotation();
	Ship.SetActorRotation({ R.x, Yaw, R.z });
	EntryTime = 0;
	EntryDuration = Duration;
	EntryBoost = (Duration > 0) ? ENTRY_DIST / Duration : 0;	//시간 안에 오도록 빠르게 (시간 끝나면 덜 와도 전투 시작)
	Speed = EntryBoost;
}

void EnemySteerMove::EndEntry(EnemyShip& Ship, bool bSnap)
{
	EntryBoost = 0;
	if (bSnap) ResetToSlot(Ship);	//안 보일 때만 바로 자리로. 보이는 중엔 조향으로 계속 따라감
}

//궤도 위 한 점 = 플레이어 위치 + 진형 방향으로 돌린 (각도 · 반지름). 각도 · 반지름이 사인으로 천천히 오감
//  오가는 속도 = 폭 · W 이므로, 주기가 길수록 플레이어 속도 ± SPEED_VAR 로 따라갈 수 있음
FPVector3 EnemySteerMove::Spot(EnemyShip& Ship) const
{
	float R = (std::max)(RADIUS_MIN, BaseRadius + RADIUS_SWING * sinf(RadiusW * SwingTime + RadiusPhase));
	float A = BaseAngle + (SIDE_SWING / R) * (180.0f / PI) * sinf(SideW * SwingTime + SidePhase);
	FPVector3 Local = TurnByYaw({ 0, 0, R }, A);
	FPActor* Leader = Ship.GetLeader();
	return (Leader != nullptr) ? Leader->GetActorLocation() + TurnByYaw(Local, FrameYaw) : Local;
}

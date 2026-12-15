#include "ShipRock.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FTransform.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
	//보면서 조절할 값
	const float ROCK_DEG = 6.0f;		//흔들림 처음 세기 (도) : 선체 바로 옆에 떨어졌을 때
	const float ROCK_HIT_DEG = 6.0f;	//직접 맞았을 때 세기 (도) : 롤은 맞은 반대쪽으로 밀림
	const float SPLASH_RANGE = 10.0f;	//선체 겉면에서 이 거리 (m) 안에 떨어지면 흔들림. 멀수록 약해짐
	const float ROCK_PUSH_TIME = 0.4f;	//파도에 밀려 끝까지 기우는 시간 (초) : 빠르게
	const float ROCK_RETURN_TIME = 5.0f;	//끝까지 기운 뒤 원래 각도로 돌아오는 시간 (초) : 클수록 천천히
	const float ROCK_ROLL_MIN = 0.8f;	//롤 최소 비율 : 앞뒤에 떨어져도 세기의 이만큼은 좌우로 흔들림 (0 = 옆에 떨어질 때만)
	const float ROCK_PITCH_SCALE = 0.2f;	//피치 (뱃머리 위아래) 비율 : 롤 세기의 이만큼 (0 = 피치 없음, 1 = 롤과 같게)

	//흔들림 비율 (0 ~ 1) : 시작 뒤 t 초
	//  0 ~ ROCK_PUSH_TIME = 빠르게 끝까지 기움 → ROCK_RETURN_TIME 동안 처음 · 끝을 부드럽게 원래 각도로 → 0
	float RockWeight(float t)
	{
		const float PI = 3.14159265f;
		if (t < 0.0f) return 0.0f;
		if (t < ROCK_PUSH_TIME) return sinf(t / ROCK_PUSH_TIME * PI * 0.5f);
		float r = (t - ROCK_PUSH_TIME) / ROCK_RETURN_TIME;
		return r < 1.0f ? 0.5f * (1.0f + cosf(r * PI)) : 0.0f;
	}
}

void ShipRock::OnSplash(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now)
{
	//선체 겉면까지 수평 거리 (모델 기준 상자) : 멀수록 약하게
	const FPVector3& C = HitBox.Origin;
	const FPVector3& E = HitBox.BoxExtent;
	float dx = (std::max)(fabsf(Local.x - C.x) - E.x, 0.0f);
	float dz = (std::max)(fabsf(Local.z - C.z) - E.z, 0.0f);
	float d = sqrtf(dx * dx + dz * dz);
	if (d >= SPLASH_RANGE) return;
	Start(Local, HitBox, Now, ROCK_DEG * (1.0f - d / SPLASH_RANGE), 1.0f);	//롤 = 떨어진 쪽으로
}

void ShipRock::OnHit(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now)
{
	Start(Local, HitBox, Now, ROCK_HIT_DEG, -1.0f);	//롤 = 맞은 반대쪽으로 밀림
}

//Local 쪽으로 기울기 시작 : 옆이면 롤, 앞뒤면 피치. RollSign = 1 → 롤도 Local 쪽으로, -1 → 롤만 반대쪽으로
//  롤 + = 모델 +x 쪽이 올라감 (-x 쪽으로 기움), 피치 + = 뱃머리(+z)가 내려감
void ShipRock::Start(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now, float Strength, float RollSign)
{
	//흔들리는 중 (기울고 다 돌아올 때까지) 이면 새로 안 흔듦 : 부력은 그대로 적용됨
	if (Now - HitTime < ROCK_PUSH_TIME + ROCK_RETURN_TIME) return;

	//배 가운데 → 떨어진(맞은) 자리 방향
	float px = Local.x - HitBox.Origin.x, pz = Local.z - HitBox.Origin.z;
	float len = sqrtf(px * px + pz * pz);
	if (len < 0.0001f) return;

	//롤 : 앞뒤여도 최소 ROCK_ROLL_MIN 만큼은 좌우로 (그쪽 좌우로. 정가운데면 아무 쪽이나)
	float Side = px > 0.0f ? 1.0f : px < 0.0f ? -1.0f : (rand() % 2 ? 1.0f : -1.0f);
	HitRoll = -Side * RollSign * (std::max)(fabsf(px) / len, ROCK_ROLL_MIN) * Strength;	//+x 쪽이면 +x 쪽이 내려가게 (-)
	HitPitch = pz / len * Strength * ROCK_PITCH_SCALE;	//앞이면 뱃머리가 내려가게 (+). 앞뒤는 배가 길어서 덜 흔들림
	HitTime = Now;
}

//부력이 매 프레임 회전을 새로 넣으므로 여기서 곱한 흔들림은 쌓이지 않음
void ShipRock::Apply(FPSceneComponent* Root, const FPVector3& BaseRotation, float Now)
{
	float w = RockWeight(Now - HitTime);
	if (w <= 0.0f || Root == nullptr) return;

	//붙은 기준 회전(BaseRotation) 위에서 롤 · 피치만 더한 회전을 지금 회전 뒤에 곱함 (ApplyBuoyancyTilt 의 조종 기울기와 같은 틀)
	FPQuaternion Base = FromEuler(BaseRotation);
	FPQuaternion Rock = FromEuler({ BaseRotation.x + HitPitch * w, BaseRotation.y, BaseRotation.z + HitRoll * w });
	FPQuaternion Cur = Root->GetRelativeTransform().QuaternionRotation;
	Root->SetRelativeRotation((Cur * Conjugate(Base) * Rock).ToEuler());
}
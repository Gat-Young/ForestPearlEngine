#pragma once
#include "ForestPearlEngine/FPEffectSystem.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class FPMaterialInterface;

//적 포탄 착탄 예고 : 적이 쏜 순간, 그 포탄이 수면에 떨어질 자리에 빨간 원을 눕혀 그리고 포탄이 도착하면 사라짐
//  착탄 자리 = CannonBall 과 같은 속도 · 중력 · 물 높이로 미리 계산 (바람 · 공기 저항 없음 → 실제와 같음)
//  포탄이 배에 먼저 맞아도 원은 예정 시간까지 남음
//  판 = ShipWakeVertexShader (수면에 눕힌 판) + HitMarkPixelShader (텍스처 없는 둥근 원, 배에 가려짐), 알파 블렌드 (HitMark_Material)
class HitIndicator : public FPEffectSystem
{
public:
	virtual void Initialize() override;
	virtual void Update(float DeltaTime) override;
	virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
	virtual void Reset() override;

	void AddShot(const FPVector3& Pos, const FPVector3& Vel);	//적이 쏜 순간 (ShipModel::Shoot) : 포구 위치 · 처음 속도 (월드)
	void Preview(const FPVector3& Pos, const FPVector3& Vel, float k);	//발포 예고 중 매 프레임 (ShipModel::ChargeAt) : 같은 자리에 원이 k (0 → 1) 만큼 커짐. 안 부르면 사라짐

private:
	static bool Landing(const FPVector3& Pos, const FPVector3& Vel, FPVector3& OutPos, float& OutTime);	//수면에 닿는 자리 · 시간
	void Submit(FPEffectRenderList& RenderList, const FPVector3& Pos, float Size, float Alpha);

	struct PreviewMark { FPVector3 Pos; float k; };
	std::vector<PreviewMark> Previews;	//이번 프레임 예고 원 (그린 뒤 비움)
	struct Mark
	{
		FPVector3 Pos;				//착탄 자리 (수면)
		float Time = 0, Life = 0;	//지난 시간 · 비행 시간 (Life = 0 → 빈 칸)
	};
	static const int MARK_MAX = 64;	//적 일제 사격 여러 번 겹쳐도 여유. 넘치면 가장 오래된 것부터 뺏음
	Mark Marks[MARK_MAX];
	int Next = 0;
	FPMaterialInterface* Material = nullptr;
};

#pragma once
#include "ForestPearlEngine/FPGizmoComponent.h"

struct FPVector3;

// Decal의 투영 Box(Local X=Width, Y=Height, Z=Depth) 범위를 와이어프레임 라인으로 그려주는 임시 디버그용 Gizmo Component
// DecalComponent에 Attach해서 사용하면 DecalComponent와 동일한 Location/Rotation을 따라가며,
// BoxSize(=DecalSize)를 절반으로 나눠 Local Space 정점에 직접 반영하므로 실제 Decal 투영 범위와 정확히 일치함
class DecalBoxGizmoComponent : public FPGizmoComponent
{
	public:
		DecalBoxGizmoComponent(FPActor* Owner, const std::string& GizmoMeshPath, const FPVector3& BoxSize);
		~DecalBoxGizmoComponent();

	private:
		// BoxSize 크기의 직육면체 와이어프레임(모서리 12개, 정점 24개)을 Local Space 기준으로 생성
		void MakeBox(const FPVector3& BoxSize);
};

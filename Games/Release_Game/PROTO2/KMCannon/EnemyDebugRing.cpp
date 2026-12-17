#include "EnemyDebugRing.h"
#include <cmath>
#include <vector>

namespace
{
	const int RING_SEGMENTS = 64;
}

EnemyDebugRing::EnemyDebugRing(FPActor* Owner, const std::string& MeshPath, float R, float G, float B)
	: FPGizmoComponent(Owner, MeshPath)
{
	//단위 반지름 선 원 (LINELIST : 정점 두 개가 선분 하나). 같은 MeshPath 는 FPAssetManager 가 처음 한 번만 만들고 이후엔 재사용
	std::vector<FPGIZMO_VERTEX> Vertices;
	Vertices.reserve(RING_SEGMENTS * 2);
	for (int i = 0; i < RING_SEGMENTS; ++i)
	{
		const float A0 = 2.0f * PI * i / RING_SEGMENTS;
		const float A1 = 2.0f * PI * (i + 1) / RING_SEGMENTS;
		Vertices.push_back({ std::cos(A0), 0.0f, std::sin(A0), R, G, B, 1.0f });
		Vertices.push_back({ std::cos(A1), 0.0f, std::sin(A1), R, G, B, 1.0f });
	}
	MakeVertexBuffer(Vertices, GizmoMeshPath);
	RegistGizmoRenderList();

	isActive = false;	//켜기 전까지 안 그림
}

void EnemyDebugRing::Place(const FPVector3& Center, float Radius)
{
	SetWorldLocation(Center);
	SetRelativeScale3D(FPVector3(Radius, 1.0f, Radius));
}

#include "DecalBoxGizmoComponent.h"
#include "ForestPearlEngine/Define/FPMath.h"

DecalBoxGizmoComponent::DecalBoxGizmoComponent(FPActor* Owner, const std::string& GizmoMeshPath, const FPVector3& BoxSize) : FPGizmoComponent(Owner, GizmoMeshPath)
{
	MakeBox(BoxSize);
	RegistGizmoRenderList();
}

DecalBoxGizmoComponent::~DecalBoxGizmoComponent()
{
}

void DecalBoxGizmoComponent::MakeBox(const FPVector3& BoxSize)
{
	std::vector<FPGIZMO_VERTEX> GizmoDatas;

	float hx = BoxSize.x * 0.5f;
	float hy = BoxSize.y * 0.5f;
	float hz = BoxSize.z * 0.5f;

	// 직육면체의 8개 꼭짓점 (Local Space, Decal의 Unit Cube -0.5~0.5와 동일한 배치)
	FPVector3 Corner[8] = {
		{ -hx, -hy, -hz }, { hx, -hy, -hz }, { hx, hy, -hz }, { -hx, hy, -hz },
		{ -hx, -hy,  hz }, { hx, -hy,  hz }, { hx, hy,  hz }, { -hx, hy,  hz }
	};

	// 12개의 모서리를 이루는 꼭짓점 Index 쌍 (아래 면 4개, 윗 면 4개, 수직 모서리 4개)
	int Edges[12][2] = {
		{0,1}, {1,2}, {2,3}, {3,0},
		{4,5}, {5,6}, {6,7}, {7,4},
		{0,4}, {1,5}, {2,6}, {3,7}
	};

	for (int i = 0; i < 12; ++i)
	{
		for (int j = 0; j < 2; ++j)
		{
			FPGIZMO_VERTEX Vertex;
			Vertex.x = Corner[Edges[i][j]].x;
			Vertex.y = Corner[Edges[i][j]].y;
			Vertex.z = Corner[Edges[i][j]].z;

			// 노란색 라인으로 Decal Box 범위를 표시 (임시 디버그용)
			Vertex.r = 1.0f;
			Vertex.g = 1.0f;
			Vertex.b = 0.0f;
			Vertex.a = 1.0f;

			GizmoDatas.push_back(Vertex);
		}
	}

	MakeVertexBuffer(GizmoDatas, GizmoMeshPath);
	isActive = true;
}

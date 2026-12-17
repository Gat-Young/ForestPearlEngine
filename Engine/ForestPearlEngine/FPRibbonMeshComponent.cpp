#include "FPRibbonMeshComponent.h"
#include "FPAssetManager.h"
#include "FPGameInstance.h"
#include "FPMaterialInterface.h"
#include "Renderers/FPRenderingCommon.h"

FPRibbonMeshComponent::FPRibbonMeshComponent(FPActor* Owner, const std::string& MaterialName)
	: FPMeshComponent(Owner, "FP_Ribbon8x32")
{
	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	if (!Assets->HasMeshData(MeshName))
	{
		FPMeshData Mesh;
		Mesh.Name = Mesh.NodeName = MeshName;
		constexpr unsigned long UCount = 8, VCount = 32;
		for (unsigned long i = 0; i <= VCount; ++i)
		{
			for (unsigned long j = 0; j <= UCount; ++j)
			{
				float U = float(j) / UCount, V = float(i) / VCount;
				Mesh.Position_Vertices.push_back({ U - 0.5f, 0, V });
				Mesh.UV_Vertices.push_back({ U, V });
				Mesh.Normal_Vertices.push_back({ 0, 1, 0 });
				Mesh.Color_Vertices.push_back({ 1, 1, 1, 1 });
				Mesh.Tangent_Vertices.push_back({ 1, 0, 0, 1 });
				if (!i || !j) continue;
				unsigned long N = i * (UCount + 1) + j;
				unsigned long P = N - (UCount + 1);
				Mesh.Index.push_back({ P - 1, N - 1, P });
				Mesh.Index.push_back({ P, N - 1, N });
			}
		}
		Assets->MakeMeshBuffer(Mesh);
		Assets->AddMeshData(MeshName, Mesh);
	}
	Material = OwnedMaterial = Assets->MakeMaterial(MaterialName);
	SetCastShadow(false);
	SetFrustumCulling(false);
	SetActive(false);
	RegistMeshRenderList();
}

void FPRibbonMeshComponent::SetRenderItemData()
{
	if (!Material) return;
	RenderItem->bVisibleInCaptures = false;
	RenderItem->Active = &(this->isActive);

	RenderItem->OwnActor = (this->Owner);
	RenderItem->MeshPath = &MeshName;
	RenderItem->NodeName = &MeshName;

	RenderItem->Location = &(this->WorldTransform.LocationMatrix);
	RenderItem->Rotation = &(this->WorldTransform.RotationMatrix);
	RenderItem->Scale = &(this->WorldTransform.ScaleMatrix);


	RenderItem->VertexShaderPath = Material->GetVertexShader();
	RenderItem->PixelShaderPath = Material->GetPixelShader();


	RenderItem->TwoSided = Material->GetTwoSided();

	RenderItem->BlendState = Material->GetBlendState();
	RenderItem->Detail = Material->GetDetail();
	RenderItem->bIsSky = Material->GetIsSky();
	RenderItem->bUsePlanarForwardReflections = Material->GetUsePlanarForwardReflections();
	RenderItem->StencilRefValue = &(this->StencilRefValue);
	RenderItem->bCustomDepthStencil = &(this->bCustomDepthStencil);
	RenderItem->bCastShadow = &(this->bCastShadow);

	RenderItem->VertexConstBuffer = Material->GetVertexConstantBufferRenderData();
	RenderItem->PixelConstBuffer = Material->GetPixelConstantBufferRenderData();
	RenderItem->InstanceBuffers = Material->GetInstanceBuffers();

	RenderItem->Resources = &(Material->GetReflectionData()->Resources);
	RenderItem->Samplers = &(Material->GetReflectionData()->Samplers);
}

FPRibbonMeshComponent::~FPRibbonMeshComponent()
{
	delete OwnedMaterial;
}

void FPRibbonMeshComponent::SetEdges(const Edge& Left, const Edge& Right)
{
	if (!Material) return;
	Material->SetParameter(FPShaderType::VS, "RibbonData", "StartLeft", Left.Start);
	Material->SetParameter(FPShaderType::VS, "RibbonData", "LeftDuration", Left.Duration);
	Material->SetParameter(FPShaderType::VS, "RibbonData", "StartRight", Right.Start);
	Material->SetParameter(FPShaderType::VS, "RibbonData", "RightDuration", Right.Duration);
	Material->SetParameter(FPShaderType::VS, "RibbonData", "LeftInitialVelocity", Left.InitialVelocity);
	Material->SetParameter(FPShaderType::VS, "RibbonData", "RightInitialVelocity", Right.InitialVelocity);
}

void FPRibbonMeshComponent::SetGravity(const FPVector3& Value)
{
	if (Material) Material->SetParameter(FPShaderType::VS, "RibbonData", "Gravity", Value);
}

void FPRibbonMeshComponent::SetColor(const FPVector4& Value)
{
	if (Material) Material->SetParameter(FPShaderType::VS, "RibbonData", "Color", Value);
}

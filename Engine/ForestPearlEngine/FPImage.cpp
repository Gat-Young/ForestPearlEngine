#include "FPImage.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include "FPMaterialInterface.h"
#include <algorithm>

FPImage::FPImage()
{
}

FPImage::~FPImage()
{
	//사용자가 지정한 Material이 아니라 여기서 지연 생성한 Material일 때만 직접 해제
	if (bOwnsMaterial && Material != nullptr)
	{
		delete Material;
		Material = nullptr;
	}
}

void FPImage::SetCropRight(float InFraction)
{
	CropRight = std::clamp(InFraction, 0.0f, 1.0f);
}

void FPImage::CreateRenderData()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//사용자가 직접 Material을 지정하지 않았다면 DefaultUIImageMaterial을 지연 생성해 사용
	//bPostProcess=true로 호출하므로 VertexShader는 항상 DefaultQuad2DVertexShader로 고정된다
	if (Material == nullptr)
	{
		Material = AssetManager->MakeMaterial("DefaultUIImageMaterial", true);
		bOwnsMaterial = true;
	}

	if (Material == nullptr) return;

	Material->SetParameter(FPShaderType::PS, "UIConstantBuffer", "TintColor", TintColor);
	Material->SetParameter(FPShaderType::PS, "UIConstantBuffer", "Opacity", Opacity);
	if (bOwnsMaterial)
	{
		Material->SetParameter(FPShaderType::PS, "UIConstantBuffer", "CropRight", CropRight);
	}

	if (!TextureName.empty())
	{
		Material->SetNamedTexture(FPShaderType::PS, "TexDiff", TextureName, Texture2D, 0);
	}

	CachedWorldMatrix = GetLayoutTransformMatrix();
}

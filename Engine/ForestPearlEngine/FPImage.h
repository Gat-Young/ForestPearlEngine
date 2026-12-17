#pragma once
#include "FPWidget.h"
#include <string>

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//Texture 하나를 출력하는 가장 기본적인 UI Widget
//Material을 직접 지정하지 않으면 CreateRenderData에서 DefaultUIImageMaterial을 지연 생성해 사용한다
class FPImage : public FPWidget
{
	protected:
		std::string TextureName;
		FPVector4 TintColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		float Opacity = 1.0f;
		float CropRight = 0.0f;

		//Material을 사용자가 직접 지정하지 않아 CreateRenderData가 지연 생성한 경우에만 true, 소멸자에서 직접 해제할지 판단
		bool bOwnsMaterial = false;

		//Layout(Arrange) 결과 위에 RenderTransform을 적용한 최종 World Matrix, CreateRenderData에서 매 프레임 갱신
		FPMatrix CachedWorldMatrix;

	public:
		FPImage();
		virtual ~FPImage() override;

		void SetTextureName(const std::string& InTextureName) { TextureName = InTextureName; }
		const std::string& GetTextureName() const { return TextureName; }

		void SetTintColor(const FPVector4& InTintColor) { TintColor = InTintColor; }
		FPVector4 GetTintColor() const { return TintColor; }

		void SetOpacity(float InOpacity) { Opacity = InOpacity; }
		float GetOpacity() const { return Opacity; }

		//기본 이미지 머티리얼에서 오른쪽부터 가릴 비율 (0~1)
		void SetCropRight(float InFraction);

		const FPMatrix& GetCachedWorldMatrix() const { return CachedWorldMatrix; }

		//Material을 해석(사용자 지정 Material 우선, 없으면 DefaultUIImageMaterial을 지연 생성)하고
		//TintColor/Opacity/Texture를 Material Parameter로 반영한 뒤 CachedWorldMatrix를 갱신
		void CreateRenderData() override;
};

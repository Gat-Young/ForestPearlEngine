#pragma once
#include <string>
#include "FPMaterialInterface.h"
#include "FPTexture.h"
#include <unordered_map>

class FPMaterial : public FPMaterialInterface
{

	protected:
		std::string VertexShaderPath;
		std::string PixelShaderPath;

		//Two Side 여부 <Two Side 체크시 해당 메시는 Cull 하지 않으며 Back Normal을 사용> (기본값 : False)
		bool TwoSided = false;

		std::string BlendState = "BS_ADD";
		FPMaterialDetail Detail = FPMaterialDetail::Opaque;
		bool bIsSky = false;
		bool bUsePlanarForwardReflections = false;

		// 셰이더 분석 결과는 FPMaterial이 보관하며 GPU 작업은 하지 않음
		FPShaderReflectionData ReflectionData;

		//상수 버퍼 정보
		FPConstantBufferRenderData VertexConstantBuffer;
		FPConstantBufferRenderData PixelConstantBuffer;

		bool HasTexture(int Slot);

		//Mesh GPU Instancing : Instance 하나의 StructuredBuffer CPU 데이터 (Engine Material + 사용자 정의 Buffer). GPU Buffer 는 Renderer 가 Batch 단위로 만듦
		std::vector<FPInstanceBufferData> InstanceBuffers;

		//ConstantBuffer 이름(또는 별칭)으로 Instance Buffer 와 그 안의 Member 를 찾음. 없으면 nullptr
		FPInstanceBufferData* FindInstanceBuffer(FPShaderType Type, const std::string& BufferName);
		const FPInstanceBufferData* FindInstanceBuffer(FPShaderType Type, const std::string& BufferName) const;
		static const FPStructuredBufferMember* FindMember(const FPInstanceBufferData& Buffer, const std::string& ParameterName);

	public:
		FPMaterial();
		void SetVertexShader(std::string VertexShaderPath) override;
		void SetPixelShader(std::string PixelShaderPath) override;
		std::string* GetVertexShader() override;
		std::string* GetPixelShader() override;

		bool SetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, const std::vector<float>& Values) override;
		bool SetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, const FPVector4& Value) override;
		bool SetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, const FPVector3& Value) override;
		bool SetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, const FPVector2& Value) override;
		bool SetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, const float& Value) override;
		bool GetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, std::vector<float>& Out) const override;
		bool GetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, FPVector4& Out) const override;
		bool GetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, FPVector3& Out) const override;
		bool GetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, FPVector2& Out) const override;
		bool GetParameter(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, float& Out) const override;

		bool SetNamedTexture(FPShaderType ShaderType, const std::string& HLSLTexture, std::string AssetName, FPTextureType TextureType, unsigned int ArrayIndex) override;
		bool SetNamedSampler(FPShaderType ShaderType, const std::string& HLSLSampler, const std::string& SamplerType, unsigned int ArrayIndex) override;

		bool SetParameterElement(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, unsigned int ArrayIndex, const std::vector<float>& Values) override;
		bool GetParameterElement(FPShaderType Type, const std::string& ConstantBufferName, const std::string& ParameterName, unsigned int ArrayIndex, std::vector<float>& OutValues) const override;

		FPShaderReflectionData* GetReflectionData() override;

		std::vector<FPInstanceBufferData>* GetInstanceBuffers() override;

		//Instance Buffer 를 추가 (Layout 의 Stride 만큼 0 으로 초기화)
		void AddInstanceBuffer(const std::shared_ptr<const FPStructuredBufferLayout>& Layout);

		//Instance Buffer 한 Element 전체를 설정 (Size 는 Layout 의 StructureByteStride 와 같아야 함). Data 는 복사해서 보관
		bool SetStructuredBufferData(const std::string& BufferName, const void* Data, size_t Size);
		template<typename T> bool SetStructuredBufferData(const std::string& BufferName, const T& Value) { return SetStructuredBufferData(BufferName, &Value, sizeof(T)); }

		//등록된 Layout 의 Member 하나를 설정 (SetParameter 와 같은 동작이며 Instance Buffer 이름으로 부르는 별칭)
		bool SetStructuredBufferParameter(const std::string& BufferName, const std::string& MemberName, const std::vector<float>& Values) { return SetParameter(FPShaderType::PS, BufferName, MemberName, Values) || SetParameter(FPShaderType::VS, BufferName, MemberName, Values); }
		bool SetStructuredBufferParameter(const std::string& BufferName, const std::string& MemberName, float Value) { return SetStructuredBufferParameter(BufferName, MemberName, std::vector<float>{ Value }); }
		FPConstantBufferRenderData* GetVertexConstantBufferRenderData() override;
		FPConstantBufferRenderData* GetPixelConstantBufferRenderData() override;

		void SetTwoSided(bool isTwoSide) override;
		bool* GetTwoSided()override;

		void SetBlendState(std::string BlendState) override;
		void SetDetail(FPMaterialDetail Detail) override;
		std::string* GetBlendState() override;
		FPMaterialDetail* GetDetail() override;
		void SetIsSky(bool bIsSky) override;
		bool* GetIsSky() override;
		void SetUsePlanarForwardReflections(bool bUse) override;
		bool* GetUsePlanarForwardReflections() override;

		//상속 받은 구현체에서 반드시 Super를 호출 할 것
		virtual void UpdateMaterial(float DeltaTime) override;

};
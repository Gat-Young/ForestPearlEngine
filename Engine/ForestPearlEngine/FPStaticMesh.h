#pragma once
#include "FPStreamableRenderAssetr.h"
#include "Renderers/FPRenderingCommon.h"
#include "FTransform.h"
#include <unordered_map>
#include <vector>
#include <string>

class FPMaterialInterface;

class FPStaticMesh : public FPStreamableRenderAsset
{
	private:
		//Mesh Data 정보
		std::string MeshPath;
		std::string NodeName;

		//Mesh가 가지는 소켓 정보
		std::unordered_map<std::string, FTransform> Sockets;
	
		//StaticMesh가 기본적으로 가지는 Material 정보
		FPMaterialInterface* Material = nullptr;

		int StencilRefValue = 0;
		bool bCustomDepthStencil = false;

		//Mesh BoundingBox(AABB)
		FPAABB BoundingBox;

		//Mesh BoxSphereBounds (BoundingBox로부터 계산)
		FPBoxSphereBounds Bounds;

	public:
		FPStaticMesh(std::string StaticMeshPath, std::string NodeName);
		~FPStaticMesh();

		//Material 을 소유하므로 복사하지 않음 (복사하면 같은 Material 을 두 번 해제)
		FPStaticMesh(const FPStaticMesh&) = delete;
		FPStaticMesh& operator=(const FPStaticMesh&) = delete;

		void AddSocketData(const std::string& SocketName, FTransform SocketTransform);
		void SetMaterial(FPMaterialInterface* Material);	//넘겨받은 Material 은 이 객체가 소유. 비어 있을 때만 호출 (이전 것은 해제하지 않음)
		FPMaterialInterface** GetStaticMeshMaterial();

		void SetStencilRefValue(int StencilRefValue);
		int GetStencilRefValue();
		void SetCustomDepthStencil(bool bCustomDepthStencil);
		bool GetCustomDepthStencil();

		std::string* GetMeshPath();
		std::string* GetNodeName();
		bool GetSocketTransform(const std::string& SocketName, FTransform& OutSocketTransform);

		void SetBoundingBox(FPAABB BoundingBox);
		FPAABB GetBoundingBox();

		FPBoxSphereBounds GetBounds();
};
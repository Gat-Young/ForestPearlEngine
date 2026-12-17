#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <DirectXMath.h>
constexpr float PI = 3.14159265358979323846f;


//범용 수학 함수
float DegToRad(float degree);
float RadToDeg(float rad);

float Clamp(float value, float minValue, float maxValue);

struct FPVector2
{
	float x = 0;
	float y = 0;

	explicit operator float() const { return x; }
	explicit operator bool() const { return x != 0.f || y != 0.f; }
};

//Widget의 Layout 계산 결과(Anchor, Position, Size) 위에 적용되는 Render Transform
//Layout 계산 자체에는 영향을 주지 않으며, Angle은 공개 인터페이스상 Degree 단위이고 행렬 계산 시에만 Radian으로 변환
struct FPWidgetTransform
{
	FPVector2 Translation = { 0.0f, 0.0f };
	FPVector2 Scale = { 1.0f, 1.0f };
	float Angle = 0.0f;
	FPVector2 Pivot = { 0.5f, 0.5f };
};

//FPCanvasPanel 하위에 존재하는 Widget의 Layout 데이터
//AnchorMin/AnchorMax는 부모 Canvas 크기에 대한 0~1 범위의 상대 좌표
//AnchorMin == AnchorMax인 경우 고정 위치/크기 배치 (Position은 Anchor 기준 Offset, Size는 크기, Alignment는 정렬 기준점)
//AnchorMin != AnchorMax인 경우 Stretch 배치 (Position은 시작 Margin, Size는 종료 Margin으로 해석)
struct FPCanvasPanelSlot
{
	FPVector2 AnchorMin = { 0.0f, 0.0f };
	FPVector2 AnchorMax = { 0.0f, 0.0f };
	FPVector2 Position = { 0.0f, 0.0f };
	FPVector2 Size = { 0.0f, 0.0f };
	FPVector2 Alignment = { 0.0f, 0.0f };
	int ZOrder = 0;
};

struct FPVector3
{
	float x = 0;
	float y = 0;
	float z = 0;

	FPVector3() {}

	FPVector3(float x, float y, float z) : x(x), y(y), z(z) {}

	FPVector3(DirectX::XMVECTOR& XMVector)
	{
		x = DirectX::XMVectorGetX(XMVector);
		y = DirectX::XMVectorGetY(XMVector);
		z = DirectX::XMVectorGetZ(XMVector);
	}

	FPVector3 operator -() const
	{
		FPVector3 ret;
		ret.x = -x;
		ret.y = -y;
		ret.z = -z;
		return ret;
	}

	FPVector3 operator -(const FPVector3& rhs) const
	{
		FPVector3 ret;
		ret.x = x -rhs.x;
		ret.y = y -rhs.y;
		ret.z = z -rhs.z;
		return ret;
	}

	FPVector3 operator +(const FPVector3& rhs) const
	{
		FPVector3 ret;
		ret.x = x + rhs.x;
		ret.y = y + rhs.y;
		ret.z = z + rhs.z;
		return ret;
	}

	FPVector3 operator *(const float& rhs) const
	{
		FPVector3 ret;
		ret.x = x * rhs;
		ret.y = y * rhs;
		ret.z = z * rhs;
		return ret;
	}

	FPVector3 operator *(const FPVector3& rhs) const
	{
		FPVector3 ret;
		ret.x = x * rhs.x;
		ret.y = y * rhs.y;
		ret.z = z * rhs.z;
		return ret;
	}
	float LengthSq() const;

	float Length() const;

	FPVector3 Normalize() const;
};


//Box 구조체
struct FPAABB
{
	FPVector3 Min;
	FPVector3 Max;
};

struct FPBoxSphereBounds
{
	FPVector3 Origin;			//중심
	FPVector3 BoxExtent;		//각축 절반 길이
	float SphereRadius;			//Bounding Sphere의 반지름
};

struct FPVector4
{
	float x = 0;
	float y = 0;
	float z = 0;
	float w = 0;
	
	FPVector4() {}

	FPVector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
	FPVector4(DirectX::XMVECTOR Vector)  {
		x = DirectX::XMVectorGetX(Vector);
			y = DirectX::XMVectorGetY(Vector);
			z = DirectX::XMVectorGetZ(Vector);
			w = DirectX::XMVectorGetW(Vector);
	}

	FPVector4 operator -() const
	{
		FPVector4 ret;
		ret.x = -x;
		ret.y = -y;
		ret.z = -z;
		ret.w = -w;
		return ret;
	}


	FPVector4 operator *(const float& rhs) const
	{
		FPVector4 ret;
		ret.x = x * rhs;
		ret.y = y * rhs;
		ret.z = z * rhs;
		ret.w = w * rhs;
		return ret;
	}

	FPVector4 operator /(const float& rhs) const
	{
		FPVector4 ret;
		ret.x = x / rhs;
		ret.y = y / rhs;
		ret.z = z / rhs;
		ret.w = w / rhs;
		return ret;
	}

	FPVector4 operator +(const FPVector4& rhs) const
	{
		FPVector4 ret;
		ret.x = x + rhs.x;
		ret.y = y + rhs.y;
		ret.z = z + rhs.z;
		ret.w = w + rhs.w;
		return ret;
	}

	FPVector4 operator -(const FPVector4& rhs) const
	{
		FPVector4 ret;
		ret.x = x - rhs.x;
		ret.y = y - rhs.y;
		ret.z = z - rhs.z;
		ret.w = w - rhs.w;
		return ret;
	}

	FPVector4 operator*(const struct FPMatrix& rhs) const;

	float LengthSq() const;

	float Length() const;

	FPVector4 Normalize() const;

};

struct FPQuaternion
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;

	FPQuaternion operator *(const FPQuaternion& rhs) const
	{
		FPQuaternion ret;
		ret.x = w * rhs.x + x * rhs.w + y * rhs.z - z * rhs.y;
		ret.y = w * rhs.y - x * rhs.z + y * rhs.w + z * rhs.x;
		ret.z = w * rhs.z + x * rhs.y - y * rhs.x + z * rhs.w;
		ret.w = w * rhs.w - x * rhs.x - y * rhs.y - z * rhs.z;

		return ret;
	}

	operator FPVector4() const
	{
		FPVector4 out;
		out.x = x;
		out.y = y;
		out.z = z;
		out.w = w;

		return out;
	}


	float LengthSq() const;

	float Length() const;

	FPVector3 ToEuler() const;

	FPQuaternion Normalize() const;

};

struct FPMatrix
{
	DirectX::XMMATRIX Matrix = DirectX::XMMatrixIdentity();

	FPMatrix() : Matrix(DirectX::XMMatrixIdentity()) {}
	
	FPMatrix(DirectX::XMMATRIX Matrix) : Matrix(Matrix) {}

	//Matrix 곱
	FPMatrix operator*(const FPMatrix& rhs) const
	{
		return FPMatrix(Matrix * rhs.Matrix);
	}

	//Scalar 곱
	FPMatrix operator*(const float& rhs) const
	{
		return FPMatrix(rhs * Matrix);
	}

	FPMatrix operator*(const int& rhs) const
	{
		return FPMatrix(static_cast<float>(rhs) * Matrix);
	}


};


float Dot(const FPVector3& A, const FPVector3& B);

FPVector3 Cross(const FPVector3& A, const FPVector3& B);

FPVector3 Rotate(const FPQuaternion& quat, const FPVector3& vec);


FPVector4 PlaneFromPointNormal(const FPVector3& Point, const FPVector3& Normal);


FPMatrix MatrixIdentity();

FPMatrix MatrixOrthographicOffCenterLH(float ViewLeft, float ViewRight, float ViewBottom, float ViewTop, float NearZ, float FarZ);

FPMatrix MatrixScaling(float x, float y, float z);

FPMatrix MatrixTranslation(float x, float y, float z);

FPMatrix MatrixReflect(const FPVector4& Plane);

//역 행렬
FPMatrix MatrixInverse(FPMatrix& Matrix);

FPMatrix Transpose(FPMatrix& Matrix);

//Matrix로 Point 변환 (Perspective Divide 포함)
FPVector3 TransformCoord(const FPVector3& Point, const FPMatrix& Matrix);

//Matrix로 BoxSphereBounds 변환 (Box 8개 코너 변환 후 재계산)
FPBoxSphereBounds TransformBounds(const FPBoxSphereBounds& Bounds, const FPMatrix& Matrix);

//FPAABB(Min/Max)로 FPBoxSphereBounds 생성
FPBoxSphereBounds BoundsFromAABB(const FPAABB& AABB);

//Box Union (두 BoxSphereBounds를 하나로 합침)
FPBoxSphereBounds CombineBounds(const FPBoxSphereBounds& A, const FPBoxSphereBounds& B);

FPQuaternion Conjugate(const FPQuaternion& quat);

FPQuaternion Inverse(const FPQuaternion& quat);

FPQuaternion FromEuler(const FPVector3& eulerDeg);

FPQuaternion AngleAxis(float angleRad, const FPVector3& axis);

//Angle 범위 -180 ~ 180 제한
float NormalizeAxis(float Angle);


//Transform 행렬
FPMatrix MatrtixTranslation(const float& x, const float& y, const float& z);

FPMatrix MatrtixTranslation(const FPVector3& Location);

//Rotation 행렬

//RollPitchYaw
FPMatrix MatrixRotaionRollPitch(const float& PitchDegree, const float& YawDegree, const float& RollDegree);

//Quternion
FPMatrix MatrixRotationQuaternion(const FPQuaternion& quat);

//Scale 행렬
FPMatrix MatrixScaling(const FPVector3& Scale);


//View 행렬

//왼손 좌표계 용
FPMatrix MatrixLookAtLH(const FPVector3& eye, const FPVector3& target, const FPVector3& up);

FPMatrix MatrixLookToLH(const FPVector3& eye, const FPVector3& direction, const FPVector3& up);

//Projection 행렬
FPMatrix MatrixPerspectiveFovLH(const float& Fov, const float& Aspect, const float& Zn, const float& Zf);


///////////////////////////////////////////////////////////////////////
//
// Frustum (공용 Frustum Culling)
//

//View · Projection 으로 만든 Culling Frustum. Mesh · Ocean Tile · Effect · Decal 이 같은 구조체와 함수를 공용으로 씀
//Planes 순서 : 0 Left, 1 Right, 2 Bottom, 3 Top, 4 Near, 5 Far
//각 Plane 은 (A, B, C, D) : Ax + By + Cz + D = 0, Normal(A, B, C) 은 Frustum 안쪽을 향하고 정규화됨
struct FPFrustum
{
	std::array<FPVector4, 6> Planes;

	bool bValid = false;		//false 면 IsBoundsVisible 은 항상 true (잘못된 Frustum 으로 모든 Mesh 가 사라지지 않게)
};

//View * Projection 에서 Culling Frustum 계산 (엔진의 Row Vector 행렬 규칙 · DirectX Clip Space z = 0 ~ w)
//PaddingRatio : 좌우 · 상하 방향으로 넓힐 비율 (0.1 = 10%). 렌더링 Projection 은 바뀌지 않고 Culling Frustum 만 넓어짐
//DepthPadding : Near · Far Plane 을 바깥으로 넓힐 거리 (월드 단위)
//값이 유효하지 않으면 (음수 · NaN · 정규화 불가) bValid = false 인 Frustum 을 반환
FPFrustum CalculateFrustum(const FPMatrix& View, const FPMatrix& Projection, float PaddingRatio, float DepthPadding);

//Bounds 가 Frustum 바깥에 완전히 있으면 false. 일부라도 걸치면 true (보수적). Frustum 이 유효하지 않으면 항상 true
//Bounds 는 월드 공간이어야 함 (Mesh LocalBounds 는 TransformBounds 로 먼저 변환)
bool IsBoundsVisible(const FPBoxSphereBounds& Bounds, const FPFrustum& Frustum);

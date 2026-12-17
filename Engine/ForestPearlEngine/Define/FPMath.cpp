#include "FPMath.h"

float DegToRad(float degree)
{
	return degree * PI / 180.0f;
}

float RadToDeg(float rad)
{
	return rad * 180.0f / PI;
}

float Clamp(float value, float minValue, float maxValue)
{
	if (value < minValue) return minValue;
	if (value > maxValue) return maxValue;
	return value;
}

///////////////////////////////////////////////////////////////////////
//
// FPVector3 수학 함수
//

float FPVector3::LengthSq() const
{
	return x * x + y * y + z * z;
}

float FPVector3::Length() const
{
	return std::sqrt(this->LengthSq());
}

FPVector3 FPVector3::Normalize() const
{
	float len = this->Length();

	if (len <= 0.000001f) return FPVector3{ 0, 0, 0};
	return FPVector3{ x / len , y / len, z / len };
}

///////////////////////////////////////////////////////////////////////
//
// FPVector4 수학함수
//

FPVector4 FPVector4::operator*(const FPMatrix& rhs) const
{
	using namespace DirectX;

	XMVECTOR Vector = XMVectorSet(x, y, z, w);

	XMVECTOR Result = XMVector4Transform(Vector, rhs.Matrix);

	return {
		XMVectorGetX(Result),
		XMVectorGetY(Result),
		XMVectorGetZ(Result),
		XMVectorGetW(Result)
	};
}

float FPVector4::LengthSq() const
{
	return x * x + y * y + z * z + w * w;
}

float FPVector4::Length() const
{
	return std::sqrt(this->LengthSq());
}

FPVector4 FPVector4::Normalize() const
{
	float len = this->Length();

	if (len <= 0.000001f) return FPVector4{ 0, 0, 0 ,0};
	return FPVector4{ x / len , y / len, z / len, w /len };
}

///////////////////////////////////////////////////////////////////////
//
// FPQuaternion 수학 함수
//
float FPQuaternion::LengthSq() const
{
	return x * x +
		y * y +
		z * z +
		w * w;
}

float FPQuaternion::Length() const
{
	return std::sqrt(this->LengthSq());
}



FPQuaternion FPQuaternion::Normalize() const
{
	float len = this->Length();

	if (len <= 0.000001f) return FPQuaternion{ 0, 0, 0, 1 };
	return FPQuaternion{ x / len , y/len, z/len, w/len };
}


float Dot(const FPVector3& A, const FPVector3& B)
{
	return A.x * B.x + A.y * B.y + A.z * B.z;
}

FPVector3 Cross(const FPVector3& A, const FPVector3& B)
{
	return {
		   A.y * B.z - A.z * B.y,
		   A.z * B.x - A.x * B.z,
		   A.x * B.y - A.y * B.x
			};
}

FPVector3 Rotate(const FPQuaternion& quat, const FPVector3& vec)
{
	FPQuaternion Quatvec = { vec.x, vec.y, vec.z, 0.0f };

	FPQuaternion BaseQuat = quat.Normalize();

	FPQuaternion result = ((BaseQuat * Quatvec) * Inverse(BaseQuat));

	return FPVector3{result.x, result.y, result.z};
}

FPVector4 PlaneFromPointNormal(const FPVector3& Point, const FPVector3& Normal)
{
	DirectX::XMVECTOR PointVec{ Point.x, Point.y, Point.z };
	DirectX::XMVECTOR NormalVec{ Normal.x, Normal.y, Normal.z };

	return FPVector4(DirectX::XMPlaneFromPointNormal(PointVec, NormalVec));
}

FPMatrix MatrixIdentity()
{
	return FPMatrix(DirectX::XMMatrixIdentity());
}

FPMatrix MatrixOrthographicOffCenterLH(float ViewLeft, float ViewRight, float ViewBottom, float ViewTop, float NearZ, float FarZ)
{
	return FPMatrix(DirectX::XMMatrixOrthographicOffCenterLH(ViewLeft, ViewRight, ViewBottom, ViewTop, NearZ, FarZ));
}

FPMatrix MatrixScaling(float x, float y, float z)
{
	return FPMatrix(DirectX::XMMatrixScaling(x, y, z));
}

FPMatrix MatrixTranslation(float x, float y, float z)
{
	return FPMatrix(DirectX::XMMatrixTranslation(x, y, z));
}

FPMatrix MatrixInverse(FPMatrix& Matrix)
{
	return FPMatrix(DirectX::XMMatrixInverse(nullptr, Matrix.Matrix));
}

FPMatrix Transpose(FPMatrix& Matrix)
{
	return FPMatrix(DirectX::XMMatrixTranspose(Matrix.Matrix));
}

FPVector3 TransformCoord(const FPVector3& Point, const FPMatrix& Matrix)
{
	DirectX::XMVECTOR Vector = DirectX::XMVectorSet(Point.x, Point.y, Point.z, 1.0f);
	DirectX::XMVECTOR Result = DirectX::XMVector3TransformCoord(Vector, Matrix.Matrix);

	return FPVector3(Result);
}

FPBoxSphereBounds TransformBounds(const FPBoxSphereBounds& Bounds, const FPMatrix& Matrix)
{
	//Box의 8개 코너
	FPVector3 Corner[8] =
	{
		Bounds.Origin + FPVector3(-Bounds.BoxExtent.x, -Bounds.BoxExtent.y, -Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3( Bounds.BoxExtent.x, -Bounds.BoxExtent.y, -Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3(-Bounds.BoxExtent.x,  Bounds.BoxExtent.y, -Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3( Bounds.BoxExtent.x,  Bounds.BoxExtent.y, -Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3(-Bounds.BoxExtent.x, -Bounds.BoxExtent.y,  Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3( Bounds.BoxExtent.x, -Bounds.BoxExtent.y,  Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3(-Bounds.BoxExtent.x,  Bounds.BoxExtent.y,  Bounds.BoxExtent.z),
		Bounds.Origin + FPVector3( Bounds.BoxExtent.x,  Bounds.BoxExtent.y,  Bounds.BoxExtent.z),
	};

	FPVector3 Min = TransformCoord(Corner[0], Matrix);
	FPVector3 Max = Min;

	for (int i = 1; i < 8; i++)
	{
		FPVector3 World = TransformCoord(Corner[i], Matrix);

		Min.x = (World.x < Min.x) ? World.x : Min.x;
		Min.y = (World.y < Min.y) ? World.y : Min.y;
		Min.z = (World.z < Min.z) ? World.z : Min.z;

		Max.x = (World.x > Max.x) ? World.x : Max.x;
		Max.y = (World.y > Max.y) ? World.y : Max.y;
		Max.z = (World.z > Max.z) ? World.z : Max.z;
	}

	FPBoxSphereBounds Result;
	Result.Origin = (Min + Max) * 0.5f;
	Result.BoxExtent = (Max - Min) * 0.5f;
	Result.SphereRadius = Result.BoxExtent.Length();

	return Result;
}

FPBoxSphereBounds BoundsFromAABB(const FPAABB& AABB)
{
	FPBoxSphereBounds Result;
	Result.Origin = (AABB.Min + AABB.Max) * 0.5f;
	Result.BoxExtent = (AABB.Max - AABB.Min) * 0.5f;
	Result.SphereRadius = Result.BoxExtent.Length();

	return Result;
}

FPBoxSphereBounds CombineBounds(const FPBoxSphereBounds& A, const FPBoxSphereBounds& B)
{
	FPVector3 MinA = A.Origin - A.BoxExtent;
	FPVector3 MaxA = A.Origin + A.BoxExtent;

	FPVector3 MinB = B.Origin - B.BoxExtent;
	FPVector3 MaxB = B.Origin + B.BoxExtent;

	FPVector3 Min;
	FPVector3 Max;

	Min.x = (MinA.x < MinB.x) ? MinA.x : MinB.x;
	Min.y = (MinA.y < MinB.y) ? MinA.y : MinB.y;
	Min.z = (MinA.z < MinB.z) ? MinA.z : MinB.z;

	Max.x = (MaxA.x > MaxB.x) ? MaxA.x : MaxB.x;
	Max.y = (MaxA.y > MaxB.y) ? MaxA.y : MaxB.y;
	Max.z = (MaxA.z > MaxB.z) ? MaxA.z : MaxB.z;

	FPBoxSphereBounds Result;
	Result.Origin = (Min + Max) * 0.5f;
	Result.BoxExtent = (Max - Min) * 0.5f;
	Result.SphereRadius = Result.BoxExtent.Length();

	return Result;
}

FPQuaternion Conjugate(const FPQuaternion& quat)
{
	return FPQuaternion{ -quat.x, -quat.y, -quat.z, quat.w };
}

FPQuaternion Inverse(const FPQuaternion& quat)
{
	float lenSq = quat.LengthSq();
	FPQuaternion ConQuat = Conjugate(quat);

	if (lenSq <= 0.000001f)
	{
		return FPQuaternion{ 0.0f, 0.0f, 0.0f, 1.0f };
	}

	return FPQuaternion{ ConQuat.x / lenSq,
						 ConQuat.y / lenSq,
						 ConQuat.z / lenSq,
						 ConQuat.w / lenSq};
}

FPQuaternion AngleAxis(float angleRad, const FPVector3& axis)
{
	float half = angleRad * 0.5f;
	float s = std::sin(half);
	float c = std::cos(half);

	return FPQuaternion{axis.x * s, axis.y * s, axis.z * s, c}.Normalize();
}

float NormalizeAxis(float Angle)
{
	if (!std::isfinite(Angle))
	{
		return 0.0f;
	}

	Angle = std::fmod(Angle, 360.0f);

	if(Angle > 180.0f)
	{
		Angle -= 360.0f;
	}
	else if (Angle < -180.0f)
	{
		Angle += 360.0f;
	}

	return Angle;
}

float ConvertToRadian(float Degree)
{
	return 0.0f;
}

FPVector3 FPQuaternion::ToEuler() const
{
	FPQuaternion q = Normalize();

	FPVector3 euler;

	// x = Pitch
	// y = Yaw
	// z = Roll

	float sinPitch = 2.0f * (q.w * q.x - q.y * q.z);
	sinPitch = Clamp(sinPitch, -1.0f, 1.0f);

	euler.x = std::asin(sinPitch);

	euler.y = std::atan2(
		2.0f * (q.w * q.y + q.x * q.z),
		1.0f - 2.0f * (q.x * q.x + q.y * q.y)
	);

	euler.z = std::atan2(
		2.0f * (q.w * q.z + q.x * q.y),
		1.0f - 2.0f * (q.x * q.x + q.z * q.z)
	);

	euler.x = RadToDeg(euler.x);
	euler.y = RadToDeg(euler.y);
	euler.z = RadToDeg(euler.z);

	return euler;
}


FPQuaternion FromEuler(const FPVector3& eulerDeg)
{
	float pitch = DegToRad(eulerDeg.x);
	float yaw = DegToRad(eulerDeg.y);
	float roll = DegToRad(eulerDeg.z);

	FPQuaternion qx = AngleAxis(pitch, FPVector3{ 1, 0, 0 });
	FPQuaternion qy = AngleAxis(yaw, FPVector3{ 0, 1, 0 });
	FPQuaternion qz = AngleAxis(roll, FPVector3{ 0, 0, 1 });

	FPQuaternion q = qy * qx * qz;	//Yaw-Pitch-Roll 순 <- 회전이 이동하다면 곱하는 순서를 고려할 것

	return q.Normalize();
}

//Transform 행렬
FPMatrix MatrtixTranslation(const float& x, const float& y, const float& z)
{
	return FPMatrix(DirectX::XMMatrixTranslation(x, y, z));
}

FPMatrix MatrtixTranslation(const FPVector3& Location)
{
	return FPMatrix(DirectX::XMMatrixTranslation(Location.x, Location.y, Location.z));
}

//Rotation 행렬

//RollPitchYaw
FPMatrix MatrixRotaionRollPitch(const float& PitchDegree, const float& YawDegree, const float& RollDegree)
{
	float PitchRadian = DirectX::XMConvertToRadians(PitchDegree);
	float YawRadian = DirectX::XMConvertToRadians(YawDegree);
	float RollRadian = DirectX::XMConvertToRadians(RollDegree);

	return FPMatrix(DirectX::XMMatrixRotationRollPitchYaw(PitchRadian, YawRadian, RollRadian));
}

//Quternion
FPMatrix MatrixRotationQuaternion(const FPQuaternion& quat)
{
	DirectX::XMVECTOR quaternion{ quat.x, quat.y, quat.z, quat.w };
	return FPMatrix(DirectX::XMMatrixRotationQuaternion(quaternion));
}

//Scale 행렬
FPMatrix MatrixScaling(const FPVector3& Scale)
{
	DirectX::XMVECTOR ScaleVec{ Scale.x, Scale.y, Scale.z };
	return FPMatrix(DirectX::XMMatrixScalingFromVector(ScaleVec));
}

//Reflect 행렬
FPMatrix MatrixReflect(const FPVector4& Plane)
{
	DirectX::XMVECTOR PlaneVec{ Plane.x, Plane.y, Plane.z, Plane.w };
	return FPMatrix(DirectX::XMMatrixReflect(PlaneVec));
}


//View 행렬

//왼손 좌표계 용
FPMatrix MatrixLookAtLH(const FPVector3& eye, const FPVector3& target, const FPVector3& up)
{
	DirectX::XMVECTOR Eye{ eye.x, eye.y, eye.z };
	DirectX::XMVECTOR Target{ target.x, target.y, target.z };
	DirectX::XMVECTOR Up{ up.x, up.y, up.z };

	return FPMatrix(DirectX::XMMatrixLookAtLH(Eye, Target, Up));
}

FPMatrix MatrixLookToLH(const FPVector3& eye, const FPVector3& direction, const FPVector3& up)
{
	DirectX::XMVECTOR Eye{ eye.x, eye.y, eye.z };
	DirectX::XMVECTOR Direction{ direction.x, direction.y, direction.z };
	DirectX::XMVECTOR Up{ up.x, up.y, up.z };

	return FPMatrix(DirectX::XMMatrixLookToLH(Eye, Direction, Up));
}

//Projection 행렬
FPMatrix MatrixPerspectiveFovLH(const float& Fov, const float& Aspect, const float& Zn, const float& Zf)
{
	return FPMatrix(DirectX::XMMatrixPerspectiveFovLH(Fov, Aspect, Zn, Zf));
}


///////////////////////////////////////////////////////////////////////
//
// Frustum (공용 Frustum Culling)
//

FPFrustum CalculateFrustum(const FPMatrix& View, const FPMatrix& Projection, float PaddingRatio, float DepthPadding)
{
	FPFrustum Result;		//bValid = false

	//Padding 값 검증 : 0 이상의 유효한 값만 사용
	if (!std::isfinite(PaddingRatio) || !std::isfinite(DepthPadding) || PaddingRatio < 0.0f || DepthPadding < 0.0f)
	{
		return Result;
	}

	//Row Vector 규칙 : Clip = Position * View * Projection
	DirectX::XMFLOAT4X4 ViewProjection;
	DirectX::XMStoreFloat4x4(&ViewProjection, DirectX::XMMatrixMultiply(View.Matrix, Projection.Matrix));

	for (int Row = 0; Row < 4; ++Row)
	{
		for (int Column = 0; Column < 4; ++Column)
		{
			if (!std::isfinite(ViewProjection.m[Row][Column])) return Result;
		}
	}

	//Row Vector 규칙에서 Clip 좌표 성분 c 는 Position(x, y, z, 1) 과 ViewProjection 의 c 번째 "열" 의 내적
	//C0 = Clip.x 열, C1 = Clip.y 열, C2 = Clip.z 열, C3 = Clip.w 열
	auto GetColumn = [&ViewProjection](int Index)
	{
		return FPVector4(ViewProjection.m[0][Index], ViewProjection.m[1][Index], ViewProjection.m[2][Index], ViewProjection.m[3][Index]);
	};

	const FPVector4 C0 = GetColumn(0);
	const FPVector4 C1 = GetColumn(1);
	const FPVector4 C2 = GetColumn(2);
	const FPVector4 C3 = GetColumn(3);

	//Clip Space 범위 -w <= x <= w 를 -K * w <= x <= K * w 로 넓힘 (K = 1 + PaddingRatio). Z 는 DirectX 범위 0 <= z <= w
	const float K = 1.0f + PaddingRatio;

	Result.Planes[0] = C3 * K + C0;		//Left
	Result.Planes[1] = C3 * K - C0;		//Right
	Result.Planes[2] = C3 * K + C1;		//Bottom
	Result.Planes[3] = C3 * K - C1;		//Top
	Result.Planes[4] = C2;				//Near   (OpenGL 의 w + z 가 아니라 DirectX 의 z)
	Result.Planes[5] = C3 - C2;			//Far

	//Normal 정규화 (D 도 같은 길이로 나눔). Normal 이 0 에 가까우면 유효하지 않은 Frustum
	for (FPVector4& Plane : Result.Planes)
	{
		const float NormalLength = std::sqrt(Plane.x * Plane.x + Plane.y * Plane.y + Plane.z * Plane.z);
		if (!std::isfinite(NormalLength) || NormalLength < 1e-6f) return FPFrustum();

		const float InverseLength = 1.0f / NormalLength;
		Plane.x *= InverseLength;
		Plane.y *= InverseLength;
		Plane.z *= InverseLength;
		Plane.w *= InverseLength;
	}

	//Near · Far 여유 : Normal 이 안쪽을 향하므로 D 를 키우면 Plane 이 바깥으로 밀림 (렌더링 카메라의 Zn · Zf 는 그대로)
	Result.Planes[4].w += DepthPadding;
	Result.Planes[5].w += DepthPadding;

	Result.bValid = true;
	return Result;
}

bool IsBoundsVisible(const FPBoxSphereBounds& Bounds, const FPFrustum& Frustum)
{
	if (!Frustum.bValid) return true;

	//유효하지 않은 Bounds 는 판단할 수 없으므로 그리는 쪽으로 (사라지는 것보다 안전)
	if (!std::isfinite(Bounds.Origin.x) || !std::isfinite(Bounds.Origin.y) || !std::isfinite(Bounds.Origin.z)
		|| !std::isfinite(Bounds.BoxExtent.x) || !std::isfinite(Bounds.BoxExtent.y) || !std::isfinite(Bounds.BoxExtent.z))
	{
		return true;
	}

	constexpr float Epsilon = 1e-4f;

	for (const FPVector4& Plane : Frustum.Planes)
	{
		//Bounds 중심에서 Plane 까지의 Signed Distance (안쪽 > 0)
		const float Distance = Plane.x * Bounds.Origin.x + Plane.y * Bounds.Origin.y + Plane.z * Bounds.Origin.z + Plane.w;

		//Box 의 Extent 를 Plane Normal 방향으로 투영한 길이
		const float ProjectedRadius = std::fabs(Plane.x) * Bounds.BoxExtent.x + std::fabs(Plane.y) * Bounds.BoxExtent.y + std::fabs(Plane.z) * Bounds.BoxExtent.z;

		//Box 전체가 이 Plane 바깥에 있으면 Frustum 밖
		if (Distance + ProjectedRadius < -Epsilon) return false;
	}

	return true;
}
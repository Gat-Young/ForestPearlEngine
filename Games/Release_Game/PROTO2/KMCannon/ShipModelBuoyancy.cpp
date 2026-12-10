#include "ShipBuoyancy.h"
#include "ShipModel.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPStaticMesh.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include <cmath>
#include <fstream>

void ShipBuoyancy::BindOcean()
{
	auto* Ocean = static_cast<AOcean*>(FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "AOcean"));
	SetOcean(Ocean ? Ocean->GetOceanComponent() : nullptr);
}

void ShipBuoyancy::UpdatePose(ShipModel* Model, FPSceneComponent& Root, float Roll, float Pitch)
{
	if (!Model) return;
	const auto* Timer = Owner->GetWorld()->GetGameTimer();
	float HeightChange = 0;
	FPQuaternion WaveTilt{};
	if (Solve(Model->GetBuoyancyHull(), Model->GetBuoyancyPivot(), Model->GetSteeringRoll(Roll),
		Timer->TotalTime(), Timer->DeltaTime(), WaveTilt, HeightChange))
		Root.AddWorldOffset({0, HeightChange, 0});
	Model->ApplyBuoyancyTilt(Roll, Pitch, WaveTilt);
}

void ShipModel::LoadBuoyancyPoints()
{
	auto& V = Variants[Current];
	const auto& Type = GetShipTypes()[Current];
	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const auto Mount = RootComponent->GetRelativeTransform();
	const auto ModelToShip = MatrixScaling(Mount.Scale) * MatrixRotationQuaternion(FromEuler(BaseRotation))
		* MatrtixTranslation(Mount.Location);
	FPBoxSphereBounds Box{};
	bool HasBounds = false;
	for (size_t i = 0; i < V.Meshes.size(); ++i)
	{
		const auto& Mesh = Assets->GetStaticMeshData_(Type.MeshNames[i]);
		const auto& LocalBox = Assets->GetMeshData(Mesh.NodeName).BoundingBox;
		const auto T = V.Meshes[i]->GetRelativeTransform();
		const auto MeshToShip = MatrixScaling(T.Scale) * MatrixRotationQuaternion(T.QuaternionRotation)
			* MatrtixTranslation(T.Location) * ModelToShip;
		const auto Bounds = TransformBounds(BoundsFromAABB(LocalBox), MeshToShip);
		Box = HasBounds ? CombineBounds(Box, Bounds) : Bounds;
		HasBounds = true;
	}
	if (!HasBounds) return;
	const auto Min = Box.Origin - Box.BoxExtent, Max = Box.Origin + Box.BoxExtent;
	auto& Hull = V.Hull;
	auto& Points = Hull.Points;
	Points[0].BaseLocalPosition = {Box.Origin.x, Min.y, Max.z};
	Points[1].BaseLocalPosition = Min;
	Points[2].BaseLocalPosition = {Max.x, Min.y, Min.z};
	static const auto Settings = [] {
		std::ifstream File(FPPathManager::Get().GetAssetPath("Model/KM/Buoyancy.json"));
		return File ? nlohmann::json::parse(File, nullptr, false) : nlohmann::json::object();
	}();
	const auto Json = Settings.is_object() ? Settings.value(Type.Id, nlohmann::json::object()) : nlohmann::json::object();
	const auto ReadAngleLimit = [&](const char* Key, float Default) {
		if (!Json.contains(Key) || !Json[Key].is_number()) return Default;
		const float Degrees = Json[Key].get<float>();
		return std::isfinite(Degrees) && Degrees >= 0 && Degrees <= 90 ? Degrees : Default;
	};
	Hull.MaxPitchDegrees = ReadAngleLimit("MaxPitchDegrees", Hull.MaxPitchDegrees);
	Hull.MaxRollDegrees = ReadAngleLimit("MaxRollDegrees", Hull.MaxRollDegrees);
	if (Json.contains("PointScale") && Json["PointScale"].is_number())
	{
		const float Scale = Json["PointScale"].get<float>();
		if (std::isfinite(Scale) && Scale > 0) Hull.PointScale = Scale;
	}
	if (Json.contains("ReferenceDraft") && Json["ReferenceDraft"].is_number())
	{
		const float Draft = Json["ReferenceDraft"].get<float>();
		if (std::isfinite(Draft) && Draft > 0) Hull.ReferenceDraft = Draft;
	}
	Hull.CenterOfMass = (Points[0].BaseLocalPosition + Points[1].BaseLocalPosition
		+ Points[2].BaseLocalPosition) * (1.0f / 3);
	Hull.CenterOfMass.y += Hull.ReferenceDraft * 0.5f;
	if (Json.contains("CenterOfMass"))
	{
		const auto& C = Json["CenterOfMass"];
		if (C.is_array() && C.size() == 3 && C[0].is_number() && C[1].is_number() && C[2].is_number())
			Hull.CenterOfMass = {C[0].get<float>(), C[1].get<float>(), C[2].get<float>()};
	}
	if (Json.contains("InertiaScale"))
	{
		const auto& S = Json["InertiaScale"];
		if (S.is_array() && S.size() == 2 && S[0].is_number() && S[1].is_number())
		{
			const float Pitch = S[0].get<float>(), Roll = S[1].get<float>();
			if (Pitch > 0 && Roll > 0 && std::isfinite(Pitch) && std::isfinite(Roll))
				Hull.InertiaScale = {Pitch, Roll};
		}
	}
	const char* Keys[] = {"Front", "BackLeft", "BackRight"};
	for (size_t i = 0; i < Points.size(); ++i)
	{
		if (!Json.contains(Keys[i]) || !Json[Keys[i]].is_object()) continue;
		const auto& J = Json[Keys[i]];
		auto& P = Points[i];
		if (J.contains("OffsetX") && J["OffsetX"].is_number()) P.OffsetX = J["OffsetX"].get<float>();
		if (J.contains("OffsetZ") && J["OffsetZ"].is_number()) P.OffsetZ = J["OffsetZ"].get<float>();
	}
	V.HasBuoyancyPoints = true;
}

const FPBuoyancyPoints* ShipModel::GetBuoyancyPoints() const
{
	const auto* Hull = GetBuoyancyHull();
	return Hull ? &Hull->Points : nullptr;
}

const FPBuoyancyHull* ShipModel::GetBuoyancyHull() const
{
	return !Variants.empty() && Cur().HasBuoyancyPoints ? &Cur().Hull : nullptr;
}

FPVector3 ShipModel::GetBuoyancyPivot() const
{
	return RootComponent->GetRelativeTransform().Location;
}

FPQuaternion ShipModel::GetSteeringRoll(float Degrees) const
{
	if (const auto* Hull = GetBuoyancyHull())
		Degrees = Clamp(Degrees, -Hull->MaxRollDegrees, Hull->MaxRollDegrees);
	const auto Base = FromEuler(BaseRotation);
	return Base * FromEuler({0, 0, Degrees}) * Conjugate(Base);
}

void ShipModel::ApplyBuoyancyTilt(float Roll, float Pitch, const FPQuaternion& WaveTilt)
{
	const auto* Hull = GetBuoyancyHull();
	if (Hull) Roll = Clamp(Roll, -Hull->MaxRollDegrees, Hull->MaxRollDegrees);
	const auto Base = FromEuler(BaseRotation);
	// Match the input-only SetRoll pose in the model's mounting frame.
	const auto InputPose = FromEuler({BaseRotation.x + Pitch, BaseRotation.y, BaseRotation.z + Roll});
	auto Tilt = WaveTilt * (InputPose * Conjugate(Base));
	if (Hull)
	{
		// Also bound steering when the ocean is inactive and the solver supplies no tilt.
		auto Euler = Tilt.ToEuler();
		if (std::abs(Euler.x) > Hull->MaxPitchDegrees || std::abs(Euler.z) > Hull->MaxRollDegrees)
		{
			Euler.x = Clamp(Euler.x, -Hull->MaxPitchDegrees, Hull->MaxPitchDegrees);
			Euler.z = Clamp(Euler.z, -Hull->MaxRollDegrees, Hull->MaxRollDegrees);
			Tilt = FromEuler(Euler);
		}
	}
	RootComponent->SetRelativeRotation((Tilt * Base).ToEuler());
}

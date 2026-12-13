#pragma once
#include "../Object/Object.h"
#include "../Define/FPMath.h"
#include <string>
#include <vector>
#include <cstdint>

class FPMaterialInterface;
class FPSceneComponent;
class FPDecalComponent;

class FPGameplayStatics : public FPObject
{
public:

	virtual ~FPGameplayStatics() = default;

	static class FPActor* GetActorOfClass(FPWorld* World, std::string ClassName);

	static void GetAllActorsOfClass(FPWorld* World, std::string ClassName, std::vector<FPActor*>& OutActors);

	static std::vector<class FPActor*> GetAllActors(FPWorld* World);

	//World Space 기준의 독립 Decal을 생성 (생성을 요청한 Actor의 생명주기에 종속되지 않음)
	static FPDecalComponent* SpawnDecalAtLocation(
		FPWorld* World,
		FPMaterialInterface* Material,
		const FPVector3& DecalSize,
		const FPVector3& Location,
		const FPVector3& Rotation,
		float LifeTime = -1.0f,
		float FadeInDuration = 0.0f,
		float FadeOutDuration = 0.0f,
		float Opacity = 1.0f
	);

	//Parent Component의 Local Space 기준으로 Decal을 생성하고 Attachment함
	static FPDecalComponent* SpawnDecalAttached(
		FPSceneComponent* Parent,
		FPMaterialInterface* Material,
		const FPVector3& DecalSize,
		const FPVector3& RelativeLocation,
		const FPVector3& RelativeRotation,
		float LifeTime = -1.0f,
		float FadeInDuration = 0.0f,
		float FadeOutDuration = 0.0f,
		float Opacity = 1.0f
	);
};
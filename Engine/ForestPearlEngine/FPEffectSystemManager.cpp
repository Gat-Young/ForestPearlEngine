#include "FPEffectSystemManager.h"
#include "FPEffectRenderList.h"

FPEffectSystem* FPEffectSystemManager::GetOrCreate(const std::string& ClassName)
{
	FPGameProjectClassRegistry* ClassRegistry =
		static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	if (!ClassRegistry->HasEffectSystemFactory(ClassName)) return nullptr;

	const std::type_index* ClassType = ClassRegistry->GetEffectSystemClassType(ClassName);
	if (ClassType == nullptr) return nullptr;

	auto It = EffectSystems.find(*ClassType);
	if (It != EffectSystems.end())
	{
		return It->second.get();
	}

	std::unique_ptr<FPEffectSystem> NewSystem = ClassRegistry->CreateEffectSystem(ClassName);
	if (NewSystem == nullptr) return nullptr;

	NewSystem->Initialize();

	FPEffectSystem* RawPtr = NewSystem.get();
	EffectSystems.insert_or_assign(*ClassType, std::move(NewSystem));
	return RawPtr;
}

void FPEffectSystemManager::Update(float DeltaTime)
{
	for (auto& [ClassType, System] : EffectSystems)
	{
		System->Update(DeltaTime);
	}
}

void FPEffectSystemManager::CollectRenderData(FPEffectRenderList& RenderList)
{
	for (auto& [ClassType, System] : EffectSystems)
	{
		System->CollectRenderData(RenderList);
	}
}

void FPEffectSystemManager::Reset()
{
	for (auto& [ClassType, System] : EffectSystems)
	{
		System->Reset();
	}
}

void FPEffectSystemManager::Finalize()
{
	for (auto& [ClassType, System] : EffectSystems)
	{
		System->Finalize();
	}

	EffectSystems.clear();
}

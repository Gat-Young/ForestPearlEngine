#include "FPGameProjectClassRegistry.h"
#include "FPEffectSystem.h"


std::unique_ptr<FPObject> FPGameProjectClassRegistry::Create(const std::string& ClassName) const
{
	auto it = factories.find(ClassName);

	if (it == factories.end())
	{
		return nullptr;
	}

	return it->second();
}

bool FPGameProjectClassRegistry::HasFactory(std::string ClassName)
{
	if (factories.count(ClassName) > 0)
	{
		return true;
	}
	return false;
}

const std::type_index* FPGameProjectClassRegistry::GetClassType(const std::string& ClassName) const
{
	auto It = ClassTypeMap.find(ClassName);

	if (It == ClassTypeMap.end())
		return nullptr;

	return &It->second;
}

std::unique_ptr<FPEffectSystem> FPGameProjectClassRegistry::CreateEffectSystem(const std::string& ClassName) const
{
	auto It = EffectSystemFactories.find(ClassName);

	if (It == EffectSystemFactories.end())
	{
		return nullptr;
	}

	return It->second();
}

const std::type_index* FPGameProjectClassRegistry::GetEffectSystemClassType(const std::string& ClassName) const
{
	auto It = EffectSystemClassTypeMap.find(ClassName);

	if (It == EffectSystemClassTypeMap.end())
		return nullptr;

	return &It->second;
}

bool FPGameProjectClassRegistry::HasEffectSystemFactory(const std::string& ClassName) const
{
	return EffectSystemFactories.count(ClassName) > 0;
}
#include "InputMappingContext.h"
#include "InputAction.h"
#include "../../Define/FPMath.h"
#include <iostream>

void FPInputMappingContext::AddMappingKey(const std::string& IAName, USHORT VKey, FModifyInfo MappingInfo)
{
	//std::cout << "AddMappingKey :: " << VKey << "\n";
	MappingKeys.insert({ VKey, { IAName, MappingInfo } });
}

void FPInputMappingContext::RemoveMappingKey(USHORT VKey)
{
	MappingKeys.erase(VKey);
}

void FPInputMappingContext::ClearMappingKeys()
{
	MappingKeys.clear();
}

bool FPInputMappingContext::HasMappingKey(USHORT VKey) const
{
	return MappingKeys.find(VKey) != MappingKeys.end();
}

bool FPInputMappingContext::SearchMappingInfo(USHORT VKey, std::string& IAName, FModifyInfo& OutMappingInfo) const
{
	auto Iter = MappingKeys.find(VKey);
	if (Iter != MappingKeys.end())
	{
		IAName = Iter->second.first;
		OutMappingInfo = Iter->second.second;
		return true;
	}
	else
	{
		return false;
	}
}

bool FPInputMappingContext::GetMappedKeys(const std::string& IAName, std::set<USHORT>& MappedKeys)
{
	for (auto& [key, pairVal] : MappingKeys)
	{
		auto& [name, modInfo] = pairVal;
		if (name == IAName)
		{
			MappedKeys.insert(key);
		}
	}

	return !MappedKeys.empty();
}

FInputValue FPInputMappingContext::ApplyModify(FInputValue InputData, const FModifyInfo& Info)
{
	if (Info.bIsPositive != ENegative::Positive)
	{
		InputData = InputData * -1;
	}

	const float X = InputData.X;
	const float Y = InputData.Y;
	const float Z = InputData.Z;

	switch (Info.Swizzle)
	{
	case ESwizzle::YZX:
		InputData.Y = X;
		InputData.Z = Y;
		InputData.X = Z;
		break;
	case ESwizzle::ZXY:
		InputData.Z = X;
		InputData.X = Y;
		InputData.Y = Z;
		break;
	default:
		break;
	}

	return InputData;
}

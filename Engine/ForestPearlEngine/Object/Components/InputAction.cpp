#include "InputAction.h"

namespace
{
	unsigned int NextBindHandle = 1;
}

unsigned int FPInputAction::BindFunc(FBindInfo InBindInfo)
{
	for (const FBindInfo& BindInfo : BindInfos)
	{
		if (InBindInfo.CallState == BindInfo.CallState && InBindInfo.BindObj == BindInfo.BindObj && InBindInfo.FuncKey == BindInfo.FuncKey)
		{
			return BindInfo.Handle;
		}
	}

	InBindInfo.Handle = NextBindHandle++;
	BindInfos.push_back(InBindInfo);
	return InBindInfo.Handle;
}

bool FPInputAction::Unbind(unsigned int Handle)
{
	for (auto Iter = BindInfos.begin(); Iter != BindInfos.end(); ++Iter)
	{
		if (Iter->Handle == Handle)
		{
			BindInfos.erase(Iter);
			return true;
		}
	}
	return false;
}

int FPInputAction::UnbindObject(void* BindObj)
{
	int Removed = 0;
	for (auto Iter = BindInfos.begin(); Iter != BindInfos.end();)
	{
		if (Iter->BindObj == BindObj)
		{
			Iter = BindInfos.erase(Iter);
			++Removed;
		}
		else
		{
			++Iter;
		}
	}
	return Removed;
}

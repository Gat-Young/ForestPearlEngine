#pragma once
#include <vector>
#include <functional>
#include "../../Define/FPMath.h"
#include "../../InputValue.h"
#include "../../Systems/KeyStateEnum.h"

struct FBindInfo
{
	enum EKeyState CallState;
	void* BindObj;
	std::function<void(FInputValue)> BindFuncPtr;

	// 바인딩 등록 번호 (Unbind 에 사용). 0 = 아직 등록 안 됨
	unsigned int Handle = 0;

	// 바인딩한 멤버 함수 포인터의 바이트 (같은 Obj · 같은 상태 · 같은 함수의 중복 바인딩을 걸러냄)
	std::vector<unsigned char> FuncKey;
};

class FPInputAction
{
public:
	std::vector<FBindInfo>& GetBindInfos() { return BindInfos; }
	const std::vector<FBindInfo>& GetBindInfos() const { return BindInfos; }

	// 같은 (BindObj, CallState, 함수) 가 이미 있으면 새로 넣지 않고 기존 Handle 을 돌려줌
	unsigned int BindFunc(FBindInfo InBindInfo);

	bool Unbind(unsigned int Handle);
	int UnbindObject(void* BindObj);	// 지운 개수

private:
	std::vector<FBindInfo> BindInfos;
};

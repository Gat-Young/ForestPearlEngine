#pragma once
#include <vector>
#include <functional>
#include <unordered_map>
#include <cstring>
#include "../../MCLOG.h"
#include "Windows.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "../../FPGameInstance.h"
#include "../../Systems/KeyStateEnum.h"
#include "../../Define/FPMath.h"
#include "../../Systems/InputSystem.h"
#include "../../InputValue.h"

//////////////////////////////////////////////////////////////////////////////
//
// Controller 의 입력 컴포넌트
//
//  - 만들어질 때 FPInputSystem 에 등록되고, 기본 IMC(IMC_Default)가 자동으로 켜짐
//    -> GetIMC / AddMappingKey / BindMethod 만 쓰는 기존 GameProject 는 수정 없이 그대로 동작
//  - 상태별로 IMC 를 나누려면 FPInputMappingContext 를 직접 만들어 AddMappingContext 로 켜고 끔 (IMC 객체의 소유 · 파괴는 만든 쪽 책임.
//    파괴하기 전에 RemoveMappingContext 나 ClearMappingContexts 를 먼저 호출할 것)
//  - 활성 IMC 검색과 입력 소비는 FPInputSystem 이 하고, 이 컴포넌트는 전달받은 IA 의 바인딩 함수만 실행함 (ExecuteAction)
//
class FPInputComponent
{
public:
	FPInputComponent(void* Controller);
	~FPInputComponent();

	// 없는 IA 이름이면 빈 IA 를 만들어서 돌려줌 (nullptr 참조 없음)
	FPInputAction& GetIA(const std::string& IAName);

	// 기본 IMC (기존 GameProject 호환용)
	FPInputMappingContext& GetIMC() { return *IMC; }
	void AddMappingKey(const std::string& IANAme, USHORT VKey, FModifyInfo MappingInfo);
	void RemoveMappingKey(USHORT VKey);

	// 다중 IMC : Priority 가 높은 IMC 부터 검색함. 같은 Priority 는 나중에 켠 IMC 가 먼저
	void AddMappingContext(FPInputMappingContext* Context, int Priority = 0, EInputContextPolicy Policy = EInputContextPolicy::Overlay);
	void RemoveMappingContext(FPInputMappingContext* Context);
	void ClearMappingContexts();
	bool HasMappingContext(FPInputMappingContext* Context) const;

	// 멤버 함수를 IA 의 지정한 KeyState 에 바인딩. 같은 (IA, 객체, 상태, 함수)를 다시 바인딩하면 새로 만들지 않고 기존 Handle 을 돌려줌
	template<typename TObj>
	unsigned int BindMethod(const std::string& IAName, TObj* BindActor, EKeyState BindKeyState, void(TObj::* FuncPtr)(FInputValue))
	{
		FPInputAction& IA = GetIA(IAName);

		FBindInfo BindInfo;

		BindInfo.CallState = BindKeyState;

		BindInfo.BindObj = BindActor;

		BindInfo.FuncKey.resize(sizeof(FuncPtr));
		std::memcpy(BindInfo.FuncKey.data(), &FuncPtr, sizeof(FuncPtr));

		//std::cout << "BindActor ptr: " << (void*)BindActor << "\n";
		BindInfo.BindFuncPtr = [BindActor, FuncPtr](FInputValue val)
			{
				//std::cout << "Lambda called! BindActor: " << (void*)BindActor << "\n";
				(BindActor->*FuncPtr)(val);
			};

		return IA.BindFunc(BindInfo);
	}

	// 바인딩 해제 : Handle 로 하나만, 또는 어떤 객체에 걸린 모든 IA 의 바인딩 전부
	void Unbind(unsigned int Handle);
	void UnbindObject(void* BindObj);

	// FPInputSystem 이 호출 : IA 의 바인딩 중 KeyState 가 같고 지금 Possess 된 Pawn 이나 Controller 에 걸린 함수만 실행. 실행한 것이 있으면 true
	bool ExecuteAction(const std::string& IAName, EKeyState KeyState, FInputValue Value);

	// 기존 호환 : 입력은 FPGameInstance::Tick 에서 프레임당 한 번 이미 실행되므로, 남은 입력이 있을 때만 처리됨
	void ProcessInputTick();

	void Possess(void* Pawn);
	void UnPossess();

private:
	bool IsBindTarget(void* BindObj, void* Pawn, void* Controller) const;

private:
	FPInputMappingContext* IMC = nullptr;		// 기본 IMC (이 컴포넌트가 소유)

	std::unordered_map<std::string, FPInputAction*> ActivatedIA;

	void* PossessedPawn = nullptr;
	void* PlayerController = nullptr;
};

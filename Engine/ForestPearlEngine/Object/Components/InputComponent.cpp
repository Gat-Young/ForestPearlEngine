#include "InputComponent.h"
#include "InputAction.h"
#include "../../FPGameInstance.h"

FPInputComponent::FPInputComponent(void* Controller)
{
	IMC = new FPInputMappingContext();
	PlayerController = Controller;

	// InputSystem 에 등록하고 기본 IMC 를 켬 (기존 GameProject 는 따로 켜지 않아도 AddMappingKey 가 바로 동작)
	FPInputSystem* InputSystem = static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem());
	InputSystem->RegisterInputComponent(this);
	InputSystem->AddMappingContext(this, IMC, 0, EInputContextPolicy::Overlay);
}

FPInputComponent::~FPInputComponent()
{
	// 등록 정보 해제 (활성 IMC · 활성 입력 정리) 를 먼저 하고 나서 IMC 를 지움
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet())
	{
		InputSystem->UnregisterInputComponent(this);
	}

	delete IMC;
	IMC = nullptr;

	for (auto& pair : ActivatedIA) {
		delete pair.second;
	}
	ActivatedIA.clear();
}

FPInputAction& FPInputComponent::GetIA(const std::string& IAName)
{
	FPInputAction*& IA = ActivatedIA[IAName];
	if (IA == nullptr)
	{
		IA = new FPInputAction();
	}
	return *IA;
}

void FPInputComponent::AddMappingKey(const std::string& IANAme, USHORT VKey, FModifyInfo MappingInfo)
{
	//std::cout << "AddMappingKey Begin\n";
	IMC->AddMappingKey(IANAme, VKey, MappingInfo);
}

void FPInputComponent::RemoveMappingKey(USHORT VKey)
{
	IMC->RemoveMappingKey(VKey);
}

void FPInputComponent::AddMappingContext(FPInputMappingContext* Context, int Priority, EInputContextPolicy Policy)
{
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->AddMappingContext(this, Context, Priority, Policy);
}

void FPInputComponent::RemoveMappingContext(FPInputMappingContext* Context)
{
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->RemoveMappingContext(this, Context);
}

void FPInputComponent::ClearMappingContexts()
{
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->ClearMappingContexts(this);
}

bool FPInputComponent::HasMappingContext(FPInputMappingContext* Context) const
{
	FPInputSystem* InputSystem = FPInputSystem::TryGet();
	return InputSystem != nullptr && InputSystem->HasMappingContext(const_cast<FPInputComponent*>(this), Context);
}

void FPInputComponent::Unbind(unsigned int Handle)
{
	for (auto& pair : ActivatedIA)
	{
		if (pair.second != nullptr && pair.second->Unbind(Handle)) return;
	}
}

void FPInputComponent::UnbindObject(void* BindObj)
{
	for (auto& pair : ActivatedIA)
	{
		if (pair.second != nullptr) pair.second->UnbindObject(BindObj);
	}
}

void FPInputComponent::ProcessInputTick()
{
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->DispatchInput();
}

void FPInputComponent::Possess(void* Pawn)
{
	if (this->PossessedPawn == Pawn) return;

	this->PossessedPawn = Pawn;

	// Pawn 이 바뀌면 눌려 있던 입력을 종료 (이전 Pawn 의 Action 이 남지 않게 함)
	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->CancelActiveActions(this);
}

void FPInputComponent::UnPossess()
{
	if (this->PossessedPawn == nullptr) return;

	this->PossessedPawn = nullptr;

	if (FPInputSystem* InputSystem = FPInputSystem::TryGet()) InputSystem->CancelActiveActions(this);
}

// Possess 된 Pawn 이나 Controller 에 걸린 바인딩만 실행 (Pawn 이 바뀐 뒤 이전 Pawn 의 함수가 호출되지 않게 함)
bool FPInputComponent::IsBindTarget(void* BindObj, void* Pawn, void* Controller) const
{
	return BindObj != nullptr && (BindObj == Pawn || BindObj == Controller);
}

bool FPInputComponent::ExecuteAction(const std::string& IAName, EKeyState KeyState, FInputValue Value)
{
	auto Iter = ActivatedIA.find(IAName);
	if (Iter == ActivatedIA.end() || Iter->second == nullptr)
	{
		return false;
	}

	void* Pawn = PossessedPawn;
	void* Controller = PlayerController;

	// 실행할 바인딩이 없으면 복사 없이 끝냄
	bool bAny = false;
	for (const FBindInfo& BindInfo : Iter->second->GetBindInfos())
	{
		if (BindInfo.CallState == KeyState && IsBindTarget(BindInfo.BindObj, Pawn, Controller) && BindInfo.BindFuncPtr)
		{
			bAny = true;
			break;
		}
	}
	if (!bAny) return false;

	// 콜백이 BindMethod / Unbind / Possess 를 호출해 목록이 바뀌어도 안전하도록 복사해서 실행
	const std::vector<FBindInfo> BindInfos = Iter->second->GetBindInfos();

	bool bExecuted = false;
	for (const FBindInfo& BindInfo : BindInfos)
	{
		if (BindInfo.CallState != KeyState) continue;
		if (!IsBindTarget(BindInfo.BindObj, Pawn, Controller)) continue;
		if (!BindInfo.BindFuncPtr) continue;

		BindInfo.BindFuncPtr(Value);
		bExecuted = true;
	}

	return bExecuted;
}

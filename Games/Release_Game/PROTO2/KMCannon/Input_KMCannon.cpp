#include "Input_KMCannon.h"
#include "API_KMCannon.h"
#include "ShipWeapons.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"

const char* Input_KMCannon::IA_NAME = "IA_KMCannon";

namespace
{
	using API_KMCannon::ESide;

	const USHORT KEY_FIRE = VK_RETURN;
	const USHORT KEY_FIRE_LOOK = VK_SPACE;	//카메라가 보는 쪽 포만, 빛 없이

	//Enter 누른 채 숫자 : 어느 뱃전을, 빛을 켜고 쏠지
	struct Shot { USHORT Key; ESide Side; bool bLight; };
	const Shot SHOTS[] =
	{
		{ '1', ESide::All,   true  },
		{ '2', ESide::Left,  true  },
		{ '3', ESide::Right, true  },
		{ '4', ESide::All,   false },
		{ '5', ESide::Left,  false },
		{ '6', ESide::Right, false },
	};

	bool IsDown(USHORT Key)
	{
		FPInputSystem* Input = static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem());
		return Input != nullptr && Input->bIsKeyDown(Key);
	}
}

void Input_KMCannon::AddMappings(FPInputComponent& Input)
{
	FModifyInfo Trigger = { ESwizzle::XYZ, ENegative::Positive };
	Input.AddMappingKey(IA_NAME, KEY_FIRE, Trigger);
	Input.AddMappingKey(IA_NAME, KEY_FIRE_LOOK, Trigger);

	for (const Shot& S : SHOTS)
		Input.AddMappingKey(IA_NAME, S.Key, Trigger);
	Input.AddMappingKey(IA_NAME, '7', Trigger);	//P+7 용 (발사 표엔 없음 → Enter+7 = 아무것도 안 함)
	Input.AddMappingKey(IA_NAME, '8', Trigger);	//P+8 용 : 다음 전투 (KMGameMode::OnKey)
}

//Enter 나 숫자가 눌린 순간 : 지금 눌려 있는 키 조합으로 판단 (Enter 만, 숫자만 = 아무것도 안 함)
int Input_KMCannon::OnKeyDown(ShipWeapons& Weapons, const FPVector3& LookTarget)
{
	if (IsDown(KEY_FIRE_LOOK)) return Weapons.FireToward(LookTarget, false);

	if (!IsDown(KEY_FIRE)) return 0;

	for (const Shot& S : SHOTS)
	{
		if (IsDown(S.Key))
		{
			return Weapons.Fire(S.Side, S.bLight);
		}
	}
	return 0;
}
#include "Input_KMCannon.h"
#include "API_KMCannon.h"
#include "ShipWeapons.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"

const char* Input_KMCannon::IA_NAME = "IA_KMCannon";

namespace
{
	using API_KMCannon::ESide;

	const USHORT KEY_FIRE = VK_RETURN;
	const USHORT KEY_FIRE_LOOK = VK_SPACE;	//카메라가 보는 쪽 포만

	//Enter 누른 채 숫자 : 어느 뱃전을 쏠지 (4 ~ 6 은 1 ~ 3 과 같음 : P+4 ~ 6 이 이 키 등록을 씀)
	struct Shot { USHORT Key; ESide Side; };
	const Shot SHOTS[] =
	{
		{ '1', ESide::All   },
		{ '2', ESide::Left  },
		{ '3', ESide::Right },
		{ '4', ESide::All   },
		{ '5', ESide::Left  },
		{ '6', ESide::Right },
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
	Input.AddMappingKey(IA_NAME, '0', Trigger);	//P+0 용 (발사 표엔 없음)
	Input.AddMappingKey(IA_NAME, '7', Trigger);	//P+7 용 (발사 표엔 없음 → Enter+7 = 아무것도 안 함)
	Input.AddMappingKey(IA_NAME, '8', Trigger);	//P+8 용 : 다음 전투 (KMGameMode::OnKey)
}

//Enter 나 숫자가 눌린 순간 : 지금 눌려 있는 키 조합으로 판단 (Enter 만, 숫자만 = 아무것도 안 함)
int Input_KMCannon::OnKeyDown(ShipWeapons& Weapons, const FPVector3& LookTarget)
{
	if (IsDown(KEY_FIRE_LOOK)) return Weapons.FireToward(LookTarget);

	if (!IsDown(KEY_FIRE)) return 0;

	for (const Shot& S : SHOTS)
	{
		if (IsDown(S.Key))
		{
			return Weapons.Fire(S.Side);
		}
	}
	return 0;
}
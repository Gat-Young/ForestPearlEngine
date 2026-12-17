#pragma once
#include <unordered_map>
#include <string>
#include <set>
#include "../../Systems/KeyStateEnum.h"
#include "../../InputValue.h"

class FPInputAction;

enum class ESwizzle
{
	XYZ,
	YZX,
	ZXY
};

enum class ENegative : bool
{
	Negative = false,
	Positive = true
};

// 같은 프레임에 들어온 입력을 처리하는 순서 : ModeTransition -> ModifierTransition -> NormalAction (숫자가 작을수록 먼저)
// 엔진은 입력의 게임 의미(조준 · 발사 등)를 모르므로, 매핑을 만드는 쪽이 IA 마다 그룹을 정함
//  - ModeTransition     : 입력 모드가 바뀌는 입력 (메뉴 열기 · 닫기, 게임 시작 · 재시작 등)
//  - ModifierTransition : 다른 입력의 의미를 바꾸는 입력 (조준 진입 · 해제 등)
//  - NormalAction       : 그 밖의 일반 입력 (이동 · 발사 등)
enum class EInputProcessGroup
{
	ModeTransition,
	ModifierTransition,
	NormalAction
};

// IMC 의 하위 IMC 처리 방식
//  - Overlay   : 이 IMC 에 매핑된 입력만 먼저 처리하고, 매핑이 없는 입력은 하위 IMC 로 넘김
//  - Exclusive : 이 IMC 보다 우선순위가 낮은 IMC 로는 어떤 입력도 넘기지 않음 (이 IMC 에 매핑이 없는 입력도 차단)
enum class EInputContextPolicy
{
	Overlay,
	Exclusive
};

struct FModifyInfo
{
	ESwizzle Swizzle = ESwizzle::XYZ;
	ENegative bIsPositive = ENegative::Positive;
	EInputProcessGroup Group = EInputProcessGroup::NormalAction;
};

typedef unsigned short USHORT;

class FPInputMappingContext
{
public:
	// 같은 Key 가 이미 있으면 기존 매핑을 유지함 (한 IMC 안에서 Key 하나 = IA 하나)
	void AddMappingKey(const std::string& IAName, USHORT VKey, FModifyInfo MappingInfo);
	void RemoveMappingKey(USHORT VKey);
	void ClearMappingKeys();
	bool HasMappingKey(USHORT VKey) const;
	bool SearchMappingInfo(USHORT VKey, std::string& IAName, FModifyInfo& OutMappingInfo) const;
	bool GetMappedKeys(const std::string& IAName, std::set<USHORT>& MappedKeys);

	// 매핑의 Negative / Swizzle 을 입력값에 적용 (InputSystem 이 IA 를 실행하기 직전에 사용)
	static FInputValue ApplyModify(FInputValue Value, const FModifyInfo& Info);

private:
	std::unordered_map<USHORT/*Key*/, std::pair<std::string, FModifyInfo>> MappingKeys;
};

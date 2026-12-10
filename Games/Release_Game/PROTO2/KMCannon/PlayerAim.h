#pragma once

//발사 모드 : 오른Shift + T 로 순환 (기획 : xRef/xRefDesign/PROTO2_포발사_기획.md)
enum class EFireMode
{
	Look,		//기본 : 바라보는 방향 무조건 발사 (포구 방향 + 중력)
	Target,		//타겟 (수동 조준) : 빨간 타겟까지 포물선
	AutoTarget,	//타겟자동 : 적 위치 + 속도 × 비행시간 + 보정
	Screen,		//화면 중심 : 직선 (없으면 포트리스 방식)
	COUNT
};

//플레이어 조준 입력 : 발사 모드 (지금은 모드만. 타겟 · 조준 상태는 다음 단계)
class PlayerAim
{
public:
	void Update();						//Ship::Tick 에서 매 프레임 : 오른Shift + T 순환
	EFireMode GetMode() const;			//Q 를 누르는 동안은 Screen
	static const wchar_t* GetModeName(EFireMode Mode);	//UI 표시용

private:
	EFireMode Mode = EFireMode::Look;	//오른Shift + T 로 고른 모드
	bool bCycleHeld = false;			//이전 프레임에 오른Shift + T 가 눌려 있었나 (누른 순간 한 번만 바꾸기)
};

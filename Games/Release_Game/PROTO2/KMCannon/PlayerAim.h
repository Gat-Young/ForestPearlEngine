#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class Ship;
class ShipModel;
class FPStaticMeshComponent;
class FPSceneComponent;
class FPMaterialInterface;

//발사 모드: 기본값은 혼합, Tab 을 누르는 동안은 화면 중심 조준
enum class EFireMode
{
	Mixed,		//혼합 (처음 모드) : Space = 보는 쪽 포를 뱃머리부터 하나씩 (순차, SequenceFire), 왼Shift 누른 채 Space = 타겟 구슬로
	Look,		//기본 : 바라보는 방향 무조건 발사 (포구 방향 + 중력)
	Target,		//타겟 (수동 조준) : 타겟 구슬까지 포물선
	AutoTarget,	//타겟자동 : 적 위치 + 속도 × 비행시간 + 보정
	Screen,		//화면 중심 : 직선 (없으면 포트리스 방식)
	COUNT
};

//플레이어 조준 입력 : 발사 모드 + 타겟 구슬 4개 (흰색, 적 배와 겹치면 빨강, 항상 맨 앞) (Ship 이 하나 가짐)
//  타겟 = Ship 자식 컴포넌트지만 배 회전은 안 따라감 : 위치 = 배 위치 + 월드 축 오프셋 (매 프레임 다시 넣음)
//  왼Shift 누르는 동안 = 조준 상태 : 카메라 쪽 타겟만 보이고 (처음 위치 = 보는 쪽 적 가운데 · 같은 적이면 지난 자리 · 적 없으면 사거리 끝) 왼Shift + WASD 로 이동 (Ship 은 배 이동 · 카메라 회전을 막음)
//  왼Shift + F = 보는 쪽 적 뱃머리로 옮기기
class PlayerAim
{
public:
	void Init(Ship* InOwner, FPSceneComponent* Root);	//Ship::Initialize : 타겟 구슬 4개를 Root 자식으로 만들기
	void Update(float dTime, const FPVector3& CamPos, const FPVector3& CamForward);	//Ship::Tick 에서 매 프레임
	EFireMode GetMode() const;			//Tab 을 누르는 동안은 Screen
	bool IsAiming() const { return bAiming; }	//조준 상태 (타겟 · 혼합 모드 + 왼Shift)
	bool FiresAtTarget() const;			//지금 Space 가 타겟 구슬로 쏘나 (타겟 모드, 또는 혼합 모드 + 조준 중)
	FPVector3 GetTarget() const;		//지금 고른 타겟의 월드 위치
	static const wchar_t* GetModeName(EFireMode Mode);	//UI 표시용

private:
	static const int TARGET_COUNT = 4;	//앞 · 뒤 · 왼쪽 · 오른쪽

	ShipModel* FindLookEnemy(const FPVector3& CamForward) const;	//카메라 앞 ±30° 안 가장 가까운 적 (없으면 nullptr)
	bool FindEnemyBow(const FPVector3& CamForward, FPVector3& OutOffset);	//보는 쪽 적 배의 뱃머리 (배 피벗 기준 오프셋)
	void PlaceOnAimStart(const FPVector3& CamForward);	//왼Shift 누른 순간 고른 타겟의 처음 위치
	int  PickByCamera(const FPVector3& CamForward) const;	//카메라가 보는 쪽에 가장 가까운 타겟
	void UpdateArc(bool bShow, const std::vector<ShipModel*>& Enemies);	//포물선 점선 : 배 피벗 → 고른 타겟. 적 배 상자 안 점은 진하게
	void Place(FPStaticMeshComponent* Mesh, const FPVector3& World, float Size);	//월드 위치 · 크기로 놓기 (배 회전 안 따라감)
	void CollectEnemies(std::vector<ShipModel*>& Out) const;	//보이는 적 배 전부
	bool IsOnEnemy(const FPVector3& World, float Radius, const std::vector<ShipModel*>& Enemies) const;	//구슬이 적 배 상자와 겹치나 (위에서 본 겹침)
	void SetMarkColor(int Index, int Color);	//MARK_COLORS 의 몇 번째 색 (바뀔 때만 머티리얼에 넣음)

	Ship* Owner = nullptr;
	FPStaticMeshComponent* Marks[TARGET_COUNT] = {};
	static const int ARC_DOTS = 30;		//포물선 점 개수
	FPStaticMeshComponent* ArcDots[ARC_DOTS] = {};
	FPMaterialInterface* ArcLight = nullptr;	//보통 점 (AimMarkMaterial, 점 전부가 같이 씀)
	FPMaterialInterface* ArcDark = nullptr;		//적 배 상자 안 점 (진하게)
	FPMaterialInterface* Mats[TARGET_COUNT] = {};	//구슬마다 따로 만든 AimMarkMaterial
	int MarkColor[TARGET_COUNT] = { -1, -1, -1, -1 };	//지금 넣어 둔 색 번호 (-1 = 아직 안 넣음)
	FPVector3 Offsets[TARGET_COUNT];	//배 피벗 → 타겟 (월드 축, 수평). 놓았던 위치를 기억 = "이전 위치"
	int Active = 0;						//지금 고른 타겟 (조준 중엔 고정, 아니면 카메라 쪽)

	EFireMode Mode = EFireMode::Mixed;	//기본 발포 모드. Tab 을 누르는 동안은 화면 중심 조준
	bool bCycleHeld = false;			//발사 모드 순환 키를 할당했을 때 누른 순간을 구분
	bool bAiming = false;
	ShipModel* LastEnemy = nullptr;		//지난번 조준한 적 (같은 적이면 그 자리 다시)
	FPVector3 LastEnemyOffset;			//그 적 위치 → 구슬 (월드 축, 수평)
	bool bSnapHeld = false;				//이전 프레임에 왼Shift + F 가 눌려 있었나 (누른 순간 한 번만 적 뱃머리로)
};

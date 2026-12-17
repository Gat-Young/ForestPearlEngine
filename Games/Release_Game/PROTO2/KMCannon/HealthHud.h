#pragma once
#include <vector>

class FPWorld;
class KMGameMode;
class FPCanvasPanel;
class EnemyShip;
class PlayerHealthBarWidget;
class EnemyHealthBarWidget;

//체력 바 HUD (고정 위치 · 크기는 2560×1440 기준 비율)
//  플레이어 : 게임을 시작한 뒤 (LobbyToSail ~ Battle) 화면 왼쪽 아래
//  적       : 그 적이 전투 상태 (Chase · OrbitAttack · KeepDistance) 인 동안만 화면 위 가운데에 Actor 이름 + 체력. 전투를 벗어나면 (복귀 · 순찰 · AI 꺼짐) 사라짐
//             전투 중인 적이 여럿이면 위에서부터 아래로 쌓음
//  UI 가 멤버로 들고 Initialize · Tick · SetHidden 에서 부름 (PhaseImageHud 와 같은 방식)
class HealthHud
{
public:
	~HealthHud();
	void Initialize();
	float Tick(FPWorld* World, const std::vector<EnemyShip*>& Enemies, float EnemyTop);
	void SetHidden(bool bHide);	//UI 전체 끄기 : Canvas 등록 해제 (안 그림)

private:
	struct EnemyBar
	{
		EnemyShip* Ship = nullptr;
		EnemyHealthBarWidget* Bar = nullptr;
	};

	FPCanvasPanel* Canvas = nullptr;
	PlayerHealthBarWidget* PlayerBar = nullptr;
	std::vector<EnemyBar> EnemyBars;	//레벨의 적마다 하나 (적이 생기거나 사라지면 다시 만듦)

	void SyncEnemyBars(const std::vector<EnemyShip*>& Enemies, const KMGameMode* Mode);
	void ClearEnemyBars();
};

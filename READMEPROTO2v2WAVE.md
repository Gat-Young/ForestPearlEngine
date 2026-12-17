# PROTO2 선박 부력과 병합 참고

플레이어 선박과 적 선박은 같은 부력 계산을 사용한다. 선수와 선미 좌우에서 수면 높이를 읽어 배 전체를 위아래로 움직이고, 입력 롤·피치와 파도에 의한 기울기를 합성해 선박 모델에 프레임당 한 번 적용한다.

## 같은 파일을 양쪽 브랜치에서 수정했을 때

아래 경로는 `Games/Release_Game/PROTO2/` 기준이다. 병합할 때에는 각 브랜치의 입력·이동 로직을 보존하고 다음 연결 코드를 해당 위치에 한 번씩 둔다.

### Ship.h · Ship.cpp

```cpp
// Ship.h
#include "KMCannon/ShipBuoyancy.h"
// Ship 클래스 멤버
ShipBuoyancy Buoyancy{this};

// Ship.cpp — BeginPlay()
Buoyancy.BindOcean();

// Tick() — 입력 롤·피치와 이동을 갱신한 뒤
Buoyancy.UpdatePose(Model, *RootComponent, ShipRoll, ShipPitch);

// ResetToStart() — 시작 상태로 복귀할 때
Buoyancy.ResetMotion();
```

**회전 중복 적용에 주의한다.** `UpdateRoll()`은 `ShipRoll`과 `ShipPitch`를 계산한다. 이전 브랜치의 `Model->SetRoll(ShipRoll, ShipPitch)` 호출을 이 함수에 복원하면 같은 프레임에서 모델 자세를 두 번 쓴다. 최종 회전은 `UpdatePose()`에 맡긴다.

### KMCannon/ShipModel.h · ShipModel.cpp

```cpp
// ShipModel.h
#include "ForestPearlEngine/FPBuoyancyComponent.h"

// ShipModel::Variant의 멤버 — 모델별로 보관
FPBuoyancyHull Hull{};
bool HasBuoyancyPoints = false;

// ShipModel의 protected 함수
void LoadBuoyancyPoints();

// ShipModel의 public 함수
const FPBuoyancyPoints* GetBuoyancyPoints() const;
const FPBuoyancyHull* GetBuoyancyHull() const;
FPVector3 GetBuoyancyPivot() const;
FPQuaternion GetSteeringRoll(float Degrees) const;
void ApplyBuoyancyTilt(float Roll, float Pitch, const FPQuaternion& WaveTilt);
```

`ShipModel.cpp`의 `SelectVariant()`에서 `Current`를 새 모델 인덱스로 바꾼 뒤 아래 조건을 유지한다. 모델이 배에 부착된 상태에서 부력점을 만들고, 같은 모델을 다시 선택하면 저장해 둔 선체 데이터를 사용한다.

```cpp
if (!Cur().HasBuoyancyPoints && RootComponent->GetAttachmentRoot() != RootComponent)
    LoadBuoyancyPoints();
```

### KMCannon/EnemyShip.h · EnemyShip.cpp

```cpp
// EnemyShip.h
#include "ShipBuoyancy.h"
// EnemyShip 클래스 멤버
ShipBuoyancy Buoyancy{this};

// EnemyShip.cpp — BeginPlay()
Buoyancy.BindOcean();

// Tick() — SetSailingLocation(Pos) 호출 뒤
Buoyancy.UpdatePose(Model, *Root, 0.0f, 0.0f);
```

마지막 두 인자는 입력 롤과 피치다. 적 선박은 둘 다 0으로 전달해도 파도에 의한 기울기와 높이 변화가 적용된다.

## 세 부력점으로 배가 움직이는 원리

1. **잠긴 깊이** — 모델 경계 상자의 바닥에서 선수·좌현 뒤·우현 뒤 세 점을 잡는다. 각 점에서 `수면 높이 − 점의 월드 높이`를 구한다. 물 밖에 있는 점의 부력은 0이다.
2. **상하 운동** — 잠긴 점마다 깊이에 비례하는 힘을 계산하고, 점과 수면의 상대 수직 속도로 감쇠를 적용한다. 세 힘의 합에서 배의 무게를 빼 수직 속도와 높이를 갱신한다.
3. **피치와 롤** — 무게중심에서 각 점까지의 거리와 방향이 힘의 회전 효과를 결정한다. 선수 아래의 파도가 먼저 올라오면 선수 쪽에 큰 힘이 생겨 뱃머리가 들린다. CPU는 토크를 관성으로 나눠 각속도를 갱신하고, 각속도로 각도를 갱신한다.
4. **화면에 반영** — 물리는 1/120초 간격으로 계산한다. 프레임마다 배 루트에는 높이 변화를, 모델에는 조향 롤·전진 피치·파도를 합성한 최종 회전을 적용한다.

## FPBuoyancyComponent

`FPBuoyancyComponent`는 배 한 척의 수직 속도와 기울기를 기억하는 엔진 컴포넌트다. 매 프레임 선체와 수면을 받아 **배 루트를 얼마나 위아래로 옮길지**, **모델을 얼마나 기울일지** 계산한다. 게임 쪽 `ShipBuoyancy::UpdatePose()`가 결과를 루트와 모델에 적용한다. [헤더](ForestPearlEngine/Engine/ForestPearlEngine/FPBuoyancyComponent.h) · [계산 구현](ForestPearlEngine/Engine/ForestPearlEngine/FPBuoyancyComponent.cpp) · [게임 쪽 적용 코드](ForestPearlEngine/Games/Release_Game/PROTO2/KMCannon/ShipModelBuoyancy.cpp)




### 호출과 반환값

| 함수 | 호출 시점과 역할 |
|---|---|
| `SetOcean(Source)` | 게임 시작 시 `BindOcean()`이 찾아낸 Ocean 컴포넌트를 연결한다. 이후 세 점의 수면 높이를 이 Ocean에서 구한다. |
| `Solve(Hull, Pivot, SteeringRoll, Seconds, DeltaTime, WaveTilt, HeightChange)` | 매 프레임 현재 선체, 배 기준 모델 피벗, 조향 롤을 받는다. 전체 경과 시간은 파도 위치 계산에, 이번 프레임의 경과 시간은 물리 스텝 수 결정에 쓴다. |
| `ResetMotion()` | 시작 위치로 돌아가거나 선체가 바뀔 때 누적 시간, 수직 속도, 기울기, 각속도, 이전 조향 상태를 초기화한다. 연결한 Ocean은 유지한다. |

`Solve()`가 돌려주는 `HeightChange`는 이번 프레임의 **월드 Y 이동량**이다. 예를 들어 `-0.03`이면 현재 위치에서 3cm 내린다. `WaveTilt`는 전체 기울기에서 조향 롤을 분리한 **회전값(쿼터니언)**이다. 호출부는 여기에 입력 롤·피치를 합쳐 최종 자세를 한 번 적용한다.




### 물리 스텝 안에서 일어나는 일

| 단계 | 계산에 쓰는 값과 의미 |
|---|---|
| 질량과 관성 | 조정 전 삼각형 넓이 `BaseArea`로 `Mass = 물 밀도 × BaseArea × ReferenceDraft`를 구한다. 선체 길이·폭과 `InertiaScale`로 피치·롤 관성을 각각 구한다. |
| 점별 수면 높이 | `WaterSurface::HeightAt()`은 파도가 수평으로 밀려난 거리까지 보정해 부력점 바로 아래의 높이를 구한다. `Depth = 수면 높이 − 점의 높이`가 양수인 점만 힘을 받는다. |
| 위로 받치는 힘 | `Stiffness = 물 밀도 × 중력 × 현재 삼각형의 수평 투영 면적 / 3`이다. 각 점의 기본 부력은 `Stiffness × Depth`다. 여기에 물과 점의 상대 수직 속도에 따른 감쇠를 적용하고, 최종 힘 `Lift`의 최솟값을 0으로 둔다. |
| 이동과 회전 | `ForceY`는 세 점의 부력 합에서 무게를 뺀 값이다. 각 점에 대해 ‘무게중심에서 그 점까지의 벡터 × 위쪽 힘’의 외적을 더하면 `Torque`가 된다. 힘은 수직 속도를, 토크는 각속도를 바꾸고, 이 속도들을 누적해 높이와 기울기를 갱신한다. 각도 한계에서는 더 바깥으로 도는 각속도도 0으로 만든다. |

중력은 `9.81 m/s²`, 물 밀도는 `1025 kg/m³`, 감쇠비는 `0.8`이다. `Remainder`에는 아직 계산하지 않은 시간이 쌓인다. 예를 들어 60 FPS에서 한 프레임이 정확히 1/60초라면 1/120초짜리 스텝을 두 번 진행한다. 중단점이나 지연 직후 과도하게 따라잡지 않도록 한 프레임에서 누적하는 시간은 최대 0.25초다.




### 배가 수면에 반응하지 않을 때

`Solve()`는 선체가 없거나 Ocean이 연결·활성화되지 않았을 때, 수면 좌표를 역산할 수 없을 때, 원래 삼각형 면적이 너무 작거나 `ReferenceDraft <= 0`일 때 운동 상태를 초기화하고 `false`를 반환한다. 이때 출력은 높이 변화 0과 회전 변화 없음이다. 반면 정상 입력에서 세 점이 모두 수면 위라면 계산은 계속 진행된다. 세 점의 부력은 0이고 중력이 배를 아래로 가속한다.




## 선박별 조정값

부력 설정은 JSON이 아니라 각 모델 클래스(`KMCannon/ShipModel_<Id>.cpp`)의 `Build()`에서 `T.Buoyancy.*`로 직접 적는다(`FShipBuoyancy`, `ShipModel.h`). 값을 바꾸면 다시 빌드해야 한다. 아래 표의 설정 이름은 `T.Buoyancy`의 멤버 이름과 같다(점 오프셋은 `FrontOffset`·`BackLeftOffset`·`BackRightOffset`의 `x`=OffsetX, `y`=OffsetZ, 무게중심은 `bCustomCenterOfMass = true`일 때만 `CenterOfMass`를 쓴다).

| 설정 | 조정되는 동작 |
|---|---|
| `ReferenceDraft` | 배 바닥의 부력점이 잔잔한 물에서 몇 m 잠길지를 기준으로 배의 질량을 추정한다. 예를 들어 기본 배치에서 0.5는 약 50cm의 잠김에 해당한다. |
| `PointScale` | 세 점의 중심에서 앞뒤·좌우 간격을 확대하거나 축소하는 비율. 부력의 세기와 회전 반응에 모두 영향 |
| `Front`, `BackLeft`, `BackRight` | 각 점의 `OffsetX`, `OffsetZ`로 힘이 작용하는 위치 조정 |
| `CenterOfMass` | 배의 무게가 한 점에 모였다고 보는 위치. 배 기준 좌표 [X, Y, Z]로 지정한다. 각 부력점이 이 점에서 얼마나 떨어졌는지에 따라 배를 기울이는 힘이 달라진다. |
| `InertiaScale` | 순서대로 피치·롤 관성 배율. 값이 클수록 같은 토크에서 각속도가 천천히 변함 |
| `MaxPitchDegrees`, `MaxRollDegrees` | 피치·롤의 최대 기울기(도) |

**흘수**는 배가 떠 있을 때 수면에서 선체 바닥까지 잰 수직 거리다. 같은 배에 짐을 더 실으면 배가 더 깊이 잠겨 흘수가 커진다. 이 코드에서는 세 부력점이 선체 바닥을 대표한다.

**무게중심 예시** · 무거운 짐을 선수 쪽으로 옮기면 배 전체의 무게는 그대로지만 무게중심은 앞으로 이동한다. 코드에서 `CenterOfMass`를 바꾸는 것도 이와 같다. `null`이면 원래 세 부력점의 평균 위치에서 위로 `ReferenceDraft / 2`만큼 올린 지점을 사용한다.

**PointScale을 2로 바꾸면** 삼각형의 밑변과 높이가 각각 2배가 되어 면적은 4배가 된다. 예를 들어 밑변 4m, 높이 6m인 삼각형의 면적은 12m²이고, 8m × 12m로 벌리면 48m²다. 이 설정은 같은 배의 부력점 배치를 조정한다. 코드는 질량을 계산할 때 원래 면적 12m²를 계속 쓰고, 각 점의 부력을 계산할 때는 벌어진 면적 48m²를 쓴다.

따라서 평수면·수평 자세·점별 오프셋 0에서 `ReferenceDraft = 0.5`라면, 예상 평형 잠김 깊이는 `PointScale = 1`일 때 50cm, `PointScale = 2`일 때 약 12.5cm다. 질량까지 넓어진 면적으로 계산하는 설계라면 같은 기준 흘수에서 추정 질량도 4배가 된다.




## 병합 후 확인

- `Debug | x64`로 빌드한다. 게임 프로젝트에 `KMCannon/ShipBuoyancy.cpp`가 컴파일 대상으로 포함돼 있어야 한다.
- 부력 설정을 바꿨다면 게임을 재시작하고 `AOcean`을 활성화한다. 기본 수면 모드에서는 **F11**로 Ocean을 켜고, 잔잔한 수면에서 흘수를 비교할 때는 **F10**으로 파도를 평평하게 할 수 있다.
- **W와 A/D**를 함께 눌러 전진 피치와 조향 롤이 모두 보이는지 확인한다. 파도를 켰을 때는 적 선박도 입력 없이 수면을 따라 움직여야 한다.

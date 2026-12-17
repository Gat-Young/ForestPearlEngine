# PROTO2 | 바다 파도 조정 가이드

대상: 콘텐츠 제작자 · AOcean · OceanMaterial JSON

바다의 파도·범프 스크롤·진폭 변화는 코드가 아니라 **OceanMaterial JSON**에서 조정한다. 값을 바꾸면 PROTO2를 다시 빌드할 필요 없이 다시 실행만 하면 된다.

## 빠르게 시작하기

1. `Games/Release_Game/PROTO2/Assets/Material/Ocean/`의 JSON을 연다. 파일 하나가 바다 상태 하나다.

   | 파일 | 상태 |
   |---|---|
   | `RoughOceanMaterial.json` | Rough (시작 상태) |
   | `MediumOceanMaterial.json` | Medium |
   | `CalmOceanMaterial.json` | Calm |
   | `FlatOceanMaterial.json` | 파도 변위 · 범프 스크롤이 없는 평평한 수면 (F10) |

2. PROTO2를 다시 실행한다. 오른쪽 Shift + U로 Rough → Medium → Calm → Rough를 순환한다. F10은 Wave 변위를 끈 `FlatOceanMaterial`로 전환하고 다시 누르면 현재 상태로 돌아온다.
3. 한 번에 한 값만 바꾸고 같은 카메라에서 본다. 뱃전 옆에서는 높이와 배의 움직임을, 먼 곳에서는 마루 간격과 반복 무늬를 확인하기 쉽다.

각 JSON의 `Material` 항목(셰이더 · 색 · 텍스처)은 네 파일이 같다. 시작할 때 `RoughOceanMaterial`로 만든 공용 수면 Material 하나를 모든 곳이 함께 쓰고, 상태를 바꾸면 그 Material에 다른 JSON의 `OceanMaterial` 값만 적용한다. 따라서 **`Material` 항목을 바꿔도 시작 후에는 `RoughOceanMaterial.json`의 값만 쓰인다.** 색이나 NormalStrength는 네 파일을 모두 같게 고친다.

## 원하는 화면에서 출발하기

- 바다 전체를 잔잔하게 → 해당 JSON의 모든 Wave `Amplitude`를 같은 비율로 낮춘다.
- 큰 너울을 넓게 → Wave2의 `Wavelength`를 키운다.
- 특정 방향의 파도만 약하게 → 해당 Wave의 `Amplitude`를 낮춘다. 0이면 그 성분이 꺼진다.
- 거친 구간이 너무 자주 변함 → `WaveVariation`의 `MinChangeInterval` / `MaxChangeInterval`을 늘린다.
- 긴 마루가 끊기게 → 아래 ‘공간 노이즈’의 across을 조정한다.
- 수면 윤곽은 좋고 반사만 자글거림 → 아래 ‘표면 잔물결’의 NormalStrength부터 낮춘다.

## 1. 파도 하나 조정하기 | `OceanMaterial.Waves`

`Waves` 배열의 원소 하나가 최종 수면에 더해지는 파도 하나다(최대 8개). 아래는 `RoughOceanMaterial.json`의 값이다. Medium · Calm은 같은 Wave에 높이 · 파장 · 가파름 배율을 **미리 곱한 최종 값**이 들어 있다(2절).

| 슬롯 | Direction (dx, dz) | Amplitude (m) | Wavelength (m) | Steepness | Phase (노이즈 좌표) |
|---|---|---:|---:|---:|---:|
| 0 | 1.0, 0.2 | 0.20 | 50 | 0.40 | 2.0 |
| 1 | 0.1, -1.0 | 0.20 | 50 | 0.20 | 4.0 |
| 2 | 0.0, 0.1 | 0.30 | 45 | 0.10 | 2.0 |
| 3 | 0.9135, 0.4067 | 0.15 | 20 | 0.18 | 5.4 |
| 4 | 0.9877, -0.1564 | 0.10 | 12 | 0.15 | 2.6 |
| 5 | 0.9945, -0.1045 | 0.12 | 25 | 0.12 | 4.5 |

- `Direction` 수평면에서 마루가 전진하는 방향. (1, 0)은 +X, (0, 1)은 +Z다. 길이는 정규화되므로 (0, 0.1)과 (0, 1)의 속력은 같다. **(0, 0)은 로드할 때 거부된다.**
- `Amplitude`는 한 성분이 만들 수 있는 최대 높이 편차(m)다. 0 이상이어야 한다. 실제 높이는 위치별 노이즈와 현재 진폭에 따라 달라진다.
- `Wavelength`는 굴곡의 공간 크기(m)다. 0보다 커야 한다. 키우면 봉우리와 골이 넓어지고 이동 속력도 커진다.
- `Steepness`는 0~1에서 높이 곡선의 모양을 바꾼다. 키우면 중간 높이가 올라가고 높은 부분이 넓어진다. 정점은 수직으로만 움직인다.
- `Phase`는 시작할 노이즈 위치다. 1을 더하면 진행축으로 한 격자, 옆 축으로 반 격자 옮겨 샘플링한다.
- Wave 개수는 `Waves` 배열의 길이다. 늘릴 때는 새 원소의 방향과 파장도 채운다.

## 2. 바다 상태 전체 조정하기 | 상태별 JSON

상태(Rough · Medium · Calm)는 같은 Wave 6개에 아래 배율을 곱해 계산한 값을 각 JSON에 적어 둔 것이다. 배율은 더 이상 코드에서 곱하지 않으므로, 상태 전체를 바꾸려면 해당 JSON의 값을 직접 고친다.

| 상태 | 높이 배율 | 파장 배율 | 가파름 배율 | ScrollSpeedU / ScrollSpeedV | 목표 진폭 배율 (Min ~ Max) |
|---|---:|---:|---:|---|---|
| Rough | 1.00 | 1.00 | 1.00 | 0.030 / 0.020 | 3.20 ~ 5.20 |
| Medium | 0.80 | 1.25 | 0.80 | 0.040 / 0.025 | 0.85 ~ 1.80 |
| Calm | 0.18 | 1.40 | 0.40 | 0.015 / 0.010 | 0.90 ~ 1.10 |

예를 들어 Calm의 Wave2는 진폭 0.30 × 0.18 = 0.054m, 파장 45 × 1.40 = 63m로 `CalmOceanMaterial.json`에 적혀 있다.

## 3. 시간이 지나며 파도가 커졌다 작아지는 정도 | `OceanMaterial.WaveVariation`

`WaveIndices`에 적은 Wave(현재 2~5)는 각각 목표 진폭을 뽑고 매 프레임 조금씩 접근한다. 이 갱신은 `FPOceanComponent`가 Tick에서 `FPOceanMaterial::UpdateMaterial`을 호출해 프레임당 한 번 수행한다.
목표 = 그 Wave의 `Amplitude`(기준) × `MinAmplitudeScale ~ MaxAmplitudeScale` 사이의 무작위 배율
한 지점의 수면 높이는 각 성분의 현재 진폭에 모양을 보정한 노이즈 값을 곱한 뒤 모두 더해 구한다.

| 필드 | 의미 |
|---|---|
| `Enabled` | `false`면 진폭이 변하지 않는다 (`FlatOceanMaterial`). |
| `WaveIndices` | 진폭이 변하는 Wave의 슬롯. 범위를 넘거나 중복되면 로드할 때 거부된다. |
| `MinAmplitudeScale` / `MaxAmplitudeScale` | 무작위 목표 배율의 하한과 상한. Rough의 Wave2는 0.96~1.56m 중 목표를 뽑는다. 5.20을 2.00으로 낮추면 상한은 0.60m가 된다. |
| `MinChangeInterval` / `MaxChangeInterval` | 다음 목표를 뽑을 때까지 기다리는 시간(초) 범위. 8~15로 늘리면 한 목표를 더 오래 따라간다. |
| `TransitionTime` | 현재 진폭이 목표를 따라가는 시간 상수(초). 같은 목표를 이 시간 유지하면 차이의 약 63%를 좁힌다. 줄이면 변화에 빨리 반응한다. |
| `InitialIntervalStep` | `WaveIndices`의 i번째 Wave가 처음 목표를 고르기까지의 대기 시간 = 이 값 × i. 4.0이면 Wave2~5가 0 / 4 / 8 / 12초에 시작한다. |
| `RandomSeed` | 재실행해도 난수 순서가 같도록 하는 시드. |

시간 변화만 끄고 공간 효과를 비교하려면 `MinAmplitudeScale`과 `MaxAmplitudeScale`을 모두 1.0으로 둔다. Wave0~1은 `WaveIndices`에 없어 원래부터 변하지 않는다.

## 4. 진행 방향과 옆 방향의 굴곡 크기

[OceanWave.hlsli](Engine/ForestPearlEngine/Assets/ShaderResource/OceanWave.hlsli)의 `SampleOceanNoise()`가 2D 격자의 네 높이를 부드럽게 보간한다. 정점 셰이더와 배의 부력([FPOceanMath.cpp](Engine/ForestPearlEngine/FPOceanMath.cpp))은 같은 수면 좌표와 시간으로 같은 수식을 계산한다. **이 수식이나 상수를 바꾸면 두 곳을 함께 바꾼다.**

- 진행 방향 격자 간격은 `Wavelength / 2`, 옆 방향 간격은 `Wavelength`다. Rough의 Wave2(45m)는 각각 22.5m, 45m다. 실제 마루마다 높이와 간격은 다르다.
- 마루가 옆으로 길게 이어지면 `across = along * 0.5f`의 0.5를 높인다. 이 상수는 모든 슬롯에 적용된다.
- 방향, 파장, Phase가 같으면 같은 노이즈 지점을 샘플링한다. 두 성분이 비슷하게 보이면 한쪽의 방향이나 Phase를 바꿔 비교한다.
- 단일 성분을 보려면 시험할 Wave만 진폭을 남기고 다른 Wave의 진폭을 잠시 0으로 둔다. 같은 카메라에서 앞뒤·좌우의 높이 변화를 비교한 뒤 원래 값으로 복원한다.

## 5. 표면 잔물결과 메시 해상도

- `WaterBumpParameters[0].RepeatCount` — 값이 클수록 수면에 범프 텍스처가 촘촘히 반복된다(현재 Rough · Medium · Calm 모두 10, Flat은 1). 0보다 커야 한다.
- `ScrollSpeedU` / `ScrollSpeedV` — 표면 범프 무늬가 UV의 각 축으로 흐르는 속도다. 부호를 바꾸면 흐름 방향이 바뀐다. 배를 들어 올리는 큰 마루의 방향은 개별 Wave의 `Direction`으로 조절한다.
- `Material.NormalStrength` — 각 JSON의 `Material` 항목에 있는 표면 굴곡의 조명 강도다(현재 0.0015). 높이면 잔물결의 명암과 반사 변화가 강해진다. 위에서 설명했듯 네 파일을 모두 같게 고친다.
- Ocean Mesh는 [AOcean.cpp](Games/Release_Game/PROTO2/AOcean.cpp)의 `SetCells(500)`, `SetOceanPlaneSize(1000)` — 1000m 한 변을 500칸으로 나눠 정점 간격은 2m다. 파장이 짧은 성분(12m 등)은 진행 방향 격자(6m)가 메시 약 3칸이라 윤곽이 각져 보일 수 있다. 아주 짧은 파도는 범프로 표현하거나, 셀 수를 늘려 윤곽과 렌더링 비용을 함께 비교한다.

## 6. 값이 잘못됐을 때

JSON의 `OceanMaterial`이 아래 조건을 어기면 로드할 때 이유를 콘솔에 출력하고 그 Material을 등록하지 않는다(해당 상태로 전환하면 `등록되지 않은 OceanMaterial` 메시지가 나온다).

- `Waves` 1~8개, `WaterBumpParameters` 1~4개
- `Direction` 길이 2, (0, 0) 아님 · `Amplitude` ≥ 0 · `Wavelength` > 0 · `Steepness` 0~1 · 모든 값은 유한한 수
- `WaveVariation.Enabled`가 `true`일 때: `WaveIndices`가 비어 있지 않고 Wave 개수 미만이며 중복 없음, `0 ≤ Min ≤ Max`(진폭 배율 · 변경 간격), `TransitionTime` > 0, `InitialIntervalStep` ≥ 0

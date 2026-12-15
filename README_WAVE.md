# PROTO2 | 바다 파도 조정 가이드

대상: 콘텐츠 제작자 · SCH_DEV_WAVE · AOcean

## 빠르게 시작하기

1. [AOcean.cpp](Games/Release_Game/PROTO2/AOcean.cpp)를 연다. 바다 전체의 분위기는 GetWaveSettings(),
  특정 파도 하나의 모양은 SetBumpEnabled(true)가 실행하는 if (bEnabled) 블록에서 조정한다.
2. PROTO2를 빌드하고 다시 실행한다. 시작 화면은 AWater다. F11을 한 번 눌러 AOcean을 본다.
3. AOcean이 보일 때 오른쪽 Shift + U로 Rough → Medium → Calm → Rough를 순환한다.
  처음은 Rough다. F10은 AOcean의 파도 변위와 범프 스크롤을 평면 비교용으로 전환한다.
4. 한 번에 한 값만 바꾸고 같은 카메라에서 본다. 뱃전 옆에서는 높이와 배의 움직임을,
  먼 곳에서는 마루 간격과 반복 무늬를 확인하기 쉽다.

## 원하는 화면에서 출발하기

- 바다 전체를 잔잔하게 → 해당 프리셋의 AmplitudeScale을 낮춘다.
- 큰 너울을 넓게 → Wave2.Wavelength를 90 → 110m로 시험한다.
- 특정 방향의 파도만 약하게 → 해당 Wave의 Amplitude를 낮춘다. 0이면 그 성분이 꺼진다.
- 거친 구간이 너무 자주 변함 → Tick의 changeInterval 범위를 늘린다.
- 긴 마루가 끊기게 → 아래 ‘공간 노이즈’의 across을 조정한다.
- 수면 윤곽은 좋고 반사만 자글거림 → 아래 ‘표면 잔물결’의 NormalStrength부터 낮춘다.

## 1. 파도 하나 조정하기 | [AOcean.cpp](Games/Release_Game/PROTO2/AOcean.cpp) → SetBumpEnabled()


SetWave(슬롯, { dx, dz, Amplitude, Wavelength, Steepness, Phase }) 순서다.
각 줄은 최종 수면에 더해지는 파도 하나다. 아래는 프리셋과 노이즈를 곱하기 전 기본값이다.

| 슬롯 | dx | dz | Amplitude (m) | Wavelength (m) | Steepness | Phase (노이즈 좌표) |
|---|---:|---:|---:|---:|---:|---:|
| Wave0 | 1.0 | 0.2 | 0.00 | 60 | 0.40 | 2.0 |
| Wave1 | 0.1 | -1.0 | 0.50 | 60 | 0.20 | 4.0 |
| Wave2 | 0.0 | 0.1 | 0.30 | 90 | 0.10 | 2.0 |
| Wave3 | 0.9135 | 0.4067 | 0.27 | 40 | 0.18 | 5.4 |
| Wave4 | 0.9877 | -0.1564 | 0.15 | 25 | 0.15 | 2.6 |
| Wave5 | 0.9945 | -0.1045 | 0.19 | 50 | 0.12 | 4.5 |

- `dx, dz` 수평면에서 마루가 전진하는 방향. (1, 0)은 +X, (0, 1)은 +Z다.
  길이는 정규화되므로 (0, 0.1)과 (0, 1)의 속력은 같다. (0, 0)은 피한다.
- `Amplitude`는 한 성분이 만들 수 있는 최대 높이 편차(m)다. 실제 높이는 위치별 노이즈와 현재 CPU 진폭에 따라 달라진다.
- `Wavelength`는 굴곡의 공간 크기(m)다. 키우면 봉우리와 골이 넓어지고 이동 속력도 커진다. 이웃 봉우리의 간격은 위치에 따라 달라진다.
- `Steepness`는 0~1에서 높이 곡선의 모양을 바꾼다. 키우면 중간 높이가 올라가고 높은 부분이 넓어진다. 정점은 수직으로만 움직인다.
- `Phase`는 시작할 노이즈 위치다. 1을 더하면 진행축으로 한 격자, 옆 축으로 반 격자 옮겨 샘플링한다.
- `SetWaveCount` 현재 6개, 최대 8개(슬롯 0~7). 개수를 늘릴 때는 새 슬롯의 방향과 파장도
  채운다. Wave0은 등록되어 있지만 기본 진폭이 0이라 현재 보이는 성분은 5개다.

## 2. 바다 상태 전체 조정하기 | [AOcean.cpp](Games/Release_Game/PROTO2/AOcean.cpp) → GetWaveSettings()


프리셋 한 줄의 순서
  AmplitudeScale, WavelengthScale, SteepnessScale, ScrollU, ScrollV,
  MinVariation, MaxVariation

| 상태 | 높이 배율 | 파장 배율 | 가파름 배율 | ScrollU / ScrollV | 목표 진폭 배율 |
|---|---:|---:|---:|---|---|
| Rough | 1.00 | 1.00 | 1.00 | 0.060 / 0.040 | 0.70 ~ 5.20 |
| Medium | 0.80 | 1.25 | 0.80 | 0.040 / 0.025 | 0.85 ~ 1.80 |
| Calm | 0.18 | 1.40 | 0.40 | 0.015 / 0.010 | 0.90 ~ 1.10 |

앞의 세 배율은 모든 슬롯에 곱한다. 예를 들어 Calm의 Wave2는 진폭 0.30 × 0.18 =
0.054m, 파장 90 × 1.40 = 126m에서 시작한다. BumpRepeat 적용 상태는 5절 참고.

## 3. 시간이 지나며 파도가 커졌다 작아지는 정도 | [AOcean.cpp](Games/Release_Game/PROTO2/AOcean.cpp) → Tick()


Wave2~5는 CPU에서 각각 목표 진폭을 뽑고 매 프레임 조금씩 접근한다.
목표 = 슬롯 기본 Amplitude × 프리셋 AmplitudeScale × 무작위 목표 배율
한 지점의 수면 높이 변화는 각 성분의 현재 CPU 진폭에 모양을 보정한 노이즈 값을 곱한 뒤 모두 더해 구한다.

- MinVariation / MaxVariation은 무작위 목표 배율의 하한과 상한이다. Rough의 Wave2는
  0.21~1.56m 중 목표를 뽑는다. 5.20을 2.00으로 낮추면 상한은 0.60m가 된다.
- changeInterval(1.0f, 5.0f)은 다음 목표까지 1~5초를 기다린다는 뜻이다.
  8~15초로 늘리면 한 목표를 더 오래 따라간다.
- exp(-dt / 5.0f)의 5는 반응 시간(초)이다. 같은 목표를 5초 유지하면 차이의 약 63%를
  좁힌다. 이 값을 줄이면 변화에 빨리 반응한다.
- 4.0f × i는 Wave2~5의 첫 목표 선택을 0 / 4 / 8 / 12초로 분산한다.
  AOcean.h의 WaveRandom{42}는 재실행 시 난수 순서를 재현하는 시드다.
- 시간 변화만 끄고 공간 효과를 비교하려면 시험할 모드의 MinVariation과 MaxVariation을
  모두 1.0으로 둔다. Wave0~1은 원래부터 CPU 목표 보간 대상에서 빠져 있다.

## 4. 진행 방향과 옆 방향의 굴곡 크기

[OceanWave.hlsli](Engine/ForestPearlEngine/Assets/ShaderResource/OceanWave.hlsli)의 `SampleOceanNoise()`가 2D 격자의 네 높이를 부드럽게 보간한다. 정점 셰이더와 배의 부력은 같은 수면 로컬 좌표와 시간으로 이 함수를 호출한다.

- 진행 방향 격자 간격은 `Wavelength / 2`, 옆 방향 간격은 `Wavelength`다. Rough의 Wave2(90m)는 각각 45m, 90m다. 실제 마루마다 높이와 간격은 다르다.
- 마루가 옆으로 길게 이어지면 `across = along * 0.5f`의 0.5를 높인다. 예를 들어 1.0이면 옆 방향의 격자 간격도 45m가 된다. 이 상수는 모든 슬롯에 적용된다.
- 방향, 파장, Phase가 같으면 같은 노이즈 지점을 샘플링한다. 두 성분이 비슷하게 보이면 한쪽의 방향이나 Phase를 바꿔 비교한다.
- 단일 성분을 보려면 시험할 Wave만 진폭을 남기고 다른 슬롯의 진폭을 잠시 0으로 둔다. 같은 카메라에서 앞뒤·좌우의 높이 변화를 비교한 뒤 원래 값으로 복원한다.

## 5. 표면 잔물결과 메시 해상도


- BumpParam.RepeatCount — 값이 클수록 수면에 범프 텍스처가 촘촘히 반복된다.
  현재 SetBumpEnabled()에서 30을 직접 대입한다. 모드별 BumpRepeat 필드는 주석 처리되어 있다.
- ScrollU / ScrollV — 표면 범프 무늬가 UV의 각 축으로 흐르는 속도다. 부호를 바꾸면
  흐름 방향이 바뀐다. 배를 들어 올리는 큰 마루의 방향은 개별 Wave의 dx, dz로 조절한다.
- Material.NormalStrength — Assets/Material/BumpWaterMaterial.json에 있는 표면 굴곡의
  조명 강도다(현재 0.005). 높이면 잔물결의 명암과 반사 변화가 강해진다.
- SetCells(200), SetOceanPlaneSize(1000) — 현재 1000m 한 변을 200칸으로 나눠 정점
  간격은 5m다. 25m 성분의 진행 방향 격자(12.5m)는 메시 약 2.5칸이라 윤곽이 각져 보일 수 있다.
  아주 짧은 파도는 범프로 표현하거나, 셀 수를 늘려 윤곽과 렌더링 비용을 함께 비교한다.

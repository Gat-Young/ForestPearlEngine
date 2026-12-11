# PROTO2 | 바다 파도 조정 가이드

대상: 콘텐츠 제작자 · SCH_DEV_WAVE · AOcean

## 빠르게 시작하기

1. 이 파일 옆의 [AOcean.cpp](AOcean.cpp)를 연다. 바다 전체의 분위기는 GetWaveSettings(),
  특정 파도 하나의 모양은 SetBumpEnabled(true)가 실행하는 if (bEnabled) 블록에서 조정한다.
2. PROTO2를 빌드하고 다시 실행한다. 시작 화면은 AWater다. F11을 한 번 눌러 AOcean을 본다.
3. AOcean이 보일 때 오른쪽 Shift + U로 Rough → Medium → Calm → Rough를 순환한다.
  처음은 Rough다. F10은 AOcean의 파도 변위와 범프 스크롤을 평면 비교용으로 전환한다.
4. 한 번에 한 값만 바꾸고 같은 카메라에서 본다. 뱃전 옆에서는 높이와 배의 움직임을,
  먼 곳에서는 마루 간격과 반복 무늬를 확인하기 쉽다.

## 원하는 화면에서 출발하기

- 바다 전체를 잔잔하게 → 해당 프리셋의 AmplitudeScale을 낮춘다.
- 큰 너울을 넓게 → Wave2.Wavelength를 45 → 60m로 시험한다.
- 특정 방향의 파도만 약하게 → 해당 Wave의 Amplitude를 낮춘다. 0이면 그 성분이 꺼진다.
- 거친 구간이 너무 자주 변함 → Tick의 changeInterval 범위를 늘린다.
- 긴 마루가 끊기게 → 아래 ‘공간 노이즈’의 acrossScale을 조정한다.
- 수면 윤곽은 좋고 반사만 자글거림 → 아래 ‘표면 잔물결’의 NormalStrength부터 낮춘다.

## 1. 파도 하나 조정하기 | [AOcean.cpp](AOcean.cpp) → SetBumpEnabled()


SetWave(슬롯, { dx, dz, Amplitude, Wavelength, Steepness, Phase }) 순서다.
각 줄은 최종 수면에 더해지는 파도 하나다. 아래는 프리셋과 노이즈를 곱하기 전 기본값이다.

| 슬롯 | dx | dz | Amplitude (m) | Wavelength (m) | Steepness | Phase (rad) |
|---|---:|---:|---:|---:|---:|---:|
| Wave0 | 1.0 | 0.2 | 0.00 | 30 | 0.40 | 2.0 |
| Wave1 | 0.1 | -1.0 | 0.50 | 28 | 0.20 | 4.0 |
| Wave2 | 0.0 | 0.1 | 0.30 | 45 | 0.10 | 2.0 |
| Wave3 | 0.9135 | 0.4067 | 0.27 | 18 | 0.18 | 5.4 |
| Wave4 | 0.9877 | -0.1564 | 0.15 | 11 | 0.15 | 2.6 |
| Wave5 | 0.9945 | -0.1045 | 0.19 | 23 | 0.12 | 4.5 |

- `dx, dz` 수평면에서 마루가 전진하는 방향. (1, 0)은 +X, (0, 1)은 +Z다.
  길이는 정규화되므로 (0, 0.1)과 (0, 1)의 속력은 같다. (0, 0)은 피한다.
- `Amplitude` 평균 수면에서 마루까지의 기본 높이. 단일 파도의 마루~골 높이 차는
  약 2 × 진폭이다. 실제 화면에서는 위치별 노이즈와 다른 파도의 합성이 더해진다.
- `Wavelength` 이웃 마루 사이의 기본 거리. 늘리면 간격이 넓어지고 마루의 이동 속력도
  빨라진다. 다만 한 지점에 서서 보면 다음 마루가 도착하기까지는 더 오래 걸린다.
- `Steepness` 물 입자의 수평 이동 폭을 정한다. 수평 진폭은 Steepness × 현재 진폭이다.
  높이를 유지하며 마루를 더 뾰족하게 하려면 조금씩 올린다. 지나치면 면이 접힌다.
- `Phase` 시작 시 마루의 위치를 옮긴다. π(약 3.14)를 더하면 같은 위치의 마루와 골이
  서로 바뀐다. 이동 속력은 그대로다.
- `SetWaveCount` 현재 6개, 최대 8개(슬롯 0~7). 개수를 늘릴 때는 새 슬롯의 방향과 파장도
  채운다. Wave0은 등록되어 있지만 기본 진폭이 0이라 현재 보이는 성분은 5개다.

## 2. 바다 상태 전체 조정하기 | [AOcean.cpp](AOcean.cpp) → GetWaveSettings()


프리셋 한 줄의 순서
  AmplitudeScale, WavelengthScale, SteepnessScale, BumpRepeat, ScrollU, ScrollV,
  MinVariation, MaxVariation

| 상태 | 높이 배율 | 파장 배율 | 가파름 배율 | ScrollU / ScrollV | 목표 진폭 배율 |
|---|---:|---:|---:|---|---|
| Rough | 1.00 | 1.00 | 1.00 | 0.060 / 0.040 | 0.70 ~ 5.20 |
| Medium | 0.80 | 1.25 | 0.80 | 0.040 / 0.025 | 0.85 ~ 1.80 |
| Calm | 0.18 | 1.40 | 0.40 | 0.015 / 0.010 | 0.90 ~ 1.10 |

앞의 세 배율은 모든 슬롯에 곱한다. 예를 들어 Calm의 Wave2는 진폭 0.30 × 0.18 =
0.054m, 파장 45 × 1.40 = 63m에서 시작한다. BumpRepeat 적용 상태는 5절 참고.

## 3. 시간이 지나며 파도가 커졌다 작아지는 정도 | [AOcean.cpp](AOcean.cpp) → Tick()


Wave2~5는 CPU에서 각각 목표 진폭을 뽑고 매 프레임 조금씩 접근한다.
목표 = 슬롯 기본 Amplitude × 프리셋 AmplitudeScale × 무작위 목표 배율
한 지점의 최종 진폭 = 현재 CPU 진폭 × 그 지점의 공간 노이즈 배율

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

## 4. 마루가 휘고 중간에서 약해지는 정도 | 공간 노이즈 (고급)


파일: Engine/ForestPearlEngine/Assets/ShaderResource/OceanPhaseNoise.hlsli (저장소 루트 기준)
모든 슬롯에 적용되며 슬롯별로 다른 무늬를 쓴다. 셰이더와 CPU 부력이 함께 읽는 파일이므로
변경 후 엔진과 셰이더를 함께 빌드한다. 배 높이를 맞추기 위해 별도 텍스처를 편집할 필요는 없다.

- 마루가 휘는 간격 — SampleOceanPhaseNoise의 3.0 × wavelength가 위상 노이즈의
  공간 크기다. 3.0을 키우면 더 넓은 거리에서 완만하게 휜다. 위상 변화량은 최대 ±0.5rad다.
- 마루가 옆으로 이어지는 길이 — SampleOceanAmplitude의 acrossScale은 현재 1 / 파장이다.
  예를 들어 1 / (0.75 × 파장)으로 바꾸면 마루를 따라 약해지거나 강해지는 구간이 더 짧아진다.
- 강한 파도가 진행 방향으로 이어지는 거리 — alongScale은 1 / (2 × 파장)이다.
  분모의 2를 키우면 강한 구간과 약한 구간이 진행 방향으로 더 길어진다.
  이 강약 분포 자체도 마루 속력의 절반으로 이동한다.
- 약한 구간과 강한 구간의 대비 — result.Scale의 0.08은 최소 배율, 1.32는
  최소~최대의 차이다. 현재 한 성분은 그 순간 CPU 진폭의 8~140%로 표시된다.
  예: 최소 25%, 최대 140%를 원하면 0.25와 1.15를 쓴다. 이때 바로 아래 gain의
  1.32도 1.15로 맞춰야 반사광이 실제 굴곡을 따른다.

## 5. 표면 잔물결과 메시 해상도


- BumpParam.RepeatCount — 값이 클수록 수면에 범프 텍스처가 촘촘히 반복된다.
  현재 SetBumpEnabled()에서 30.0f를 직접 대입한다. 프리셋의 BumpRepeat 값
  (30 / 24 / 18)을 쓰려면 이 대입을 Settings.BumpRepeat로 바꾼다.
- ScrollU / ScrollV — 표면 범프 무늬가 UV의 각 축으로 흐르는 속도다. 부호를 바꾸면
  흐름 방향이 바뀐다. 배를 들어 올리는 큰 마루의 방향은 개별 Wave의 dx, dz로 조절한다.
- Material.NormalStrength — Assets/Material/BumpWaterMaterial.json에 있는 표면 굴곡의
  조명 강도다(현재 0.005). 높이면 잔물결의 명암과 반사 변화가 강해진다.
- SetCells(200), SetOceanPlaneSize(1000) — 현재 1000m 한 변을 200칸으로 나눠 정점
  간격은 5m다. 11m 파도는 한 파장에 약 2.2칸이라 윤곽이 각져 보일 수 있다.
  아주 짧은 파도는 범프로 표현하거나, 셀 수를 늘려 윤곽과 렌더링 비용을 함께 비교한다.

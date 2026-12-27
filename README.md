<div align="center">

# 🌲 ForestPearlEngine

**DirectX 11 기반 C++ 게임 엔진 — Actor / Component 프레임워크와 데이터 기반 레벨 구성**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![DirectX 11](https://img.shields.io/badge/DirectX-11-107C10?style=for-the-badge&logo=xbox&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio-2022%20(v143)-5C2D91?style=for-the-badge&logo=visualstudio&logoColor=white)

[개요](#-개요) ·
[폴더 구조](#-폴더-구조) ·
[아키텍처](#-아키텍처) ·
[메인 루프](#-엔진-메인-루프) ·
[렌더링](#-렌더링-구조) ·
[RenderPass](#render-pass) ·
[RenderList 재사용](#renderlist-재사용-zero-allocation-패턴) ·
[Light · Normal](#per-pixel-light--normal-line) ·
[Texture](#texture) ·
[Alpha Blend · BlendState](#alpha-blend--blendstate) ·
[Effect System](#effect-system-fpeffectsystem) ·
[상수 버퍼](#상수-버퍼) ·
[UI](#ui-시스템-widget) ·
[Audio](#-audio-시스템-fmod) ·
[입력](#-input-시스템) ·
[에셋](#-assets-구조) ·
[GameSetting](#gamesetting) ·
[Material](#material-json) ·
[Shader Reflection](#shader-reflection-동작-구조) ·
[JSON 레퍼런스](#json-에셋-레퍼런스-전체-예시) ·
[FBX 변환 도구](#fbx-변환-도구-fbxtostaticmeshjsontranslator) ·
[빌드](#-build-시스템) ·
[VS 설정](#visual-studio-설정) ·
[사용 가이드](#-콘텐츠-프로그래머-가이드) ·
[Demo](#-demo-프로젝트--tri_world) ·
[Demo (UI)](#-demo-프로젝트--demo_ui) ·
[Demo (Audio)](#-demo-프로젝트--demo_audio) ·
[Demo (PROTO2)](#-demo-프로젝트--proto2) ·
[Demo (Water Ship)](#-demo-프로젝트--demo_water_ship) ·
[Demo (Ocean)](#-demo-프로젝트--demo_water) ·
[Dev (TEST_PBR)](#-dev-테스트-프로젝트--test_pbr) ·
[Dev (TEST_DECAL)](#-dev-테스트-프로젝트--test_decal) ·
[Dev (CubeField)](#-dev-테스트-프로젝트--cubefield) ·
[Dev (Panokseon · TurtleShip · TextureCompression)](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression) ·
[Screen Space Decal](#screen-space-decal) ·
[알려진 문제](#-알려진-문제--소멸-처리)

</div>

---

## 📖 개요

**ForestPearlEngine**은 Win32 + DirectX 11 위에 직접 구현한 C++17 게임 엔진입니다.
엔진·게임·실행기를 서로 다른 프로젝트로 분리하고, 게임 코드는 엔진이 선언한 **5개의 Hook 함수**만 구현하면 실행 파일로 패키징됩니다.

| | 핵심 기능 | 설명 |
|:-:|---|---|
| 🧩 | **Actor / Component 프레임워크** | `FPObject → FPActor → FPPawn / FPAController / FPAGameMode`, 계층형 `FPSceneComponent` 트랜스폼 |
| 🎨 | **DX11 렌더러** | `Renderer`(프레임 흐름) + `RenderingDevice`(D3D11 래퍼) 2계층, **Render List → Render Pass(Mesh / Gizmo / Normal / UI)** 구조, 슬롯 규약이 있는 **상수 버퍼 바인딩**, `GameSetting.json` 기반 MSAA(스왑체인·깊이버퍼 SampleDesc), Priority 정렬, **Material `Details`(Opaque · Masked · Translucent) · `bIsSky`로 Mesh Pass를 Sky → Opaque → Masked → Translucent 4개 [서브 패스](#mesh-서브-패스)로 분리**, **Built-In RenderTarget에 그린 뒤 `Quad2DRenderPass`로 백버퍼에 합성(Letterbox)** |
| 💡 | **통합 Light (Directional · Point, Per-Pixel)** | 라이트 세기 배율 **`Strength`**(`SetStrength`, 기본 `1.0`)가 추가됨. `FPLightComponentBase` 계열이 Light Render List에 등록 → 메시마다 **최대 64개**를 하나의 `LIGHT` 상수 버퍼(`b2`, 9232 byte)로 묶어 **픽셀 셰이더** `PixelLight.hlsli`에 전달. VS는 노멀 · 위치를 View 공간으로 변환해 보간만 하고, Directional · Point 모두 PS에서 Lambert Diffuse + **Blinn-Phong Specular**(`SpecularBlinPhong.hlsli`) + Ambient를 픽셀 단위로 계산(거리 감쇠, Range Fade). `CalculateLight`가 `Diffuse` · `Specular` · `Emissive`를 **각각 `out` 매개변수로 반환**해 PS마다 직접 합성(`col = col × Diffuse × tex + Specular + Emissive`) — Specular를 **텍스처(Specular Map)로 변조**하는 `DwarfPixelShader`(`TexSpec`, `t1`)도 추가됨. 과거 정점 단위 계산 코드는 `VertexLight.hlsli`로 남아 있지만 비활성 상태. 라이트 색(`LightColor`) 지원. 토치 예제 `ATorchLight` |
| 🧵 | **Bump Mapping (Normal Map) · Tangent 생성** | FBX 로딩 시 `FPAssetManager::GenerateTangents`가 코너별 UV 면 탄젠트를 구해 **인접 삼각형끼리 각도 가중 평균 + Gram-Schmidt 직교화**로 부드럽게 섞은 뒤 5번째 정점 스트림(`TANGENT_VERTEX`, Input Slot 4)으로 추가. VS가 View 공간 Tangent/Normal(`T`/`N`)을 만들어 넘기면 `BumpMapping.hlsli::CalculateBumpNormal`이 TBN 행렬로 노멀 맵(`TexBumpMap`)을 View 공간 노멀로 바꿔 `CalculateLight`에 그대로 사용. `DwarfPixelShader` · 신규 `ToonLinkPixelShader`가 적용 |
| 🧪 | **[PBR (Metallic / Roughness)](#pbr-metallic--roughness)** | Blinn-Phong 경로(`PixelLight.hlsli`)와 **별개의** 물리 기반 셰이딩 경로. `PBR.hlsli::CalculatePBR`은 Lambert Diffuse + Cook-Torrance Specular(GGX D · Schlick-GGX G · UE 방식 Fresnel) + Directional · Point 라이트 + 노멀 맵 세기(`NormalStrength`) + CSM 그림자로 **직접광만** 계산하고, 간접광(아래 IBL · [Planar Reflection과 연동](#pbr-연동--planarreflectionhlsli--reflectionweight))은 `IBL.hlsli`의 `CalculatePBRIBL`과 `PlanarReflection.hlsli`의 `CalculatePBRPlanarReflection`이 따로 계산해 셰이더가 `ReflectionWeight`로 직접 `lerp`합니다(*파일까지 분리*, Planar Reflection의 Fresnel은 `FresnelBias`로 보정 가능). 엔진 기본 셰이더 `DefaultPBRPixelShader`(텍스처 없이 Material 상수만), DEMO_WATER_SHIP의 `FrigatePBRPixelShader`(Albedo · Normal 텍스처), TEST_PBR의 `TexturedPBRPixelShader`(Substance Painter 텍스처 5장)가 사용 |
| ☀️ | **[IBL (Image Based Lighting)](#ibl-image-based-lighting)** | `FPSkyLightComponent`의 SphereMap에서 **Irradiance Map(128×64) · Prefiltered Map(1024×512, Mip 6단계)** 을 GPU로 구워(새 `IBLBakeRenderPass`) PBR의 간접광으로 사용. **BRDF LUT(512×512, `RG16F`)** 는 부팅 때 한 번만 구움. PS `t124 ~ t127` · `s14` · `s15`를 엔진이 사용 |
| 🎯 | **[Screen Space Decal](#screen-space-decal)** *(신규)* | `FPDecalComponent`가 공용 Cube 1개(FBX 없음, Local -0.5~0.5)의 Transform만으로 투영 영역을 정의. `DecalRenderPass`가 **Scene Depth에서 World Position · Geometry Normal을 역산**해 Cube 내부인 Pixel만 PBR로 라이팅하고 Scene Color에 Alpha Blend — 기존 Mesh의 정점 · UV는 전혀 건드리지 않음. `LifeTime` · `FadeIn/Out` · 투영 각도 Fade 지원, `FPGameplayStatics::SpawnDecalAtLocation`으로 1회성 Decal도 생성 가능. Demo: **[TEST_DECAL](#-dev-테스트-프로젝트--test_decal)** |
| 🌊 | **[Ocean (Gerstner Wave)](#ocean-gerstner-wave)** | `FPOceanComponent`가 공용 격자 Mesh를 만들고 플레이어 중심 **3 x 3 Tile(9개) Pooling**으로 끝없는 바다를 구성하며(Tile은 WorldMatrix만 다른 GPU Instance, 공용 Frustum Culling으로 화면 밖 Tile 제외), VS가 World 기준 좌표로 **Gerstner Wave**(최대 8개)를 계산해 정점을 움직이고 분석적 접선으로 노멀을 구함. 전용 Render List(`FPOceanRenderProxyList`)와 `OceanRenderPass`로 Mesh · SceneCapture를 그린 뒤에 그리고, 셰이딩은 [PBR](#pbr-metallic--roughness) · IBL · [평면 반사](#pbr-연동--planarreflectionhlsli--reflectionweight) · CSM을 사용. 데모 **[DEMO_WATER](#-demo-프로젝트--demo_water)**(F1~F4로 환경맵 · Bump · 그림자를 토글, 지금은 솔루션에서 빠져 있어 실행하려면 프로젝트를 다시 추가하고 엔진 참조를 바꿔야 함). **[PROTO2](#-demo-프로젝트--proto2)** 의 `AOcean`도 같은 Ocean을 쓰며(수면 Wave 데이터는 `Assets/Material/Ocean/*.json`의 `OceanMaterial`), F10으로 평평하게 만듦 |
| ✨ | **[Effect System (FPEffectSystem)](#effect-system-fpeffectsystem)** *(신규)* | Actor / Component에 **종속되지 않는** Effect(빌보드 파티클) 전용 시스템. 게임이 `FPEffectSystem`을 상속해 풀 · 수명 · 시뮬레이션을 직접 구현하고, `FPEffectSystemManager`가 생성 · 소유 · `Update` · `Reset` · `Finalize`를 맡음. 렌더링은 **매 프레임 `CollectRenderData()`가 `FPEffectRenderList`에 값 복사본(`FPEffectRenderData`)을 제출 → `Renderer::EffectRenderPass`가 카메라 거리 뒤→앞으로 정렬한 뒤, 같은 Mesh/Material(`MeshBatchingKey`) 구간을 GPU Instancing(`DrawIndexedInstancedMeshRenderItem`)으로 묶어 그림** (영구 등록 방식의 Render Proxy List와 다름). 엔진 공용 `FXParticleVertex/PixelShader` · `DefaultFXMaterial` · `BS_FX_ALPHA` 추가, DEMO_WATER_SHIP의 대포 연기 · 섬광이 첫 사용처 |
| 🧊 | **[Mesh GPU Instancing](#mesh-gpu-instancing)** *(신규)* | 일반 Mesh(Opaque · Masked · Translucent · PreDepth · CustomDepth · Cascade Shadow · Planar Reflection · SceneCapture)도 Renderer가 **같은 Mesh · Shader · Material 상태(`MeshBatchingKey`)끼리 자동으로 묶어 `DrawIndexedInstanced` 한 번**으로 그립니다. Instance별 MVP · Material(PBR/PixelLight) · 사용자 정의 Parameter는 **StructuredBuffer**(`t120` · `t121` · `t119` · `t112 ~ t118`)로 올리고, **Instance가 1개여도 항상 `DrawIndexedInstanced`** 로 그립니다(`UseInstancing` · Shader Variant · 일반 Draw Fallback 없음). Shader Resource Layout을 Shader Asset이 한 번만 Reflection하고 Material은 Instance 데이터만 보관하며, Light · SkyLight · IBL은 Frame 공용 Resource로 한 번만 바인딩. 새 공용 Register 규약은 `ShaderSlot.hlsli` / `FPShaderSlot.h` |
| 🧮 | **[GPU Instancing](#effect-system-fpeffectsystem) · DrawCall 카운터** *(신규)* | `Renderer::EffectRenderPass`가 뒤→앞 정렬 순서를 지키면서 같은 모양의 Effect를 묶어 **`DrawIndexedInstanced` 한 번**(Batch당 최대 100개)으로 그립니다. Instance별 MVP와 `Axis`/`Size`/`Color`는 **StructuredBuffer**로 올립니다. `RenderingDevice`는 프레임마다 Draw Call 횟수를 콘솔에 출력하고, 이어서 **Render Pass별 내역**(`SetCurrentRenderPass`)도 한 줄씩 출력합니다. 확인용 프로젝트는 [CubeField](#-dev-테스트-프로젝트--cubefield) |
| 🔁 | **[Device Lost 복구](#device-lost-복구)** *(신규)* | `Present`가 `DXGI_ERROR_DEVICE_REMOVED` / `DEVICE_RESET`을 돌려주면 `RenderingDevice`가 소실을 기록하고, 다음 프레임 앞에서 `ForestPearlEngine::RecoverDevice()`가 GPU 에셋 해제 → Device · SwapChain 재생성 → 에셋 재생성 → BRDF LUT 재굽기를 수행합니다. 실패하면 0.1초 쉬고 다시 시도합니다. |
| 🌐 | **[Environment Mapping (Sky Light · Sphere Map)](#environment-mapping-sky-light--sphere-map)** | `FPSkyLightComponent`가 지정한 **SphereMap(Equirectangular, 가로:세로 2:1 위경도) 2D 텍스처** 하나를 **모든 메시의 PS에 전역으로**(`EnvTex` **`Texture2D`** t127 · `EnvSampler` s15 = `Filter_Tri_Linear_Sampler_SphereMap`, Material JSON과 무관) 바인딩. `PixelLight.hlsli::EnvLight(posv, mInverseView, nrm, OutAmbient)`가 View 공간 **반사 벡터**(`reflect(normalize(posv), N)`)를 `mInverseView`로 월드 방향으로 되돌린 뒤 `atan2` · `acos`로 **위경도 UV**로 바꿔 `SampleLevel`로 읽고, `CalculateLight`의 4번째 `out`(`OutAmbient`)으로 돌려줌. 커밋 `669a7bc`에서 **큐브맵(`TextureCube`) → SphereMap(`Texture2D`)** 으로 바뀌었고 예전 MatCap 주석 블록은 삭제됨. 기본 환경맵은 엔진 에셋 **`DefaultSphereMap`**(8192×4096 JPG, WIC 로드 시 Mip 자동 생성)이며, 거칠기(`Material.Roughness.r`)가 클수록 **더 낮은 Mip**을 읽어 반사가 흐려짐. 데모: `AUtaTeapot` + `ASkyLight`(`DefaultSphereMap`). 컴포넌트의 함수 · 필드 이름은 `SetCubeMap` / `CubeMap`에서 **`SetSphereMap` / `SphereMap`** (기본값 `DefaultSphereMap`)으로 바뀌었고, 같은 SphereMap에서 [IBL](#ibl-image-based-lighting) 텍스처도 구움. 실행 중 교체는 `ASkyLight::SetEnvironmentMap(이름)`(Tri_World). 예전 <kbd>F9</kbd> 환경맵 토글과 엔진 기본 큐브맵 `rustig_koppie_puresky_2k`는 **삭제됨** |
| 🌌 | **[SkyBox](#skybox)** | 배경에 **SphereMap(Equirectangular) 환경맵을 화면 전체로** 그리는 엔진 기본 에셋(`SkyBoxQuad_StaticMesh` · `DefaultSkyBoxMaterial` · `DefaultSkyBoxQuadVertex/PixelShader` · `DefaultSphereMap`, `LoadEngineAssets()`가 `AssetOwner::Engine`으로 로드). 전용 컴포넌트 없이 **일반 StaticMesh**로 `MeshRenderPass`의 **Sky 서브 패스**에서 가장 먼저 그려지며, VS가 클립 공간 Quad를 변환 없이 출력하면서 `mInverseProj` · `mInverseView`로 **픽셀별 월드 방향**을 만들고 PS가 그 방향을 위경도 UV로 바꿔 `Texture2D`를 샘플. Material은 `"bIsSky": true` · `BS_DEFAULT`(`bIsSky`가 `SkyBoxRenderList`로 분류하는 기준). 환경맵은 `GetMaterial().SetNamedTexture(PS, "EnvTex", 이름, Texture2D)`로 교체하며, Tri_World에서는 `ASkyBox::SetEnvironmentMap(이름)`이 이 호출을 감쌈(타입이 `CubeMap` → `Texture2D`로 고쳐짐). 데모: `ASkyBox`(Tri_World) |
| 🪞 | **SceneCapture · RenderTarget (Mirror)** | `RenderTarget` · `DepthStencil` · `DepthStencilState`가 Material처럼 **JSON 에셋**이 됐습니다(예전엔 하드코딩이던 `DS_DEPTH_ON/OFF/WRITE_OFF`도 이제 JSON 3개이며, 스텐실용 6개가 더 추가돼 엔진 기본 9종. Mesh · SceneCapture Pass는 **서브 패스마다 정해진 State**를 쓰고 Material은 더 이상 `DepthStencilState`를 지정하지 않습니다. 스텐실 State 6종은 로드만 되고 아직 어떤 Pass도 쓰지 않습니다). `FPSceneCaptureComponent2D`가 매 프레임 **Mesh Pass보다 먼저** `SceneCaptureRenderPass`로 전체 씬을 자기 RenderTarget에 그린 뒤 `ResolveSubresource`로 샘플 가능한 텍스처로 만들어 두면, 같은 프레임의 `MeshRenderPass`가 `TextureType: "RenderTargetTexture2D"`로 그 텍스처를 **보통 `Texture2D`처럼** Material에서 그대로 샘플링. 거울 데모 `AMirror` |
| 🖥️ | **RenderTarget 합성 (Quad2D) · Built-In 에셋** | `MeshRenderPass` · `GizmoRenderPass`가 백버퍼 대신 **Built-In RenderTarget**(`MeshRenderPass-RT-BuiltIn`, 크기 = GameSetting 해상도 × Scale)에 Letterbox 뷰포트로 그리고 MSAA Resolve 후, `Quad2DRenderPass`가 `Quad2D_Mesh` + `DefaultQuad2D` 셰이더로 전체 화면에 출력. 이를 위해 `Assets/BuiltIn/`(StaticMesh · Shader · RenderTarget · DepthStencil)과 `LoadBuiltIn*` 로더가 추가되고, **`FPViewPortClient`(뷰포트 · 3분할)와 카메라의 RenderTarget 지정 기능은 제거** |
| 🖼️ | **Texture** | `LoadTexture`(JSON → WIC / DDS, **Mipmap 자동 생성**) → Material **텍스처 슬롯**(PS `t#`) + 필터(Point/Bi-Linear/Tri-Linear/Anisotropic) × 주소모드 **SamplerState JSON 에셋** 38종([SamplerState JSON 에셋](#samplerstate-json-에셋) — 이름은 예전 36개 열거형 이름 그대로 + 그림자용 비교 샘플러 1개 + SphereMap용 1개). 기본 PS가 정점 색 × 텍스처를 출력. `Tool/DXTexViewer`로 DDS 변환. 슬롯마다 `FPTextureType`(`Texture2D` / `Texture2DArray` / `RenderTargetTexture2D` / `DepthStencilTexture2D` / `StencilTexture2D` / `CubeMap`)을 함께 지정. 큐브맵은 Texture JSON에 `"CubeMap": true`(DDS)를 적어 로드 |
| 🗂️ | **Texture2DArray** *(실험적)* | `LoadTexture2DArray`가 JSON(`Width/Height/ArraySize/SourceTextures[]`)을 읽어 이미 로드된 Texture2D들을 **`RenderingDevice::CheckTextureArrayData`로 포맷·해상도 검증 후 `CreateTextureArray2D`로 한 장의 `Texture2DArray` SRV로 합침**. `MeshRenderPass`는 Material 텍스처 슬롯의 `FPTextureType`에 따라 `GetTextureData`(Texture2D) 또는 `GetTextureArrayData`(Texture2DArray)에서 바인딩할 SRV를 고름. 아직 어떤 게임의 `LoadAssets()`에서도 호출되지 않는 템플릿 단계 |
| ⚙️ | **GameSetting** | `Assets/GameProject.json`의 `GameSetting` 항목 → `FPAssetLoader::LoadGameProject`가 읽어 `FPGameSettingData`로 저장 → `FPGameProjectSetting::ProjectSetting()`이 창 크기 · MSAA · AF · 전체화면 값을 반영, `RenderingDevice::SetMSAA/SetAF`로 렌더러에 전달 |
| 🎭 | **데이터 기반 Material (Shader Reflection)** | Material JSON(`LoadMaterial`)이 셰이더의 **cbuffer 변수 · 텍스처 · 샘플러를 이름으로** 지정. `MakeMaterial`이 컴파일된 셰이더를 `D3DReflect`로 읽어 오프셋 · 슬롯(`b#` / `t#` / `s#`)을 자동 계산하고, 런타임에는 `SetParameter` / `SetNamedTexture` / `SetNamedSampler`로 이름을 통해 값을 바꿈. 재질 1개당 **기본 Material** + 메시마다 **Material Instance** 두 단계로 저장 (없으면 `DefaultPBRMaterial` 사용). 계절 전환 예제(`Terrain`/`Tree`/`Windmill`/`ABox`, [F8](#계절-전환-season)) |
| 🔍 | **Shader Reflection** | `RenderingDevice::ReflectionShader`가 VS · PS 바이트코드에서 JSON에 적힌 cbuffer의 변수 레이아웃(`float`~`float4`, 배열, `구조체.멤버`)과 PS의 `Texture2D` / `Texture2DArray` · `SamplerState` 바인딩을 수집해 `FPShaderReflectionData`로 보관. Mesh Pass는 이 정보로 **셰이더 레지스터 번호 그대로** 상수 버퍼 · 텍스처 · 샘플러를 바인딩 |
| 🪟 | **Two Sided Material** | Material JSON의 `"TwoSided"`(기본 `false`)로 메시별 양면 렌더링 지정. `MeshRenderPass`가 **메시마다** Rasterizer State의 Cull을 `!TwoSided`로 결정하고, 기본 PS는 `SV_IsFrontFace`를 입력으로 받음. Normal Line은 뒷면 노멀(주황)도 함께 표시 |
| 🧪 | **FBX → JSON 변환 도구** | `Tool/FBXToStaticMeshJsonTranslator` 콘솔 툴이 FBX 폴더를 통째로 읽어 **StaticMesh / Material / Material Instance / Texture** JSON을 한 번에 생성 (ToonLink 데모 모델 전체가 이 도구로 변환됨) |
| 🌫️ | **Alpha Blend · BlendState** | `BlendState`가 **JSON 에셋**이 됐습니다(`BS_DEFAULT` · `BS_ADD` 엔진 기본 2종, 하드코딩 `FPBlendingStateType` 열거형 · `CreateBlendStateObject()` 제거). **Material JSON의 `"BlendState"`**(생략 시 `BS_ADD`)로 **메시마다** 지정하며, `MeshRenderPass` · `SceneCaptureRenderPass`가 메시를 그리기 직전에 적용. 기본 `BS_ADD`는 표준 알파 블렌드(`src·a + dst·(1−a)`, Alpha-to-Coverage)이고 기본 PS가 텍스처 알파를 그대로 출력. `Details: "Translucent"` 메시는 불투명 메시 뒤에 따로 그려지지만, 뒤→앞 **거리 정렬(Z-Order)은 아직 없음** |
| 🧱 | **[Mesh 서브 패스](#mesh-서브-패스) · Material `Details` · `bIsSky`** | Material JSON의 `"Details"`(`Opaque`(기본) · `Masked` · `Translucent`)와 `"bIsSky"`(기본 `false`)가 새로 생겼습니다. `CreateMeshRenderList`가 메시를 `SkyBoxRenderList` · `OpaqueRenderList` · `MaskedRenderList` · `TranslucentRenderList` 4개로 나눠 담고(`bIsSky`가 먼저), `MeshRenderPass` · `SceneCaptureRenderPass`가 카메라(캡처)마다 **Sky → Opaque → Masked → Translucent** 순으로 그립니다. 그 대가로 Material의 **`"DepthStencilState"` 키(와 `Set/GetDepthStencilState`)는 삭제**됐고, 깊이 State는 서브 패스가 고정으로 정합니다(Sky · Translucent `DS_DEPTH_WRITE_OFF`, Opaque · Masked `DS_DEPTH_ON`). Tri_World의 `Tree` · `Windmill` Material은 `Masked`. `Renderer::DrawMeshRenderItem` / `DrawSceneCaptureMeshItem`이 메시 1개를 그리는 코드를 공유 |
| 🌓 | **[Depth Pre-Pass](#depth-pre-pass) · CustomDepthStencil** | `GameLoop`에 `PreDepthStencilRenderPass()`가 추가돼 `ClearDepthStencil()` 직후 · `SceneCaptureRenderPass()` 이전에 실행됩니다. 카메라마다 ① **Opaque 메시만** RTV 없이 백버퍼 깊이 버퍼에 먼저 기록(PS 해제), ② `bCustomDepthStencil`이고 `StencilRefValue != 1`인 Opaque 메시를 `CustomDepthStencil`(Built-In, `D24_S8_UINT`)에 `DS_DEPTH_ON_STENCIL_ON` + 메시별 `StencilRefValue`로 기록합니다. 이 때문에 `DS_DEPTH_ON`의 `DepthFunc`가 `LESS_EQUAL`로 바뀌었습니다. `FPStaticMesh`에 `StencilRefValue` / `bCustomDepthStencil`이 생겼고, **`FPStaticMeshComponent::SetCustomDepthStencil(bool)` · `SetStencilRefValue(int)`로 메시마다 켤 수 있습니다**(StaticMesh JSON으로 읽는 코드는 아직 없음). Pre-Pass는 Letterbox 뷰포트 · Topology · 상수 버퍼 슬롯을 직접 설정합니다 |
| 🪞 | **[Planar Reflection](#planar-reflection-평면-반사)** | `FPPlanarReflectionComponent`가 **빈 스텁에서 실제 구현**이 됐습니다. 컴포넌트의 위치 · Forward 방향으로 반사 평면(`Plane`)과 `ReflectionMatrix`를 만들고, `PlanarReflectionRenderPass`가 **카메라(또는 SceneCapture)마다 View에 `ReflectionMatrix`를 곱한 반사 카메라**로 씬을 별도 RenderTarget에 그립니다(평면 뒤쪽은 VS `SV_ClipDistance`로 클립, 뒤집힌 와인딩은 `_FCCW` Rasterizer State로 보정). Material의 **`"bUsePlanarForwardReflections": true`** 메시는 별도 3개 목록으로 분류돼 반사 RT를 `ReflectionViewProj`로 샘플링합니다. 데모: Tri_World `ALake` |
| 🧱 | **[Rasterizer State JSON 에셋](#rasterizer-state-json-에셋)** | Rasterizer State가 **JSON 에셋**(`Assets/RasterizerState/`, 엔진 기본 12종)이 됐습니다. 하드코딩이던 `RenderingDevice::RasterStateCreate()` · `SetRasterizerState(bool, bool)` · `RS_*` / `RM_*` 열거형이 삭제되고, `Renderer::SetRasterizerState(AssetManager, bFillSolid, bCullBack, bFlipCull)`가 이름(`RS_SOLID` · `RS_CULLBACK` · `RS_WIREFRM` · `RS_WIRECULLBACK`, 뒤집힘이면 `_FCCW` 접미사)을 골라 `RSSetState`합니다 |
| 🎞️ | **[PostProcess](#postprocess-camera-단위) · Stencil 텍스처 읽기** | `FPCameraComponent::SetPostProcessMaterial(이름)`으로 카메라에 PostProcess Material을 걸면, `MeshRenderPass` 바로 뒤 새 `PostProcessRenderPass()`가 Mesh RT를 그 Material의 Pixel Shader로 다시 그려 `PostProcessRenderPass-RT-BuiltIn`에 담고 `Quad2DRenderPass`로 합성합니다(`GizmoRenderPass`는 `SceneRenderTarget`을 따라 이어 그림). `BackBufferDepthStencil` · `CustomDepthStencil`이 `D24_S8_UINT` + `ShaderResource: true`로 바뀌어 **스텐실 채널만 읽는 SRV**가 생겼고, Material JSON `Textures[].TextureType`에 새 값 `"StencilTexture2D"`로 연결할 수 있습니다. `OpaqueRenderPass`도 이제 `bCustomDepthStencil` 메시를 `DS_DEPTH_ON_STENCIL_ON`으로 그려 **백버퍼 자신의 스텐실**에 값을 남기고(`DS_DEPTH_ON_STENCIL_ON`의 `DepthFunc`도 `LESS_EQUAL`), `StencilRefValue == 1`(Wall 전용)인 메시는 `CustomDepthStencilPass`에서 건너뜁니다. 데모: Tri_World `AWall` + `PostProcessMaterial`(ToonLink가 Wall에 가려지면 주황색으로 투과 표시) |
| 📐 | **[투영 모드 전환 (Perspective ↔ Orthographic)](#투영-모드-perspective--orthographic)** | `FPCameraComponent` · `FPSceneCaptureComponent2D`가 `ProjectionMode`(`Perspective` / `Orthographic`)와 `OrthoWidth`를 가지며, `SetProjectionMode(Mode)`로 바꾸면 Projection 행렬을 **즉시 다시 계산**합니다(Tick에서도 매 프레임 다시 계산). Tri_World는 <kbd>]</kbd>로 메인 카메라, <kbd>[</kbd>로 거울(`AMirror`)의 캡처 카메라를 토글 |
| 🔢 | **[Mesh 정렬 (카메라 거리)](#mesh-정렬-카메라-거리)** | 메시의 `Priority` · `SetPriority()`가 **삭제**되고, 각 Pass가 그릴 때 **카메라 위치 ↔ 메시 Bounds 중심 거리**로 정렬합니다. Opaque · Masked · Pre-Depth는 **앞→뒤**(Early-Z 효율), Translucent는 **뒤→앞**(알파 블렌딩 순서), Shadow Map은 Light 위치 기준 앞→뒤. 기즈모 · UI는 계속 `Priority` |
| 🧾 | **Render Proxy** | 컴포넌트 → 렌더러 포인터 묶음의 이름이 `RenderItem` 등에서 **`RenderProxy`** 등으로, 목록 SubSystem이 `FP…RenderProxyList`로 바뀌고 **`unique_ptr` 보관**으로 포인터가 안정해졌습니다 ([렌더러에 전달되는 데이터](#렌더러에-전달되는-데이터)). 이후 `FPRenderProxyPool`로 한 번 더 바뀌어, 등록 해제된 Proxy도 `delete`하지 않고 **재사용 대기** 상태로 남겨 둡니다 — Renderer가 매 프레임 채우는 RenderItem 목록도 `FPReusableRenderList`로 같은 재사용 패턴을 씁니다 ([RenderList 재사용](#renderlist-재사용-zero-allocation-패턴)) |
| 🌑 | **[Cascade Shadow Map (CSM)](#cascade-shadow-map-csm)** | `FPDirectionalLightComponent`가 생성 시 `CascadeShadowMap_N`(`D32F` **DepthStencil Array**, 기본 4장 × 2048²)을 만들고 새 SubSystem `FPCascadeShadowRenderProxyList`에 그림자 설정을 등록합니다. Renderer는 **카메라 · 평면 반사 · SceneCapture마다** 시야 절두체를 Cascade로 나눠(Log/Uniform 보간) Cascade별 Light 직교 View/Projection을 계산하고(Bounding Sphere + Texel Snapping) `bCastShadow` 메시를 깊이만 그립니다. 그리기는 **Light마다 Draw 1번** — Vertex Shader는 월드 좌표만 만들고 **Geometry Shader Instancing**(`DefaultShadowCascadeGS1 ~ 8`)이 삼각형을 Cascade 수만큼 복제해 `SV_RenderTargetArrayIndex`로 각 슬라이스에 씁니다. PS는 `CascadeShadow.hlsli::CalculateShadow`(`b13` · `t123` · `s13`(예전 `t126` · `s14`), 3×3 PCF · Cascade Blending · 거리 Fade Out · Slope-Scaled Bias)로 Diffuse · Specular를 어둡게 합니다. 엔진 `DefaultPixelShader` · `DefaultPlanarReflectionPixelShader`와 Tri_World PS 6종이 적용됨. 이어서 샘플 위치를 미리 밀어 주는 **Shadow Position Distortion** 함수 4종(`CalculateNormalDistortedShadowPosition` 등)과 높이맵 Self-Shadow 함수가 `CascadeShadow.hlsli`에 추가돼 [PROTO2](#-demo-프로젝트--proto2)의 물 셰이더가 사용 |
| 🎚️ | **[SamplerState JSON 에셋](#samplerstate-json-에셋)** | 하드코딩이던 `FPSamplerType` 열거형(36종)과 `RenderingDevice::CreateSamplers()`가 사라지고, Sampler가 **JSON 에셋**(`Assets/SamplerState/`, 엔진 기본 38종)이 됐습니다. Material JSON의 `SamplerType`은 이제 **SamplerState 에셋 이름**(문자열)이며, 기존 이름(`Filter_Tri_Linear_Sampler_Wrap` 등)은 같은 이름의 JSON이 있어 그대로 동작합니다 |
| 📦 | **[Bounds (AABB · BoxSphereBounds)](#bounds-aabb--boxspherebounds)** | FBX 로딩 때 메시 정점으로 **AABB**를 계산해 `FPStaticMesh`에 넣고, `FPSceneComponent` · `FPActor` · `FPWorld`에 `GetBounds()`(호출 시 즉시 재계산한 월드 `FPBoxSphereBounds`)가 생겼습니다. 현재 엔진 안에서 이 값을 쓰는 곳(컬링 등)은 아직 없습니다 |
| 🖼️ | **[UI 시스템 (Widget)](#ui-시스템-widget)** | `FPCanvasPanel`(Anchor · Position · Size · Alignment · ZOrder 레이아웃) 아래에 `FPImage` · `FPTextBlock`을 붙이는 Widget 트리. **Screen Space**(`RegisterAsRootCanvas()` → `ScreenSpaceCanvasRenderPass`)와 **World Space**(`FPWidgetComponent` → `WorldSpaceWidgetRenderPass`) 두 방식을 지원하며, Canvas는 **자기 RenderTarget(`Canvas_RT_<this>`)** 에 그린 뒤 **Premultiplied Alpha**(`BS_PREMULT_ALPHA`)로 합성합니다. 중첩 Canvas는 부모 Canvas 안에서 Quad로 합성돼 `RenderOpacity` Fade가 가능합니다. 새 SubSystem 2개(`FPCanvasRenderProxyList` · `FPWidgetComponentRenderProxyList`) 추가 ([DEMO_UI](#-demo-프로젝트--demo_ui)) |
| 🔊 | **[Audio 시스템 (FMOD)](#-audio-시스템-fmod)** | FMOD Core API 기반. SubSystem `FPAudioSystem`(초기화 · 리스너 갱신 · Channel 관리)과 컴포넌트 `FPAudioComponent`(`SetSound` · `Play` · `SetSpatial` · `SetVolume` …), **Sound JSON 에셋**(`Assets/Sound/*.json` + `Assets/SoundResource/*`). 3D 리스너는 **활성 카메라 위치**를 따라가고 거리 감쇠 모델 5종을 고를 수 있습니다 ([DEMO_Audio](#-demo-프로젝트--demo_audio)) |
| 🧭 | **Normal Line 디버그** | 별도 `NormalRenderPass`. 정점 1개를 인스턴스 1개로 `DrawInstanced`해 노멀 선(초록)을 그림 (`F6`) |
| 🎮 | **Input 시스템** | Raw Input(키보드·마우스 버튼 · **휠 · 이동**) + XInput(게임패드) → Input Mapping Context → Input Action → 멤버 함수 바인딩 |
| 🕹️ | **Possess** | 컨트롤러가 Pawn을 빙의(Possess)하며, 빙의된 Pawn의 바인딩만 입력을 받음 |
| 🔩 | **Socket Attach** | StaticMesh JSON에 정의한 Socket에 컴포넌트/액터를 부착 |
| 📷 | **SpringArm + Camera** | 컨트롤러 회전을 따라가는 3인칭 카메라 |
| 📦 | **에셋 파이프라인** | FBX(ufbx) → **속성별 VertexBuffer 5개(Position · Normal · Color · UV · Tangent) + Index Buffer**, JSON(Level / StaticMesh / Material / Texture), 사전 컴파일 셰이더(`.vso` / `.pso`). `Load*()`로 JSON · FBX를 설명 데이터로만 모아 둔 뒤 `FPAssetManager::AllAssetDataCreate()`가 한 번에 GPU 리소스로 일괄 생성 |
| 🏭 | **클래스 레지스트리** | 문자열 이름 → 팩토리. Level JSON의 `"class"` 문자열로 액터를 생성 |
| 🛠️ | **자동 패키징** | Release\|x64 빌드 후 PowerShell 스크립트가 `<게임이름>.exe` + `Assets/`를 구성 |

---

## 📁 폴더 구조

### 최상위

```text
ForestPearlEngine/
├── ForestPearlEngine.sln          # 솔루션 (Engine / Runners / Games)
├── Build/
│   └── PackageGame.ps1            # Release 패키징 스크립트
├── Engine/
│   └── ForestPearlEngine/         # 엔진 본체 (Static Library)
├── Runners/
│   └── Runner/                    # 실행 파일 프로젝트 (main)
├── Games/
│   └── Release_Game/              # 엔진 현재 버전과 연결되는 게임 프로젝트
│       ├── Tri_World/             #   메인 Demo 프로젝트 (폴더는 남아 있지만 **솔루션과 엔진 참조에서 빠짐** — "실행할 게임 바꾸기" 참고). 이전의 `Test_SphereMap` · `Car` · `Ship` · `Lambert_Light` · `ShaderCode_Triangle` 더미 프로젝트는 **삭제됨**
│       ├── DEMO_WATER_SHIP/       #   Water · Frigate/Cannon 데모 (폴더와 `.vcxproj`는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**. Frigate는 PBR Material 사용, 대포 연기 · 섬광은 [Effect System](#effect-system-fpeffectsystem))
│       ├── DEMO_WATER/            #   Ocean(Gerstner Wave) 데모 (폴더는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**)
│       ├── DEMO_UI/               #   UI 시스템 데모 (폴더는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**. [DEMO_UI](#-demo-프로젝트--demo_ui) 참고)
│       ├── DEMO_Audio/            #   Audio 시스템 데모 (폴더는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**. [DEMO_Audio](#-demo-프로젝트--demo_audio) 참고)
│       ├── PROTO2/                #   대포 모듈(KM_Cannon 포팅) + Ocean 프로토타입 (폴더와 `.vcxproj`는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**. [PROTO2](#-demo-프로젝트--proto2) 참고)
│       ├── TEST_PBR/              #   PBR 머티리얼 확인용 Dev 테스트 프로젝트 (폴더는 남아 있지만 **지금은 솔루션에서 빠짐**. [TEST_PBR](#-dev-테스트-프로젝트--test_pbr) 참고)
│       ├── TEST_CubeField/        #   ★ Draw Call 비교용 테스트(신규): Cube 169개 ↔ 합친 Mesh 1개. **솔루션에는 없음** ([CubeField](#-dev-테스트-프로젝트--cubefield) 참고)
│       ├── TEST_Effect_CubeField/ #   ★ GPU Instancing 부하 테스트(신규): CubeField + 발사 이펙트. **솔루션에는 없음**
│       ├── TEST_DECAL/            #   ★ Screen Space Decal 확인용 Dev 테스트 프로젝트(신규, 예전 `Dev` 솔루션 폴더). 폴더와 `.vcxproj`는 남아 있지만 **지금은 솔루션과 엔진 참조에서 빠짐**(예전에 `Dev` 솔루션 폴더였고 지금은 비어 있음). [TEST_DECAL](#-dev-테스트-프로젝트--test_decal) 참고
│       ├── TEST_TextureCompression/ #   ★ 텍스처 압축(PNG · DXT1 ~ DXT5) 비교용 Dev 테스트(신규, shipPinnacePBR 모델). **솔루션에는 없음** ([Panokseon · TurtleShip · TextureCompression](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression))
│       ├── TEST_TurtleShip/       #   ★ 거북선(TurtleShip.fbx, 165 메시) + PlanarReflection 바닥 Dev 테스트(신규). **솔루션에는 없음**
│       └── TEST_Panokseon/        #   ★ 판옥선(Panokseon.fbx, 367 메시) + PlanarReflection 바닥 Dev 테스트(신규). **엔진이 현재 참조 중** — `Release` 솔루션 폴더, 빌드하면 이 게임이 실행됨
├── Tool/
│   ├── DXTexViewer/                # DxTex.exe — 이미지 → DDS 변환·확인 도구 (d3dx9 DLL 포함)
│   ├── FBXToStaticMeshJsonTranslator/  # FBX 폴더 → StaticMesh / Material / Texture JSON 일괄 변환 콘솔 툴 (ufbx + nlohmann json). EXE/ 폴더에 빌드된 실행 파일 포함
│   └── FBXToStaticMeshPBRJsonTranslator/ # 위 툴의 PBR판 — Material을 PBR 파라미터 · DefaultPBRPixelShader로 생성. EXE/ 폴더에 실행 파일 포함
├── GameTemplate/
│   ├── Readme.txt
│   ├── ForestPearlEngineGameBase_TriWorld_Ver2.0.zip   # 새 게임 프로젝트용 템플릿 (이전 `TriWorldTemplate_Ver1.0.zip`이 교체됨)
│   ├── GameAssets.json               # 새 게임의 Asset Manifest 샘플 (게임 `Assets/GameAssets.json`으로 복사)
│   ├── GameProject.json              # 새 게임의 GameProject 샘플 — ProjectName · StartLevel · GameSetting (게임 `Assets/GameProject.json`으로 복사)
│   └── SampleMaterial.json           # Material JSON 샘플
└── x64/                           # 빌드 산출물 (git 미추적)
    ├── Debug/
    └── Release/                   #   TEST_Panokseon.exe + Assets/ (엔진이 참조하는 게임 이름) + fmod.dll
```

### Engine/ForestPearlEngine

```text
Engine/ForestPearlEngine/
├── ForestPearlEngine.h / .cpp        # 엔진 싱글톤: 윈도우, 메시지 펌프, 메인 루프
├── EngineLoader.h                    # 엔진 기본 에셋 로드 (Assets/EngineAssets.json Manifest 를 읽음)
├── GameProjectLoader.h               # 게임 프로젝트가 구현해야 하는 Hook 함수 선언
├── framework.h                       # Win32 공통 헤더
├── MCLOG.h                           # MCLOG(LogMC / WarningMC / ErrorMC) 로그 매크로
├── Base.cpp                          # 초기 콘솔 실험 코드 (빌드 제외)
│
├── FPGameInstance.h / .cpp           # GameInstance 싱글톤 + SubSystem 보관
├── FPGameInstanceSubSystem.h         # SubSystem 공통 베이스
├── FPGameTimer.h / .cpp              # [SubSystem] 고해상도 타이머 (DeltaTime)
├── FPGameProjectClassRegistry.h/.cpp # [SubSystem] 클래스 이름 → 팩토리
├── FPGameProjectSetting.h / .cpp     # [SubSystem] 윈도우/디스플레이/그래픽(MSAA·AF·전체화면) 설정, GameSetting.json 값으로 채워짐
├── FPAssetLoader.h / .cpp            # [SubSystem] GameSetting · FBX · JSON(Level/StaticMesh/Material/Texture) · Shader 설명 데이터 로딩
├── FPAssetManager.h / .cpp           # [SubSystem] 로딩된 에셋 보관소. `AllAssetDataCreate()`가 설명 데이터를 GPU 리소스로 일괄 생성, `MakeMaterial`로 Material JSON → `FPMaterial` 변환
├── FPMeshRenderProxyList.h / .cpp         # [SubSystem] 메시 RenderProxy 목록
├── FPGizmoRenderProxyList.h / .cpp        # [SubSystem] 기즈모 GizmoRenderProxy 목록
├── FPMeshNormalRenderProxyList.h / .cpp   # [SubSystem] Normal Line NormalRenderProxy 목록
├── FPLightRenderProxyList.h / .cpp        # [SubSystem] 라이트 FPLightRenderProxy 목록
├── FPTextRenderProxyList.h / .cpp         # [SubSystem] 텍스트 UIContextProxy 목록
├── FPCameraRenderProxyList.h / .cpp             # [SubSystem] CameraProxy 목록
├── FPSceneCaptureRenderProxyList.h / .cpp       # [SubSystem] SceneCaptureProxy 목록 (RenderTarget에 비추는 가상 카메라)
├── FPSkyLightRenderProxyList.h / .cpp     # [SubSystem] FPSkyLightRenderProxy 목록 (환경맵 라이트, 매 프레임 1개만 적용)
├── FPViewPortClient.h / .cpp         # (더 이상 SubSystem으로 생성되지 않음 — Letterbox는 Renderer::CalculateViewPortSize가 대신함)
│
├── FPWorld.h / .cpp                  # World: Level 로드, Actor 목록, GameMode
├── FPAGameMode.h / .cpp              # GameMode: Controller 생성/Tick
├── FPAController.h / .cpp            # Controller: InputComponent, Possess, ControlRotation
│
├── Object/
│   ├── Object.h                      # FPObject (Outer 체인, GetWorld)
│   ├── Actor.h / .cpp                # FPActor (RootComponent, Attach, Transform)
│   ├── FPPawn.h / .cpp               # FPPawn (Possess 대상)
│   └── Components/
│       ├── InputComponent.h / .cpp        # 입력 큐 처리 + 바인딩 호출
│       ├── InputMappingContext.h / .cpp   # Key → InputAction 매핑
│       └── InputAction.h / .cpp           # 바인딩 목록
│
├── FPActorComponent.h                # 컴포넌트 베이스 (Owner)
├── FPSceneComponent.h / .cpp         # 트랜스폼 계층 / Socket
├── FTransform.h                      # Location / Rotation / Quaternion / Scale + 행렬
├── FPPrimitiveComponent.h            # 지오메트리 컴포넌트 베이스
├── FPMeshComponent.h / .cpp          # 메시 공통 (Material · CastShadow · 정렬용 LocalBounds. Priority는 삭제됨)
├── FPStaticMeshComponent.h / .cpp    # StaticMesh 렌더 + Socket Transform
├── FPCameraComponent.h / .cpp        # View / Projection 계산 (Perspective ↔ Orthographic 전환 지원. RenderTarget 지정 · 3분할 기능은 제거됨 — 별도 RenderTarget은 FPSceneCaptureComponent 사용)
├── FPSpringArmComponent.h / .cpp     # 스프링 암 (EndPoint Socket)
├── FPSceneCaptureComponent.h / .cpp  # SceneCapture 베이스 (추상) — RenderTarget·DepthStencil 이름, CaptureEveryFrame, HiddenActors (Fov/Aspect/Zn/Zf · View/Projection은 `FPSceneCaptureComponent2D`로 이동)
├── FPSceneCaptureComponent2D.h/.cpp  # 평면 RenderTarget으로 씬을 캡처 (구현체, 거울 데모가 사용)
├── FPSceneCaptureComponentCube.h/.cpp# 큐브맵 캡처용 (빈 스텁)
├── FPPlanarReflectionComponent.h/.cpp# 평면 반사 캡처 (`FPSceneCaptureComponent` 상속, **구현됨** — Plane · ReflectionMatrix 계산, [Planar Reflection](#planar-reflection-평면-반사))
├── FPPlanarReflectionRenderProxyList.h / .cpp   # [SubSystem] `PlanarReflectionProxy` 목록 (`GetPlanarReflectionList()`)
├── FPCascadeShadowRenderProxyList.h / .cpp # [SubSystem] `FPCascadeShadowRenderProxy` 목록 (`GetCascadeShadowRenderList()`) — Directional Light의 그림자 설정 포인터
├── FPGizmoComponent.h / .cpp         # 기즈모 베이스 (GizmoRenderProxy 등록, Priority / Active)
├── FPGizmoGridComponent.h / .cpp     # Grid 라인 메시
├── FPGizmoAxisComponent.h / .cpp     # Axis 라인 메시
├── FPGizmoNormalLineComponent.h/.cpp # StaticMesh의 Normal Line (NormalRenderProxy 등록). StaticMeshComponent가 자동 생성
├── FPLightComponentBase.h / .cpp     # 라이트 공통 조상. 빈 뼈대(생성자/소멸자뿐) — FPLightComponent와 FPSkyLightComponent가 여기서 갈라짐
├── FPLightComponent.h / .cpp         # Directional/Point/Spot/Rect 공통 상수(FPLightConstantBuffer) · FPLightRenderProxy 등록 · Set* 함수
├── FPDirectionalLightComponent.h/.cpp# Directional Light (+ Cascade Shadow 설정 · `CascadeShadowMap_N` 생성)
├── FPLocalLightComponent.h / .cpp    # 위치가 있는 라이트의 베이스
├── FPPointLightComponent.h / .cpp    # Point Light (Range / Attenuation)
├── FP{Spot,Rect}LightComponent.h     # 선언만 있는 골격
├── FPSkyLightComponent.h / .cpp      # 환경맵 라이트 — 실제로 동작(SphereMap · LightColor · LightIntensity. `SetSphereMap`이 IBL 굽기도 요청). FPLightComponentBase를 직접 상속([Environment Mapping](#environment-mapping-sky-light--sphere-map) 참고)
├── FPOceanComponent.h / .cpp         # 바다 표면 — 공용 격자 Mesh + 3 x 3 Tile Pooling · GPU Instancing + Gerstner Wave 파라미터 ([Ocean](#ocean-gerstner-wave))
├── FPOceanRenderProxyList.h / .cpp   # [SubSystem] `OceanRenderProxy` 목록 (`GetOceanRenderList()`)
├── FPVisual.h                        # [신규] UI 최상위 베이스 (FPWidget의 부모)
├── FPWidget.h                        # [신규] Widget 베이스 — Parent · RenderTransform · bVisible · RenderOpacity · Material · Layout 결과, 순수 가상 `CreateRenderData()` ([UI 시스템](#ui-시스템-widget))
├── FPPanelWidget.h / .cpp            # [신규] 자식을 가지는 Widget 베이스
├── FPCanvasPanel.h / .cpp            # [신규] Anchor 레이아웃 Canvas. Root(Screen Space)이거나 중첩. 자기 RenderTarget 보유
├── FPImage.h / .cpp                  # [신규] 텍스처 + TintColor + Opacity 사각형 Widget
├── FPTextBlock.h / .cpp              # [신규] 텍스트 Widget (SpriteFont)
├── FPWidgetComponent.h / .cpp        # [신규] Widget 트리를 World Space Quad로 표시하는 컴포넌트 (`FPMeshComponent` 상속)
├── FPCanvasRenderProxyList.h / .cpp  # [신규][SubSystem] Root `FPCanvasPanel` 목록 (`GetCanvasRenderList()`)
├── FPWidgetComponentRenderProxyList.h / .cpp # [신규][SubSystem] `FPWidgetComponent` 목록 (`GetWidgetComponentRenderList()`)
├── FPAudioSystem.h / .cpp            # [신규][SubSystem] FMOD System · 리스너 · Channel 관리 (`GetAudioSystem()`, [Audio 시스템](#-audio-시스템-fmod))
├── FPAudioComponent.h / .cpp         # [신규] 소리 재생 컴포넌트 (`FPSceneComponent` 상속)
├── SoundCommon.h / .cpp              # [신규] `FPAudioAttenuationModel`(Linear · LinearSquare · Inverse · InverseTapered · Custom) 등 공용 정의
├── FPEffectSystem.h / .cpp           # [신규] Effect 전용 SubSystem의 **베이스 클래스** — `Initialize / Update / CollectRenderData / Reset / Finalize` ([Effect System](#effect-system-fpeffectsystem))
├── FPEffectSystemManager.h / .cpp    # [신규][SubSystem] Custom EffectSystem 생성 · 소유 · 생명주기 (`GetEffectSystemManager()`)
├── FPEffectRenderList.h / .cpp       # [신규][SubSystem] 프레임 단위 Effect 렌더링 데이터 제출소 (`GetEffectRenderList()`)
├── FPTextComponent.h / .cpp          # 2D 텍스트
├── FPMovementComponent.h / .cpp      # 이동 컴포넌트 (골격만 존재)
├── FPMovementCompoent.cpp            #   └ 빈 파일
├── InputValue.h                      # FInputValue
│
├── FPStreamableRenderAssetr.h        # 렌더 에셋 베이스
├── FPTexture.h                       # 텍스처 값(이름 + SamplerType(문자열, SamplerState 에셋 이름) + FPTextureType)
├── FPTexture2D.h / .cpp              # Texture2D (기본 Default_Texture512 + Clamp)
├── FPTexture2DArray.h / .cpp         # Texture2DArray (FPTexture 서브클래스, 골격만 존재)
├── FPStaticMesh.h / .cpp             # StaticMesh 에셋 (VB, Socket, Material)
├── FPMaterialInterface.h             # Material 인터페이스
├── FPMaterial.h / .cpp               # 기본 Material (Default Shader, Texture 슬롯)
│
├── Define/
│   ├── FPMath.h / .cpp               # Vector / Quaternion / Matrix
│   └── FPDataDefine.h / .cpp         # VERTEX, Topology, 에셋 데이터 구조체
├── Systems/
│   ├── InputSystem.h / .cpp          # [SubSystem] Raw Input + XInput
│   └── KeyStateEnum.h                # EKeyState
├── Shader/
│   └── ShaderFactory.h / .cpp        # 셰이더 로드/컴파일, InputLayout
├── Renderers/
│   ├── Renderer.h / .cpp             # Render List 생성 + Render Pass (SceneCapture / Mesh / Gizmo / Normal / UI) + Quad2DRenderPass + CalculateViewPortSize
│   ├── RenderingDevice.h / .cpp      # D3D11 Device 래퍼
│   ├── FPRenderingCommon.h           # RenderProxy / GizmoRenderProxy / CameraProxy / UIContextProxy + RenderingData 값 복사본
│   ├── FPEngineMaterial.h / .cpp      # `FPPBRMaterialData` · `FPPixelLightMaterialData`(HLSL과 Layout 동일, static_assert) + Engine Material Layout(Parameter 이름 · Offset)
│   ├── FPShaderSlot.h                # Shader Register Slot 상수(`FPShaderSlot::CB_* / SB_* / SRV_* / SAMPLER_*`) — `Assets/ShaderResource/ShaderSlot.hlsli`와 값이 항상 같아야 함
│   ├── FPConstantBufferCommon.h/.cpp # 상수 버퍼 데이터 + AddConstantBuffer / UpdateConstantBuffer + GetConstantBufferOffset(리플렉션 변수 오프셋 계산)
│   └── Legacy/                       # 이전 세대 렌더러 (솔루션 미포함)
│       ├── Legacy_Renderer.h / .cpp  #   FPRHI 기반 렌더러
│       ├── FPRHI/                    #   RHI 추상 인터페이스
│       ├── GDI/                      #   GDI 백엔드
│       ├── DirectX/                  #   DXRHI 백엔드
│       ├── Mia/ , MIARHI/            #   소프트웨어 렌더러 "MIA"
│       └── DOHWA/ , DOHWARHI/        #   소프트웨어 렌더러 "DOHWA(圖畵)"
├── Utility/
│   ├── FPPathManager.h / .cpp        # 에셋 경로 해석 (Debug / Release). Release는 현재 작업 디렉터리가 아니라 **exe 위치 기준**(`GetExecutableDirectory()`)
│   ├── FPGameplayStatics.h / .cpp    # 액터 검색 유틸 + `SpawnDecalAtLocation`([Screen Space Decal](#screen-space-decal))
│   ├── FPSystemTimer.h / .cpp        # 프로파일링용 싱글톤 타이머 (StartProfileTimer / EndProfileTimer / CancelProfileTimer, 신규) — 결과를 std::cout으로 출력
│   └── FPLogSystem.h / .cpp          # 신규. exe와 같은 경로에 `Log.txt`를 만들고 std::cout / cerr / clog / wcout / wcerr 출력을 함께 기록하는 파일 로그 싱글톤(스레드 안전)
├── Assets/
│   ├── Model/Primitive_Model/        # Cube / Sphere / Plane / SkyBoxQuad .fbx
│   ├── StaticMesh/                   # Cube / Sphere / Plane / SkyBoxQuad _StaticMesh.json
│   ├── Material/                     # DefaultMaterial.json · DefaultPBRMaterial.json (**Material JSON 미지정 시 fallback은 DefaultPBRMaterial**) · DefaultSkyBoxMaterial.json ([SkyBox](#skybox) 전용) · DefaultPBRMaterial.json · DefaultUIImageMaterial.json · DefaultUICanvasMaterial.json (+ DefaultWidgetComponentMaterial — [UI 시스템](#ui-시스템-widget))
│   ├── Texture/                      # 텍스처 JSON (Default_Texture512 · Checker_bmp · Checker_dds · DefaultSphereMap(SphereMap, 기본 환경맵). 예전 기본 큐브맵 rustig_koppie_puresky_2k는 삭제됨)
│   ├── Texture2DArray/               # Texture2DArray JSON (Texture2DArrayTemplate.json — 샘플 템플릿)
│   ├── TextureResource/              # 이미지 원본 (*.dds · checker.bmp · DefaultSphereMap.jpg — 8192×4096, 약 21MB)
│   ├── RenderTarget/                 # RenderTarget JSON (EX)RenderTargetTexture2D.json 등 — Texture2D만 구현, Canvas2D·Cube·Texture2DArray·Volume은 "추후 지원" 템플릿)
│   ├── DepthStencil/                 # DepthStencil JSON (EX)DepthStencil.json)
│   ├── DepthStencilState/            # DepthStencilState JSON — DS_DEPTH_ON / DS_DEPTH_OFF / DS_DEPTH_WRITE_OFF + 스텐실 6종(DS_DEPTH_ON_STENCIL_ON · DS_DEPTH_OFF_STENCIL_ON · DS_DEPTH_WRITE_OFF_STENCIL_ON · DS_DEPTH_ON_STENCIL_EQUAL_KEEP · DS_DEPTH_ON_STENCIL_EQUAL_INCR · DS_DEPTH_ON_STENCIL_NOTEQUAL_KEEP) (엔진 기본, `LoadEngineAssets()`가 로드) + EX)DepthStencilState.json
│   ├── BlendState/                   # BlendState JSON — BS_DEFAULT / BS_ADD / BS_FX_ALPHA(Effect 전용) / **BS_PREMULT_ALPHA**(신규, UI Canvas 합성용 Premultiplied Alpha) (엔진 기본, `LoadEngineAssets()`가 로드) + EX)BlendState.json
│   ├── RasterizerState/              # RasterizerState JSON — RS_SOLID · RS_WIREFRM · RS_CULLBACK · RS_CULLFRONT · RS_WIRECULLBACK · RS_WIRECULLFRONT + 각각의 `_FCCW` 12종 (엔진 기본, `LoadEngineAssets()`가 로드)
│   ├── SamplerState/                 # SamplerState JSON 38종 — `Filter_<Point|Bi_Linear|Tri_Linear|Anistropy_Linear>_Sampler_<주소모드>` 36종 + `Filter_Shadow_Comparison_Sampler` + `Filter_Tri_Linear_Sampler_SphereMap`(U `WRAP` · V `CLAMP`) (엔진 기본, `LoadEngineAssets()`가 로드)
│   ├── DepthStencilArray/            # DepthStencil Array JSON — EX)DepthStencilArray.json(예시) + DefaultShadowMap.json(신규, `4×4` 더미, `LoadEngineAssets()`가 로드 — [Cascade Shadow Map](#cascade-shadow-map-csm)). CSM 본체는 코드에서 생성
│   ├── BuiltIn/                      # 엔진 소유 Built-In 에셋 (`LoadBuiltIn*`, 엔진 에셋 루트 고정)
│   │   ├── StaticMesh/               #   Quad2D_Mesh.json (정점 배열이 JSON에 직접 들어 있음)
│   │   ├── Shader/ · ShaderResource/ #   DefaultQuad2D Vertex/Pixel Shader (JSON + HLSL 소스)
│   │   ├── RenderTarget/             #   MeshRenderPass-RT-BuiltIn · GizmoRenderPass-RT-BuiltIn · PostProcessRenderPass-RT-BuiltIn · DefaultPlanarReflectionRenderTarget (+ EX 예시)
│   │   ├── DepthStencil/             #   BackBufferDepthStencil · CustomDepthStencil · DefaultPlanarReflectionDepthStencil (+ EX 예시)
│   │   ├── DepthStencilState/ · BlendState/ · Material/  #   EX 예시 · DefaultQuad2DMaterial.json (현재 로드하지 않음)
│   ├── Shader/                       # 셰이더 등록 JSON (Name · Path · InputLayout) — Default* · DefaultGizmo* · NormalDebug* · DefaultSkyBoxQuad* · DefaultPBRPixelShader · IBL*PixelShader(3종) · DefaultOcean*
│   └── ShaderResource/               # HLSL 소스와 컴파일 결과(bin/)
│       ├── DefaultVertexShader.vsh   # 기본 Mesh VS (WVP 변환, 노멀 · posv를 View 공간으로 변환해 PS로 전달)
│       ├── DefaultPixelShader.psh    # 기본 Mesh PS (PixelLight.hlsli의 CalculateLight, 정점 색 × 라이트 × 텍스처 t0/s0, SV_IsFrontFace로 뒷면 노멀 반전)
│       ├── VertexLight.hlsli         # Light 상수 버퍼(b2 · b3) + Directional/Point 계산 — Per-Vertex 경로(현재 비활성, include 주석 처리됨)
│       ├── PixelLight.hlsli          # Light 상수 버퍼(b2 · b3) + Directional/Point 계산 — Per-Pixel 경로(현재 활성)
│       ├── LambertLight.hlsli        # LambertLight() 계산 함수 (Lambert, max(dot(N,L),0))
│       ├── SpecularBlinPhong.hlsli   # SpecularBlinPhongLight() 계산 함수
│       ├── BumpMapping.hlsli         # CalculateBumpNormal() — Tangent Space 노멀 맵을 View 공간 노멀로 변환 (`NormalStrength` 인자)
│       ├── CascadeShadow.hlsli       # CalculateShadow() — Cascade Shadow Map 샘플링 (PS `b13` · `t123` · `s13`) + Shadow Position Distortion 4종 · CalculateHeightMapSelfShadow() ([셰이더](#셰이더--cascadeshadowhlsli))
│       ├── LightData.hlsli           # LIGHT 구조체 · LightConstBuffer(b2) — PixelLight.hlsli와 PBR.hlsli가 공유
│       ├── ShaderSlot.hlsli          # 엔진 예약 Register Slot 매크로(`CB_OBJECT` · `CB_INSTANCING` · `SB_MESH_MVP` · `SB_PBR_MATERIAL` …). C++ `FPShaderSlot.h`와 한 쌍
│       ├── MVPData.hlsli             # `MVPConstBuffer` 구조체 · `MeshMVPBuffer`(`t120`) · `FP_MVP_GLOBALS` 호환 전역(`LoadMVPGlobals`)
│       ├── PixelLightMaterialData.hlsli # MATERIAL 구조체 · MaterialConstBuffer(b3) — PixelLight.hlsli 전용 (LightData.hlsli와 같은 분리 패턴)
│       ├── PBR.hlsli                 # CalculatePBR() — **직접광만** 계산 (IBL · Planar Reflection은 IBL.hlsli · PlanarReflection.hlsli로 이동, include도 하지 않음). `LightData.hlsli` · `PBRMaterialData.hlsli`를 include ([PBR](#pbr-metallic--roughness))
│       ├── PBRMaterialData.hlsli     # PBR 공통 기반 계층 — MATERIAL 구조체 · MaterialConstBuffer(b3) · PBRSurfaceData · CalculateMaterialSurfaceData() · PBRWorldData/CalculatePBRWorldData()(F0 · 월드 노멀 · 뷰 방향). BumpMapping.hlsli를 include하며 PBR.hlsli · IBL.hlsli · PlanarReflection.hlsli가 공유 (PixelLightMaterialData.hlsli와는 멤버가 달라 별개 파일)
│       ├── IBL.hlsli                 # IBL 텍스처 선언 · 위경도 UV 변환 · GGX 샘플링 · CalculateSpecularIBL()(스펙큘러만 분리) · CalculateIBL() · CalculatePBRIBL() (PBR.hlsli에서 이동)
│       ├── PlanarReflection.hlsli    # PS 전용 — PlanarReflectionTex(t122)/Sampler(s12) + ClipPlanarReflectionConstBuffer(b12, ReflectionWeight · FresnelBias) · CalculatePlanarReflectionColor() · CalculatePBRPlanarReflection() (PBR.hlsli에서 이동) ([PBR 연동](#pbr-연동--planarreflectionhlsli--reflectionweight))
│       ├── DefaultPBRPixelShader.psh # 텍스처 없는 기본 PBR PS (VS는 DefaultVertexShader 재사용)
│       ├── IBLBRDFIntegration / IBLIrradianceConvolution / IBLPrefilterConvolution PixelShader.psh  # IBL 굽기용 PS (VS는 DefaultQuad2DVertexShader)
│       ├── OceanWave.hlsli           # Gerstner Wave 계산 + OceanConstructBuffer(b4) ([Ocean](#ocean-gerstner-wave))
│       ├── DefaultOceanVertexShader.vsh / DefaultOceanPixelShader.psh  # Ocean 기본 VS · PS
│       ├── DefaultGizmoVertexShader.vsh / DefaultGizmoPixelShader.psh  # Grid / Axis 기즈모용 (라이트 없음)
│       ├── DefaultShadowVertexShader.vsh  # Cascade Shadow 전용 VS — Position만 입력, 월드 좌표만 GS로 전달 (`ShadowRenderData.hlsli`의 `ShadowVSOutput`)
│       ├── DefaultShadowGeometryShader.gsh # Cascade Shadow 전용 GS 본체 (`[instance(CASCADE_COUNT)]` · `[maxvertexcount(3)]`, Cascade별 `LightViewProj` 적용)
│       ├── DefaultShadowCascadeGS1 ~ 8.gsh # `#define CASCADE_COUNT N` 후 위 본체를 include하는 **Cascade 수별 Variant** 8개 (런타임 컴파일 없이 미리 컴파일)
│       ├── ShadowRenderData.hlsli    # `MAX_CASCADE`(8) · `ShadowVSOutput` · `ShadowGSOutput`(`SV_RenderTargetArrayIndex`) — Shadow VS/GS 공용 구조체
│       ├── NormalDebugVertexShader.vsh / NormalDebugPixelShader.psh    # Normal Line용
│       ├── DefaultSkyBoxQuadVertexShader.vsh / DefaultSkyBoxQuadPixelShader.psh  # SkyBox용 (클립 공간 Quad → 월드 방향 uvw → TextureCube 샘플, [SkyBox](#skybox))
│       ├── DefaultPlanarReflectionVertexShader.vsh / DefaultPlanarReflectionPixelShader.psh  # 평면 반사 RT를 `ReflectionClip`(TEXCOORD4)으로 샘플링 ([Planar Reflection](#planar-reflection-평면-반사))
│       ├── NormalCalculate.hlsli     # TransformWorldNormal()
│       ├── DefaultShader.fx          # 참고용 (빌드 제외)
│       └── bin/                      # 빌드 시 생성: *.vso / *.pso (git 미추적)
└── Libraries/
    ├── DirectXTK/                    # SpriteBatch / SpriteFont / WIC · DDS TextureLoader
    ├── Ufbx/                         # FBX 로더 (ufbx.c / ufbx.h)
    └── nlohmann/                     # JSON (json.hpp)
```

### Runners/Runner

```text
Runners/Runner/
├── Main.cpp                    # main() → Runner::Run()
├── Runner.h / .cpp             # 엔진 구동 순서 호출
├── Runner.vcxproj              # Application + PackageReleaseGame 타깃
└── ReleaseGameProject.props    # GameProjectName / GameAssetDir 매크로
```

### Games/Release_Game/Tri_World

```text
Games/Release_Game/Tri_World/
├── Tri_World.vcxproj              # Static Library
├── GameProjectLoader.cpp          # ★ 엔진 Hook 함수 구현
├── GameMode.h / .cpp              # GameMode
├── GameController.h / .cpp        # 키 매핑 · Possess 전환 · 전역 토글 (메인 카메라 · 거울 캡처 카메라 투영 모드 토글 포함)
├── Player.h / .cpp                # Pawn (ToonLink + SpringArm + Camera)
├── Windmill.h / .cpp              # Pawn (풍차 몸체)
├── WindmillWing.h / .cpp          # Pawn (날개 1개, Socket 부착)
├── TripleWindmillWing.h / .cpp    # Pawn (날개 3단 체인)
├── TripleWingWindmill.h / .cpp    # Pawn (몸체 + 날개 3개 일체형)
├── Terrain.h / .cpp               # Actor (지형)
├── Tree.h / .cpp                  # Actor (나무)
├── Grid.h / .cpp                  # Actor (Gizmo Grid)
├── Axis.h / .cpp                  # Actor (Gizmo Axis)
├── ADirectionalLight.h / .cpp     # Actor (Directional Light, F7로 색 순환)
├── ATorchLight.h / .cpp           # Actor (Point Light + 구 + Emissive, 1번 키로 On/Off)
├── ABox.h / .cpp                  # Actor (계절 전환 테스트용 상자, 텍스처 4장 블렌딩)
├── AWall.h / .cpp                 # Actor (가림막 벽, Plane_StaticMesh + StencilRefValue 1 — [PostProcess](#postprocess-camera-단위) 데모)
├── ADwaf.h / .cpp                 # Pawn (Dwarf 캐릭터 모델, Specular Map · Bump Mapping 데모)
├── AMirror.h / .cpp               # Pawn (거울 — Plane + SpringArm + SceneCaptureComponent2D, RenderTarget을 샘플링)
├── AUtaTeapot.h / .cpp            # Actor (장식용 티포트, Environment Mapping 데모)
├── ASkyLight.h / .cpp             # Actor (FPSkyLightComponent만 가짐, 생성자에서 `DefaultSphereMap` 지정, `SetEnvironmentMap(이름)`으로 교체)
├── ASkyBox.h / .cpp               # Actor (SkyBoxQuad_StaticMesh 하나, 엔진 기본 SphereMap 배경, `SetEnvironmentMap(이름)`으로 교체 — [SkyBox](#skybox))
├── ALake.h / .cpp                 # Actor (호수 — Plane + `Lake_Material` + `FPPlanarReflectionComponent`, [Planar Reflection](#planar-reflection-평면-반사) 데모)
├── UI.h / .cpp                    # Actor (텍스트 UI)
└── Assets/
    ├── Font/            Consolas10.sfont, 굴림9k.sfont
    ├── Level/           TriWorld.json(`"class": "AMirror"` · `"AUtaTeapot"` · `"ASkyLight"` · `"ASkyBox"` · `"AWall"` · `"ALake"` 포함), ToonLink.json (현재 시작 레벨)
    ├── Model/           Box/ · Terrain/ · ToonLink/ · Tree/ · Windmill/ · UtaTeapot/   (*.fbx — Windmill은 Windmill.fbx 하나로 통합)
    ├── StaticMesh/      Box/ · Terrain/ · Tree/ · Windmill/ · ToonLink/ · UtaTeapot/   (*_StaticMesh.json, 60개. `AWall`은 공용 `Plane_StaticMesh`를 재사용해 새 파일 없음)
    ├── Material/        Box/ · Terrain/ · Tree/ · Windmill/ · ToonLink/ · Mirror/ · UtaTeapot/ · PostProcess/ · Lake/   (Mirror_Material.json — RenderTarget을 텍스처로 샘플링. PostProcessMaterial.json — [PostProcess](#postprocess-camera-단위))
    ├── Texture/         Box/ · Dwaf/ · Terrain/ · Tree/ · Windmill/ · ToonLink/ · SphereMap/ · CubeMap/ · UtaTeapot/   (*.json, 58개 — `CubeMap/`에 `uffizi_cross_dds.json` · `uffizi_cross_Mark_dds.json`. 둘 다 지금은 아무도 쓰지 않으며, `uffizi_cross_Mark_dds`는 로드도 하지 않음)
    ├── TextureResource/ Box/ · Dwaf/ · Terrain/ · Tree/ · Windmill/ · ToonLink/ · SphereMap/ · CubeMap/ · UtaTeapot/   (117개: png 50 · dds 36 · jpg 16 · bmp 12 · tga 3 — `CubeMap/`에 DDS 큐브맵 6종 · jpg 1)
    ├── RenderTarget/    Mirror_RenderTarget.json (512×512 RGBA8), Lake_RenderTarget.json (1024×1024 RGBA8, 호수 반사)
    ├── DepthStencil/    Mirror_DepthStencil.json (512×512 D24_S8_UINT), Lake_DepthStencil.json (1024×1024 D24_S8_UINT)
    ├── Shader/          TerrainVertexShader.json 등 9개            (셰이더 등록 JSON, `BoxPixelShader.json` · `DwarfPixelShader.json` · `ToonLinkPixelShader.json` · `MirrorPixelShader.json` · `PostProcessPixelShader.json` 추가)
    └── ShaderResource/  TerrainVertexShader.vsh · TerrainPixelShader.psh · TreePixelShader.psh · WindmillWingBody.psh · BoxPixelShader.psh · DwarfPixelShader.psh · ToonLinkPixelShader.psh · MirrorPixelShader.psh · PostProcessPixelShader.psh (+ bin/)
```

---

## 🏛 아키텍처

### 프로젝트 의존 관계

엔진과 게임은 **Static Library**, Runner만 **Application**입니다.
엔진은 게임 코드를 모르고, 게임이 구현한 Hook 함수를 **링크 타임**에 연결합니다.

```mermaid
flowchart LR
    subgraph EXE["Runner (Application)"]
        M["main()"] --> R["Runner::Run()"]
    end
    subgraph ENG["ForestPearlEngine (Static Library)"]
        E["ForestPearlEngine"]
        H["GameProjectLoader.h<br/>Hook 선언"]
    end
    subgraph GAME["Tri_World (Static Library)"]
        G["GameProjectLoader.cpp<br/>Hook 구현"]
        A["Actor / Pawn / Controller"]
    end
    R -->|"호출"| E
    E -->|"호출"| H
    H -. "링크 타임 결합" .-> G
    G -->|"Register / Load"| A
    A -->|"엔진 헤더 include"| ENG
```

### 객체 계층

```mermaid
classDiagram
    FPObject <|-- FPGameInstance
    FPObject <|-- FPWorld
    FPObject <|-- FPActor
    FPObject <|-- FPActorComponent
    FPObject <|-- FPMaterialInterface
    FPObject <|-- FPStreamableRenderAsset
    FPActor <|-- FPPawn
    FPActor <|-- FPAController
    FPActor <|-- FPAGameMode
    FPActorComponent <|-- FPSceneComponent
    FPActorComponent <|-- FPMovementComponent
    FPSceneComponent <|-- FPPrimitiveComponent
    FPSceneComponent <|-- FPSpringArmComponent
    FPPrimitiveComponent <|-- FPMeshComponent
    FPPrimitiveComponent <|-- FPCameraComponent
    FPPrimitiveComponent <|-- FPGizmoComponent
    FPPrimitiveComponent <|-- FPGizmoNormalLineComponent
    FPSceneComponent <|-- FPLightComponentBase
    FPLightComponentBase <|-- FPLightComponent
    FPLightComponent <|-- FPDirectionalLightComponent
    FPLightComponent <|-- FPLocalLightComponent
    FPLocalLightComponent <|-- FPPointLightComponent
    FPMeshComponent <|-- FPStaticMeshComponent
    FPGizmoComponent <|-- FPGizmoGridComponent
    FPGizmoComponent <|-- FPGizmoAxisComponent
    FPMaterialInterface <|-- FPMaterial
    FPStreamableRenderAsset <|-- FPStaticMesh
    FPStreamableRenderAsset <|-- FPTexture
    FPTexture <|-- FPTexture2D
    FPTexture <|-- FPTexture2DArray
```

`FPObject`는 `Outer` 포인터로 소유 체인을 형성합니다 (`Actor → World → GameInstance`).
어느 객체에서든 `GetWorld()`를 호출하면 Outer를 따라 올라가 `FPWorld`를 찾습니다.

### GameInstance SubSystem

`FPGameInstance`는 싱글톤이며, 게임 실행 중 하나만 존재해야 하는 시스템 23개를 배열로 보관합니다.
접근 방법은 모두 같습니다.

```cpp
FPAssetLoader* AssetLoader =
    static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
```

| SubSystem | Getter | 역할 |
|---|---|---|
| `FPGameTimer` | `GetGameTimer()` | `QueryPerformanceCounter` 기반. `DeltaTime()`(초), `DeltaTimeMS()`, `TotalTime()`, `Start/Stop/Reset` |
| `FPGameProjectClassRegistry` | `GetClassRegister()` | `Register<T>("이름")`, `Create("이름")`, `HasFactory("이름")`. 이름은 **클래스 이름과 동일**해야 함 ([등록 규칙](#클래스-등록-규칙)) |
| `FPInputSystem` | `GetInputSystem()` | Raw Input / XInput 수집, 입력 큐 |
| `FPAssetManager` | `GetAssetManager()` | Mesh · VertexBuffer(Position / Normal / Color / UV) · IndexBuffer · StaticMesh · **Texture** · **Material** · **GameSetting**(`FPGameSettingData`, 전역 1개) · Level · GameMode · Shader 저장소. `AllAssetDataCreate()`로 설명 데이터 → GPU 리소스 일괄 생성. Effect Instancing용 **StructuredBuffer**도 보관(`MakeStructuredBuffer` · `GetOrCreateStructuredBufferData` · `HasStructuredBufferData`). 이름 인자는 대부분 `const std::string&`로 받아 복사를 줄임. **Geometry Shader**(`LoadGeometryShader` · `MakeGeometryShader`)도 보관하며, **Device Lost 복구**용으로 GPU 리소스 데이터를 해제 · 재생성하는 `Release*Data` 계열과 `ReleaseAllAssetData` · `RecreateAllAssetData`를 가집니다([Device Lost 복구](#device-lost-복구)). |
| `FPAssetLoader` | `GetAssetLoader()` | **GameSetting JSON** / FBX / Level JSON / StaticMesh JSON / Texture JSON / **Material JSON** / Shader 로딩 (실제 GPU 리소스 생성은 `AllAssetDataCreate()`가 나중에 수행) |
| `FPMeshRenderProxyList` | `GetMeshRenderList()` | 메시 `RenderProxy` 등록/해제 |
| `FPGizmoRenderProxyList` | `GetGizmoRenderList()` | 기즈모 `GizmoRenderProxy` 등록/해제 |
| `FPMeshNormalRenderProxyList` | `GetNormalRenderList()` | Normal Line `NormalRenderProxy` 등록/해제 |
| `FPLightRenderProxyList` | `GetLightRenderList()` | 라이트 `FPLightRenderProxy` 등록/해제 |
| `FPTextRenderProxyList` | `GetTextRenderList()` | 텍스트 `UIContextProxy` 등록/해제 |
| `FPCameraRenderProxyList` | `GetCameraList()` | `CameraProxy` 등록/해제 |
| `FPSceneCaptureRenderProxyList` | `GetSceneCaptureList()` | `SceneCaptureProxy` 등록/해제. `FPSceneCaptureComponent2D` 등이 `RegistRenderList()`로 등록하며, `Renderer::CreateSceneCaptureList()`가 매 프레임 이 목록을 복사해 [SceneCapture 렌더 패스](#scenecapture--rendertarget-mirror-데모)를 돈다 |
| `FPSkyLightRenderProxyList` | `GetSkyLightRenderList()` | `FPSkyLightRenderProxy` 등록/해제. `FPSkyLightComponent`가 등록하며, `Renderer::CreateSkyLightRenderList()`가 매 프레임 복사해 [Environment Mapping](#environment-mapping-sky-light--sphere-map)에 쓴다. 여러 개가 등록돼도 매 프레임 첫 번째 항목만 실제로 적용됨 |
| `FPCascadeShadowRenderProxyList` | `GetCascadeShadowRenderList()` | `FPCascadeShadowRenderProxy` 등록/해제. `FPDirectionalLightComponent`가 생성자에서 등록하며, `Renderer::CreateCascadeShadowRenderList()`가 매 프레임 `CastShadow`인 항목만 복사해 [Cascade Shadow Map](#cascade-shadow-map-csm)에 씀 |
| `FPPlanarReflectionRenderProxyList` | `GetPlanarReflectionList()` | `PlanarReflectionProxy` 등록/해제 ([Planar Reflection](#planar-reflection-평면-반사)) |
| `FPOceanRenderProxyList` *(신규)* | `GetOceanRenderList()` | `OceanRenderProxy` 등록/해제. `FPOceanComponent`가 등록하며, `Renderer::CreateOceanRenderList()`가 매 프레임 복사 ([Ocean](#ocean-gerstner-wave)) |
| `FPCanvasRenderProxyList` *(신규)* | `GetCanvasRenderList()` | Screen Space **Root `FPCanvasPanel`** 등록/해제. `RegisterAsRootCanvas()` / `UnregisterAsRootCanvas()`가 호출하며, `Renderer::ScreenSpaceCanvasRenderPass`가 이 목록을 순회 ([UI 시스템](#ui-시스템-widget)) |
| `FPWidgetComponentRenderProxyList` *(신규)* | `GetWidgetComponentRenderList()` | `FPWidgetComponent` 등록/해제. **이 목록에만** 등록되며(일반 `MeshRenderList`와 중복 등록 금지), `Renderer::WorldSpaceWidgetRenderPass`가 순회 |
| `FPAudioSystem` *(신규)* | `GetAudioSystem()` | FMOD `System` 소유, 리스너 갱신 · 재생 Channel 관리. `FPGameInstance::Tick`이 World Tick 뒤에 `Update(DeltaTime)`을 호출 ([Audio 시스템](#-audio-시스템-fmod)) |
| `FPEffectSystemManager` *(신규)* | `GetEffectSystemManager()` | Custom `FPEffectSystem`을 **타입당 1개**만 만들어 소유. `GetOrCreate<T>()`(타입) · `GetOrCreate("이름")`(클래스 이름)로 처음 참조할 때 생성 + `Initialize()`. `FPGameInstance::Tick`이 `Update(DeltaTime)`, `OpenLevel`이 `Reset()`, `Finalize`가 `Finalize()`를 전체 System에 전달 ([Effect System](#effect-system-fpeffectsystem)) |
| `FPEffectRenderList` *(신규)* | `GetEffectRenderList()` | 이번 프레임에 그릴 Effect의 `FPEffectRenderData` 값 복사본 목록(`FPReusableRenderList`). 각 System이 `Submit()`(또는 `Acquire()`로 슬롯을 직접 채움)으로 넣고, `Renderer::EffectRenderPass`가 읽은 뒤 프레임 끝에 `Reset()`(저장 공간 유지) — 레벨 전환 때는 `Invalidate()`로 Material 참조까지 끊음 |
| `FPViewPortClient` | `GetViewPortClient()` | 예전 뷰포트 시스템의 객체. 생성은 되지만 지금은 `GetViewPortClient()`를 부르는 코드가 없음 ([뷰포트 시스템 제거](#뷰포트-시스템-제거)) |
| `FPGameProjectSetting` | `GetGameProjectSetting()` | 윈도우 클래스/타이틀, 창 크기(기본 960×600), 클라이언트 영역 크기, Aspect, **MSAA / AF / FullScreen**(`GameSetting.json`에서 `ProjectSetting()`이 읽어 채움) |

### 엔진 구성 요소 전체 목록

<details open>
<summary><b>코어 · 프레임워크</b></summary>

| 클래스 | 파일 | 설명 |
|---|---|---|
| `ForestPearlEngine` | `ForestPearlEngine.h/.cpp` | 엔진 싱글톤. 윈도우 생성, `WndProc`, 메시지 펌프, `PreInitialize / Initialize / GameLoop / Finalize`, GPU·모니터·VRAM 정보 조회 API, `SetZEnable` |
| `FPGameInstance` | `FPGameInstance.h/.cpp` | SubSystem 보관, `OpenLevel`, World 생명주기 전달 |
| `FPWorld` | `FPWorld.h/.cpp` | Level JSON으로 Actor 생성, `SpawnActor`, `GetController`, `GetAuthGameMode`, `GetGameTimer` |
| `FPAGameMode` | `FPAGameMode.h/.cpp` | `ControllerList`(클래스 이름)로 Controller 생성 후 Tick. 0번이 Player Controller |
| `FPAController` | `FPAController.h/.cpp` | `FPInputComponent` 소유, `Possess / UnPossess / GetPawn`, `AddYaw/Pitch/RollInput`(−180~180 정규화) |
| `FPObject` | `Object/Object.h` | `Outer`, `GetWorld()` |
| `FPActor` | `Object/Actor.h/.cpp` | `RootComponent`, `Initialize / BeginPlay / Tick`, `AttachToActor(Parent, Socket = "") / AttachToComponent(Parent, Socket = "") / DetachFromActor`, `SetRootComponent`, World Transform Get/Set |
| `FPPawn` | `Object/FPPawn.h/.cpp` | `PossessedBy / UnPossesed`, `GetController`, `AddControllerYaw/Pitch/RollInput` |
| `FPGameplayStatics` | `Utility/FPGameplayStatics.h/.cpp` | `GetActorOfClass`, `GetAllActorsOfClass`, `GetAllActors`. 클래스 이름은 `FPGameProjectClassRegistry::GetClassType()`이 돌려주는 `std::type_index`로 비교하며, 등록되지 않은 이름이면 `nullptr`을 반환 |
| `FPPathManager` | `Utility/FPPathManager.h/.cpp` | 구성(Debug/Release)에 따른 에셋 경로, `StringToWString` |
| `FPSystemTimer` | `Utility/FPSystemTimer.h/.cpp` | 프로파일링용 싱글톤. `StartProfileTimer()`가 `std::chrono::steady_clock`으로 시작 시각을 기록하고 발급한 `ProfileID`(`unsigned int`, 호출마다 증가)를 돌려주면, `EndProfileTimer(LogText, ProfileID)`가 경과 시간(ms)을 `LogText` 뒤에 붙여 `std::cout`으로 출력**(`FPLogSystem`을 거쳐 `Log.txt`에도 남음)한 뒤 그 항목을 지움. 여러 구간을 동시에 잴 수 있도록 `ProfileID`별로 시작 시각을 `unordered_map`에 보관. 결과를 쓰지 않고 `ProfileID`만 버리는 **`CancelProfileTimer(ProfileID)`**(신규, Start만 해두고 더 이상 쓰지 않게 된 타이머 정리용)도 추가됨 |
| `FPLogSystem` *(신규)* | `Utility/FPLogSystem.h/.cpp` | 파일 로그 싱글톤. 생성 시 exe와 같은 폴더에 `Log.txt`를 **새로 만들며**(매 실행마다 덮어씀), `Runner`의 `main()` 첫 줄에서 `Get()`으로 생성하면서 `std::cout` / `cerr` / `clog` / `wcout` / `wcerr`의 버퍼를 교체해, `MCLOG.h`를 포함한 모든 표준 스트림 출력이 콘솔과 `Log.txt`에 함께 남음. 줄마다 `"[YYYY-MM-DD HH:MM:SS] "`가 붙고 `std::mutex`로 보호되며, 문자열 출력과 줄바꿈마다 `flush`하므로 강제 종료해도 직전 출력까지 남음. 콘솔 없이 파일에만 남기려면 `WriteLog(LogText)` 사용. 파일 인코딩은 시스템 ANSI 코드 페이지(한글 Windows는 CP949) |
| `MCLOG` | `MCLOG.h` | `MCLOG(LogMC, "fmt %d", v)` → `Log: [Class::Func] 메시지` |

</details>

<details open>
<summary><b>수학 · 데이터 정의</b></summary>

| 타입 | 파일 | 설명 |
|---|---|---|
| `FPVector2/3/4` | `Define/FPMath.h` | 벡터. `FPVector3`는 `+ - *`, `Length`, `Normalize` |
| `FPQuaternion` | `Define/FPMath.h` | 사원수 곱, `ToEuler`, `Normalize` |
| `FPMatrix` | `Define/FPMath.h` | `DirectX::XMMATRIX` 래퍼. `*` 연산자. **행렬 함수는 자유 함수로 이동**: `MatrixInverse(M)` · `Transpose(M)` · `MatrixIdentity()` · `MatrixScaling(x,y,z)` · `MatrixTranslation(x,y,z)` · `MatrixOrthographicOffCenterLH(...)` · `MatrixReflect(Plane)`. 예전의 `FPMatrix::MatrixIdentity()` 같은 **멤버 · static 함수와 `M.Transpose()` · `M.MatrixInverse()`는 삭제**돼 `Transpose(M)`처럼 불러야 합니다 |
| `FPAABB` · `FPBoxSphereBounds` | `Define/FPMath.h` | `FPAABB{ Min, Max }`, `FPBoxSphereBounds{ Origin, BoxExtent(각 축 절반 길이), SphereRadius }` ([Bounds](#bounds-aabb--boxspherebounds)) |
| 함수 | `Define/FPMath.h` | `DegToRad / RadToDeg / Clamp`, `Rotate / Conjugate / Inverse / FromEuler / AngleAxis`, `NormalizeAxis`, `MatrtixTranslation / MatrixRotationQuaternion / MatrixScaling`, `PlaneFromPointNormal(Point, Normal)`(`FPVector4` 평면) · `MatrixReflect(Plane)`(반사 행렬), `MatrixLookAtLH / MatrixLookToLH / MatrixPerspectiveFovLH / MatrixOrthographicOffCenterLH` (카메라 투영 모드 전환에 사용) · Bounds: `TransformCoord(Point, M)`(w 나누기 포함) · `TransformBounds(Bounds, M)`(Box 8개 코너를 변환해 다시 감쌈) · `BoundsFromAABB(AABB)` · `CombineBounds(A, B)`(두 Box의 합집합) |
| `FTransform` | `FTransform.h` | Location, Rotation(Euler, Degree), QuaternionRotation, Scale + 각 행렬, `Right / Up / Forward`(예전 오타 `Foraward`가 **`Forward`로 수정됨**) |
| 정점 스트림 | `Define/FPDataDefine.h` | `POSITION_VERTEX`(12 byte) · `NORMAL_VERTEX`(12) · `COLOR_VERTEX`(16) · `UV_VERTEX`(8), 인덱스 `INDEX_16BIT` · `INDEX_32BIT`(삼각형 1개). `VERTEX`는 이들을 묶은 조립용 구조체 ([정점 스트림 분리와 Index Buffer](#정점-스트림-분리와-index-buffer)) |
| `Topology` | `Define/FPDataDefine.h` | `TRIANGLELIST`, `TRIANGLESTRIP`, `LINELIST` |
| 데이터 구조체 | `Define/FPDataDefine.h` | `FPMeshData`, `FPStaticMeshData`, `SOCKET_TRANSFORM`, `FPVertexBufferData`, `FPIndexBufferData`, `FPActorData` |
| `FInputValue` | `InputValue.h` | `X, Y, Z, bBool, Float` |

> 좌표계는 **왼손 좌표계, Y-Up, +Z 전방**입니다. 회전 벡터는 `{ Pitch(X), Yaw(Y), Roll(Z) }`이며 단위는 Degree입니다.

</details>

---

## 🔄 엔진 메인 루프

### 진입점

```cpp
// Runners/Runner/Runner.cpp
void Runner::Run()
{
    ForestPearlEngine& FPEngine = ForestPearlEngine::GetGameEngine();

    if (!FPEngine.PreInitialize())    return;   // 부팅 (PreLoad 까지)
    if (!FPEngine.AssetLoadingLoop()) return;   // 비동기 Asset Loading + Loading Screen
    if (!FPEngine.Initialize())       return;   // 레벨 시작
    FPEngine.GameLoop();                        // 메인 루프
    FPEngine.Finalize();                     // 종료
}
```

> [!NOTE]
> 실제 `Runner.cpp`는 `PreInitialize()` 호출 구간을 `FPSystemTimer::StartProfileTimer()` / `EndProfileTimer("[Runner] 엔진 PreInitializer Time : ", ProfileID)`로 감싸 걸린 시간(ms)을 `std::cout`에 출력합니다. `PreInitialize()` 내부도 `FPGameInstance::Get()` · `RegistProjectName()` · `ProjectSetting()` · `CreateFPEWindow` · `RegisterFPRawInputDevices` · `RenderDevice` 생성 · `Render` 생성 · `RegistProjectName()` · `LoadEngineAssets()` · `LoadClassRegist()` · `LoadAssets()` · `AllAssetDataCreate()` 각 단계를 `"[ForestPearlEngine] 단계 : "` 꼴로 개별 프로파일링합니다. `AllAssetDataCreate()`도 Mesh Buffer · Vertex/Pixel Shader · RenderTarget · DepthStencil · Texture · (Texture Array) · BlendState · RasterizerState · SamplerState · FBX Load(`LoadFbxData` 호출마다 1개씩 추가) 등 자산 종류별로 `"[FPAssetManager] 단계 : "`로 나눠 찍습니다 — 모두 부팅 과정을 프로파일링하기 위한 로그이며 엔진의 부팅 순서나 동작에는 영향을 주지 않습니다 ([`FPSystemTimer`](#엔진-구성-요소-전체-목록)).

### 부팅 순서

```mermaid
sequenceDiagram
    participant Run as Runner
    participant Eng as ForestPearlEngine
    participant Game as Game Hook
    participant GI as FPGameInstance
    participant Ren as Renderer

    Run->>Eng: PreInitialize()
    Eng->>GI: Get() - SubSystem 23개 생성
    Eng->>Game: RegistProjectName() - Project 이름 하드코딩(FPPathManager) + GameProject.json 로드 (GameSetting · StartLevel)
    Note over Eng: CreateFPEWindow()<br/>Raw Input 등록
    Eng->>Ren: InitializeRenderer(hwnd)
    Note over Eng: LoadEngineAssets() - Default Shader / Texture / Material(SkyBox · PBR · Ocean 포함) / DepthStencilState / BlendState / RasterizerState / SamplerState(38종) / Built-In(Quad2D · RenderTarget · BackBufferDepthStencil)
    Eng->>Game: LoadClassRegist()
    Eng->>Game: LoadAssets() - GameAssets.json 은 읽어서 보관만 함 (Asset 등록 X)
    Eng->>GI: FPAudioSystem::Initialize() - FMOD 초기화 (Sound Asset 생성보다 먼저)
    Eng->>GI: FPAssetLoadingSystem::Initialize() - GameProject.json 의 Loading 설정
    Note over Eng: PreLoad() - Engine · Game PreLoad 그룹 등록 + GPU Resource 동기 생성<br/>(Loading Screen 에 필요한 Quad2D · Shader · State · Material)

    Run->>Eng: AssetLoadingLoop()
    Note over Eng: Main : MessagePump · Tick(Manifest 등록 · FBX 수신 · GPU 생성, 프레임당 제한 시간) · LoadingScreenRenderPass · Present<br/>Worker : FBX 읽기 · 삼각형화 · Tangent · 중복 정점 제거 · BoundingBox
    Eng->>Ren: BakeBRDFLUT() - Loading 완료 뒤 IBL용 BRDF LUT를 한 번만 구움

    Run->>Eng: Initialize()
    Eng->>GI: OpenLevel(StartLevel) - GameProject.json 의 StartLevel - GameMode / Actor 생성
    Eng->>GI: Initialize() - GameMode, Actor 순
    Eng->>GI: BeginPlay() - GameMode, Actor 순

    Run->>Eng: GameLoop()
    Run->>Eng: Finalize()
```

| 단계 | 함수 | 내용 |
|:-:|---|---|
| 1 | `PreInitialize()` | GameInstance 생성 → `RegistProjectName()`(`FPPathManager::Initialize("<이름>")` + `LoadGameProject("GameProject.json")` — GameSetting · StartLevel) → `GameProjectSetting->ProjectSetting()`(창 크기/MSAA/AF/전체화면 반영) → 윈도우 생성 → Raw Input 등록 → `RenderDevice->SetMSAA/SetAF()` → Renderer 초기화(스왑체인·깊이버퍼가 이 MSAA 값으로 생성) → 엔진 에셋 로드(`BlendState` JSON 포함 — Blend State 객체는 `AllAssetDataCreate()`가 만듦) → `LoadClassRegist()` → `LoadAssets()` → `AssetManager->AllAssetDataCreate()` → `Render->BakeBRDFLUT()`([IBL](#ibl-image-based-lighting)) |
| 1.5 | `AssetLoadingLoop()` | PreLoad 이후 나머지 Asset 을 비동기로 Loading 하는 동안 Loading Screen 을 반복 출력. 완료되면 `BakeBRDFLUT()`. 실패 · 취소(창 닫기) 시 `false` 를 돌려 `Initialize()` / `GameLoop()` 를 실행하지 않음 ([비동기 Asset Loading](#비동기-asset-loading)) |
| 2 | `Initialize()` | `OpenLevel(FPAssetManager::GetStartLevelName())`(`GameProject.json`의 `StartLevel`) → `World::Initialize()` → `World::BeginPlay()` |
| 3 | `GameLoop()` | 아래 프레임 루프 |
| 4 | `Finalize()` | `World::Finalize()`(Actor 삭제) → `Renderer::Finalize()` |

`FPWorld::OpenLevel`은 Level JSON의 `gamemode` 문자열로 GameMode를 만들고, `actors` 배열의 각 항목을 `ClassRegistry`로 생성해 이름과 Transform을 적용합니다.

> [!IMPORTANT]
> `LoadAssets()`까지는 `Load*()` 함수들이 JSON · FBX를 읽어 **설명 데이터**(`FPTextureInfo` / `FPMaterialData` / `FPStaticMeshData` / `FPVertexShaderData` 등)만 `FPAssetManager`에 쌓아 둡니다. 실제 텍스처 SRV · FBX 메시 버퍼 · 셰이더 바이트코드 같은 **GPU 리소스**는 그 뒤 `AssetManager->AllAssetDataCreate()`가 한 번에 순서대로(Texture → FBX → Mesh Buffer → Vertex/Pixel Shader) 생성합니다. 따라서 `LoadAssets()` 안에서는 **Texture → Material → StaticMesh** 순서로만 호출하면 되고(에셋 사이의 상호 참조는 이름으로만 걸어 둡니다), FBX·셰이더 로드 순서를 신경 쓸 필요가 없습니다.

### 프레임 루프

```cpp
// Engine/ForestPearlEngine/ForestPearlEngine.cpp
void ForestPearlEngine::GameLoop()
{
    unsigned int RenderedLevelSerial = FPGameInstance::Get().GetLevelSerial();

    while (bEngineLoop)
    {
        if (!MessagePump()) break;      // ① Windows 메시지

        if (RenderDevice->ApplyRecoveryRequest()) Recovery.AttemptCount = 0;   // Debug용 강제 Device 복구 요청

        if (RenderDevice->IsDeviceLost())   // 이전 프레임의 Present에서 감지된 Device 소실을 프레임 사이에서 복구
        {
            if (!RecoverDevice()) { Sleep(100); continue; }   // 실패하면 게임 로직 · 렌더링을 건너뛰고 잠시 뒤 재시도
        }

        ApplyPendingResize();
        if (RenderDevice->IsDeviceLost()) continue;

        FPGameInstance::Get().Tick();   // ② 게임 로직

        //Level이 바뀌었으면(OpenLevel 호출) 이전 Level 객체를 참조하던 RenderData를 모두 무효화
        if (RenderedLevelSerial != FPGameInstance::Get().GetLevelSerial())
        {
            RenderedLevelSerial = FPGameInstance::Get().GetLevelSerial();
            Render->InvalidateRenderLists();
        }

        //Ocean Tile Pool : Actor Tick이 모두 끝난 최종 위치 기준으로 Tile 재배치 (Render List 수집 이전)
        OceanRenderList->UpdateTilePools();

        Render->CreateCamList();        // ③ Render List 생성 (모두 FPReusableRenderList 재사용)
        Render->CreatePostProcessList();   // 활성 카메라 중 PostProcess Material이 걸린 것만
        Render->CreateLightRenderList();   // CreateMeshRenderList보다 먼저
        Render->CreateSkyLightRenderList();
        Render->UpdateGlobalLightingData(); // Light · SkyLight 목록을 PBR IBL 등 전역 셰이딩 데이터로 정리
        Render->CreateMeshRenderList();
        Render->CreateDecalRenderList();
        Render->CreateOceanRenderList();   // Light · SkyLight 목록을 사용
        Render->CreateGizmoRenderList();
        Render->CreateNormalRenderList();
        Render->CreateUIRenderList();
        Render->CreateSceneCaptureList();  // RenderTarget에 비추는 가상 카메라 목록
        Render->CreatePlanarReflectionList();
        Render->CreateCascadeShadowRenderList();  // CastShadow인 Directional Light의 그림자 설정
        Render->CreateCameraVisibleMeshLists();   // Frustum Culling : Depth PrePass · MeshRenderPass가 재사용
        EffectSystemManager->CollectRenderData(*EffectRenderList);  // 활성 Effect의 FPEffectRenderData 제출 (영구 목록이 아니라 매 프레임 새로 채움)

        Render->ClearDepthStencil();    // ④ Render Pass — 백버퍼 + 등록된 모든 DepthStencil을 미리 Clear
        Render->IBLBakeRenderPass();    // 대기 중인 IBL 굽기 요청 처리 (없으면 즉시 return)
        Render->PreDepthStencilRenderPass();  // Opaque 메시만 깊이 선기록(PS 없음) + CustomDepthStencil — SceneCapture보다 먼저
        Render->SceneCaptureRenderPass();  // Mesh Pass보다 반드시 먼저: 거울 등의 RenderTarget을 이번 프레임 안에 채워 둠
        Render->MeshRenderPass();          // Built-In RT에 그린 뒤 Quad2DRenderPass로 백버퍼에 합성
        Render->WorldSpaceWidgetRenderPass();  // FPWidgetComponent의 Canvas를 RT에 그린 뒤 카메라마다 World Space Quad로 SceneRenderTarget에 합성 (없으면 return)
        Render->BloomRenderPass();         // WorldSpaceWidget까지 그려진 Scene RT에 Bloom 적용
        Render->PostProcessRenderPass();   // Mesh RT -> PostProcess Material -> PostProcess RT -> Quad2D로 백버퍼 합성 (없으면 즉시 return)
        Render->GizmoRenderPass();         // Mesh RT 또는 PostProcess RT(SceneRenderTarget)에 기즈모를 이어 그리고 다시 Quad2D 합성
        Render->NormalRenderPass();     // bNormal(F6)이 꺼져 있으면 즉시 return
        Render->UIRenderPass();         // 내부에서 ScreenSpaceCanvasRenderPass(Root Canvas 합성)를 먼저 호출한 뒤 텍스트를 그림
        Render->RenderTargetPresent();

        CountStableFrame();
        EffectRenderList->Reset();      // 모든 Pass가 끝났으니 Effect 유효 개수만 초기화 (EffectSystem 내부 시뮬레이션에는 영향 없음)
        Render->LogRenderListStats();   // RenderList 사용량 Log (SetRenderListStatsLog(true)일 때만 약 60프레임마다)
    }
}
```

```mermaid
flowchart TD
    A["① MessagePump<br/>PeekMessage 루프"] -->|"WM_QUIT"| Z["루프 종료"]
    A --> B["② FPGameInstance::Tick"]
    B --> B1["InputSystem::TickInputSystem<br/>Pressed 이벤트 생성 + 게임패드 폴링"]
    B1 --> B2["GameTimer::Tick<br/>DeltaTime 갱신"]
    B2 --> B3["World::Tick<br/>(Tick 중 OpenLevel 호출은 Tick 이후로 미룸)"]
    B3 --> B4["GameMode::Tick → Controller::Tick<br/>입력 큐 처리, ControlRotation 적용"]
    B4 --> B5["모든 Actor::Tick<br/>RootComponent::Tick 재귀 - 행렬 갱신"]
    B5 --> B6["EffectSystemManager::Update<br/>등록된 모든 EffectSystem 시뮬레이션"]
    B6 --> LS{"LevelSerial 변경?"}
    LS -->|"Yes"| INV["Render::InvalidateRenderLists<br/>이전 Level을 참조하던 RenderData 무효화"]
    LS -->|"No"| R
    INV --> R["③ Render List 생성<br/>Cam · PostProcess · Light · SkyLight · Mesh · Decal · Ocean · Gizmo · Normal · UI · SceneCapture · PlanarReflection · CascadeShadow · CameraVisibleMeshLists<br/>+ EffectSystemManager::CollectRenderData"]
    R --> C["④ ClearDepthStencil<br/>백버퍼 + 모든 DepthStencil Clear"]
    C --> IBL["IBLBakeRenderPass<br/>대기 중인 SphereMap의 Irradiance · Prefiltered Map 굽기"]
    IBL --> PD["PreDepthStencilRenderPass<br/>Opaque 메시 깊이 선기록 + CustomDepthStencil"]
    PD --> SC["SceneCaptureRenderPass<br/>RenderTarget에 씬을 미리 그려 둠(거울 등)"]
    SC --> D["MeshRenderPass<br/>카메라마다 CSM 갱신 → Mesh RT에 그림 → Quad2D로 백버퍼 합성"]
    D --> W["WorldSpaceWidgetRenderPass<br/>FPWidgetComponent Quad를 SceneRenderTarget에 합성"]
    W --> BL["BloomRenderPass"]
    BL --> PP["PostProcessRenderPass<br/>PostProcess Material이 있으면 Mesh RT → PostProcess RT → Quad2D 합성"]
    PP --> G["GizmoRenderPass<br/>SceneRenderTarget(Mesh RT 또는 PostProcess RT)에 이어 그림 → Quad2D 합성"]
    G --> N["NormalRenderPass"]
    N --> E["UIRenderPass<br/>(내부에서 ScreenSpaceCanvasRenderPass 먼저 호출)"]
    E --> F["RenderTargetPresent - VSync<br/>이후 EffectRenderList::Reset + LogRenderListStats"]
    F --> A
```

**① 메시지 펌프** — 큐가 빌 때까지 `PeekMessage`로 처리합니다. `WndProc`이 처리하는 메시지는 다음과 같습니다.

| 메시지 | 처리 |
|---|---|
| `WM_NCCREATE` | `lpCreateParams`의 엔진 포인터를 `GWLP_USERDATA`에 저장 |
| `WM_INPUT` | `FPInputSystem::HandleRawInput` |
| `WM_ACTIVATE` | `FPInputSystem::ResetKeyStates` (포커스 전환 시 키 상태 초기화) |
| `WM_SIZE` | 창 크기 갱신 → `Renderer::ResizeRenderTarget` (스왑체인 · Built-In RenderTarget/DepthStencil 재생성) |
| `WM_DESTROY` | `PostQuitMessage(0)` |

**② 게임 로직** — 입력 → 시간 → 월드 순서로 갱신합니다. Controller가 Actor보다 먼저 Tick 되므로, 입력에 의한 이동이 같은 프레임의 행렬 계산에 반영됩니다. Actor Tick 도중 `FPGameInstance::OpenLevel()`을 호출하면(예: 게임 오버로 다음 레벨 전환) 그 자리에서 바로 World를 지우지 않고 **`PendingLevelName`에 적어 뒀다가 `World::Tick()`이 끝난 직후** 실제로 엽니다 — 순회 중인 Actor 목록이 중간에 지워지는 것을 막기 위함입니다. `OpenLevel()`은 호출마다 **`LevelSerial`**을 올리며, `ForestPearlEngine::GameLoop()`가 매 프레임 이 값을 확인해 바뀌었으면 `Render->InvalidateRenderLists()`로 이전 레벨을 참조하던 RenderData를 정리합니다.

**③ Render List 생성 · ④ Render Pass** — 게임 로직이 끝난 뒤 컴포넌트가 등록해 둔 목록을 값으로 복사하고, Pass 순서대로 그립니다 ([Render Pass](#render-pass) 참고).

> [!IMPORTANT]
> `FPActor::Tick()`이 `RootComponent->Tick()`을 호출해 트랜스폼 행렬을 계산합니다.
> 액터의 `Tick()`을 오버라이드할 때는 반드시 `__super::Tick()`을 호출해야 합니다.

`ForestPearlEngine::StopEngine()`을 호출하면 `bEngineLoop`가 `false`가 되어 루프가 끝납니다.

### Device Lost 복구

GPU 드라이버 재시작 · 장치 제거 등으로 Device가 사라져도 프로세스가 죽지 않고 이어서 그리도록, 소실을 **감지 → 해제 → 재생성**하는 경로가 추가됐습니다.

```mermaid
flowchart TD
    P["RenderTargetPresent<br/>Present 결과 확인"] -->|"DEVICE_REMOVED / DEVICE_RESET<br/>또는 GetDeviceRemovedReason 실패"| L["bDeviceLost = true · DeviceLostReason 기록<br/>로그: Device 소실 감지"]
    L --> G["다음 GameLoop 반복 앞부분<br/>IsDeviceLost()"]
    G --> R["ForestPearlEngine::RecoverDevice()"]
    R --> S1["ClearDeviceState → AssetManager::ReleaseAllAssetData"]
    S1 --> S2["Renderer::ReleaseDeviceResources<br/>폰트 해제 → 창 모드 전환 → Device · SwapChain 해제"]
    S2 --> S3["Renderer::RecreateDeviceResources(Hwnd)<br/>CreateDeviceResources 재사용"]
    S3 --> S4["AssetManager::RecreateAllAssetData<br/>GPU 에셋 재생성 + IBL 굽기 재요청"]
    S4 --> S5["Renderer::BakeBRDFLUT"]
    S5 --> OK["복구 성공 → 프레임 계속"]
    S3 -->|"실패"| F["false 반환 → Sleep(100) → 다음 반복에서 재시도"]
```

| 단계 | 내용 |
|---|---|
| 감지 | `RenderingDevice::RenderTargetPresent()`가 `Present` 결과를 받아 `DXGI_ERROR_DEVICE_REMOVED` · `DXGI_ERROR_DEVICE_RESET`이거나 `GetDeviceRemovedReason()` 자체가 실패하면 `bDeviceLost`와 `DeviceLostReason`을 기록합니다. 조회는 `IsDeviceLost()` · `GetDeviceLostReason()`, 복구 뒤에는 `ClearDeviceLost()` |
| 상태 정리 | `ClearDeviceState()`가 바인딩 상태를 비우고, `ReleaseDeviceResources()`가 Device 쪽 리소스를 해제합니다 |
| 에셋 해제 | `FPAssetManager::ReleaseAllAssetData()`가 GPU 리소스를 담은 데이터만 해제합니다 — `ReleaseMeshBufferData` · `ReleaseTextureData` · `ReleaseTextureArrayData` · `ReleaseShaderData`(Geometry Shader 포함) · `ReleaseRenderTargetData` · `ReleaseMipChainRenderTargetData` · `ReleaseDepthStencilData` · `ReleaseDepthStencilArrayData` · `ReleaseDepthStencilStateData` · `ReleaseBlendStateData` · `ReleaseRasterizerStateData` · `ReleaseSamplerStateData` · `ReleaseStructuredBufferData`(필요할 때 다시 생성). JSON에서 읽은 **설명 데이터와 FMOD 사운드는 그대로** 둡니다 |
| Device 재생성 | `Renderer::ReleaseDeviceResources()` → `RecreateDeviceResources(hwnd)`. 초기화와 복구가 같은 `CreateDeviceResources(hwnd)`를 씁니다. 폰트는 Device보다 먼저 해제하고, SwapChain은 창 모드로 되돌린 뒤 해제합니다. Adapter는 `ComPtr`로 관리하고 `Device.ReleaseAndGetAddressOf()`로 받아 누수를 막습니다 |
| 에셋 재생성 | `FPAssetManager::RecreateAllAssetData()`가 `AllAssetDataCreate`와 같은 순서로 다시 만들고(Ocean 메시 포함), SphereMap의 **IBL 굽기를 다시 요청**합니다. 이어서 `Renderer::BakeBRDFLUT()` |
| 측정 | `RecoverDevice()` 전체가 `FPSystemTimer`로 프로파일링됩니다 |

> 코드를 읽어 정리한 것이며 실제로 Device를 제거해 확인하지는 않았습니다. 복구 중에는 게임 로직(`FPGameInstance::Tick`)도 건너뛰므로 그동안 시간이 멈춘 것처럼 보일 수 있습니다.

---

## 🎨 렌더링 구조

### Engine과 Renderer의 관계

```mermaid
flowchart LR
    subgraph GAMESIDE["게임 로직 계층"]
        SM["FPStaticMeshComponent"]
        GZ["FPGizmoGridComponent<br/>FPGizmoAxisComponent"]
        NL["FPGizmoNormalLineComponent"]
        LT["FPDirectionalLightComponent"]
        CAM["FPCameraComponent"]
        TXT["FPTextComponent"]
    end
    subgraph LISTS["GameInstance SubSystem - 포인터 목록"]
        ML["FPMeshRenderProxyList<br/>RenderProxy"]
        GL["FPGizmoRenderProxyList<br/>GizmoRenderProxy"]
        CL["FPCameraRenderProxyList<br/>CameraProxy"]
        TL["FPTextRenderProxyList<br/>UIContextProxy"]
        NRL["FPMeshNormalRenderProxyList<br/>NormalRenderProxy"]
        LRL["FPLightRenderProxyList<br/>FPLightRenderProxy"]
    end
    subgraph RENDER["렌더링 계층"]
        RD["Renderer<br/>Create*List / *RenderPass"]
        DEV["RenderingDevice"]
        SF["ShaderFactory"]
    end
    SM -->|"등록"| ML
    GZ -->|"등록"| GL
    CAM -->|"등록"| CL
    TXT -->|"등록"| TL
    NL -->|"등록"| NRL
    LT -->|"등록"| LRL
    ML -->|"조회"| RD
    GL -->|"조회"| RD
    CL -->|"조회"| RD
    TL -->|"조회"| RD
    NRL -->|"조회"| RD
    LRL -->|"조회"| RD
    RD --> DEV
    SF --> DEV
    DEV --> D3D["Direct3D 11 / DXGI"]
```

- `ForestPearlEngine`이 `Renderer`와 `RenderingDevice`(싱글톤)를 소유하고, 매 프레임 **Render List 생성 → Render Pass → Present** 순서로 호출합니다.
- **게임 코드는 D3D를 직접 호출하지 않습니다.** 컴포넌트가 생성될 때 자신의 데이터를 가리키는 **포인터 묶음**(`RenderProxy` 등)을 목록에 등록하고, 소멸될 때 해제합니다.
- 등록된 항목은 컴포넌트 멤버의 **주소**를 담고 있으므로, 컴포넌트가 값을 바꾸면 별도 제출 과정 없이 다음 프레임에 반영됩니다.
- `Renderer`는 프레임마다 이 포인터 목록을 읽어 **값 복사본(스냅샷)** 인 Render List를 만들고, Render Pass는 그 복사본만 사용합니다.
- VertexBuffer, Shader, InputLayout 같은 GPU 리소스는 엔진 계층에서 `void*`로 다루고, `RenderingDevice` 내부에서만 D3D 타입으로 캐스팅합니다.
- `RenderingDevice`는 `Draw` · `DrawIndexed` · `DrawInstanced` · `DrawIndexedInstanced`가 호출될 때마다 `DrawCallCount`를 올리고, `RenderTargetPresent()`에서 `[RenderingDevice] Frame DrawCall Count = N`을 **매 프레임 콘솔에 출력**한 뒤 0으로 되돌립니다(Release 빌드에서도 출력). `SpriteBatch`(텍스트)가 내부에서 호출하는 Draw는 세지 않습니다. 이 카운트는 **Render Pass별로도** 집계됩니다. `Renderer`가 각 Pass 시작에서 `Device.SetCurrentRenderPass(FPRenderPassName::…)`(`FPRenderingCommon.h`의 이름 상수 — `Quad2DRenderPass` · `CascadeShadowMapMeshRenderPass` · `PlanarReflectionRenderPass` · `SceneCaptureRenderPass` · `EffectRenderPass` · `PreDepthStencilPass` · `CustomDepthStencilPass` · `SkyBoxRenderPass` · `Opaque/Masked/TranslucentRenderPass` · `ResolveDecalSceneDepth` · `DecalRenderPass` · `PlanarReflection…RenderPass` · `GizmoRenderPass` · `OceanRenderPass` · `NormalRenderPass` · `ScreenSpaceCanvasRenderPass` · `WorldSpaceWidgetRenderPass` · `BakeBRDFLUT` · `BakeIrradianceMap` · `BakePrefilteredMap` · `PostProcessRenderPass`)을 호출하면, 이후 Draw는 그 이름의 카운터(`DrawCallCountByRenderPass`, 기본 이름 `Unknown`)에 쌓입니다. `RenderTargetPresent()`는 총합 다음 줄부터 `[RenderingDevice]   - <Pass 이름> = N`을 한 줄씩 출력한 뒤 맵을 비웁니다. 이름은 문자열을 매번 만들지 않도록 `const static std::string`으로 캐시돼 있습니다(`FPRenderPassName` · `FPDefaultAssetName::RenderTarget_*`).

| 계층 | 클래스 | 책임 |
|---|---|---|
| 프레임 흐름 | `Renderer` | 초기화 순서, Render List 생성(스냅샷 · 정렬), Render Pass 실행, 상수 버퍼 갱신 호출, 폰트 출력, 리사이즈 |
| 디바이스 | `RenderingDevice` | Device / Context / SwapChain / RTV / DSV / State / Buffer 생성과 바인딩, 상수 버퍼 `Map` 갱신, 하드웨어 정보 |
| 셰이더 | `ShaderFactory` | `.vso` / `.pso` 로드, 런타임 컴파일, InputLayout 생성 |

### Render Pass

한 프레임의 렌더링은 **Render List 생성 → Clear → Render Pass 1 … N → Present** 로 구성됩니다.
Render Pass는 별도 클래스가 아니라 `Renderer`의 멤버 함수이며, **하나의 Pass는 하나의 Render List만 읽어 그립니다.**

```cpp
// Engine/ForestPearlEngine/ForestPearlEngine.cpp
void ForestPearlEngine::GameLoop()
{
    while (bEngineLoop)
    {
        if (!MessagePump()) break;          // ① Windows 메시지
        FPGameInstance::Get().Tick();       // ② 게임 로직

        Render->CreateCamList();            // ③ Render List 생성 (게임 로직이 끝난 뒤의 스냅샷)
        Render->CreatePostProcessList();    // PostProcess Material이 걸린 활성 카메라만
        Render->CreateLightRenderList();    // Mesh 목록이 Light 목록을 사용하므로 먼저 생성
        Render->CreateSkyLightRenderList();
        Render->CreateMeshRenderList();
        Render->CreateOceanRenderList();   // Light · SkyLight 목록을 사용
        Render->CreateGizmoRenderList();
        Render->CreateNormalRenderList();
        Render->CreateUIRenderList();
        Render->CreateSceneCaptureList();   // RenderTarget에 비추는 가상 카메라 목록
        Render->CreatePlanarReflectionList();
        Render->CreateCascadeShadowRenderList();  // CastShadow인 Directional Light의 그림자 설정
        EffectSystemManager->CollectRenderData(*EffectRenderList);  // 활성 Effect의 FPEffectRenderData 제출 (영구 목록이 아니라 매 프레임 새로 채움)

        Render->ClearDepthStencil();        // ④ Render Pass — 백버퍼 + 등록된 모든 DepthStencil Clear
        Render->IBLBakeRenderPass();        // IBL 굽기 요청이 있을 때만 동작
        Render->PreDepthStencilRenderPass();  // Opaque 깊이 Pre-Pass + CustomDepthStencil
        Render->SceneCaptureRenderPass();   // Mesh Pass보다 반드시 먼저
        Render->MeshRenderPass();          // Built-In RT에 그린 뒤 Quad2DRenderPass로 백버퍼에 합성
        Render->WorldSpaceWidgetRenderPass();  // FPWidgetComponent의 Canvas를 RT에 그린 뒤 카메라마다 World Space Quad로 SceneRenderTarget에 합성 (없으면 return)
        Render->PostProcessRenderPass();   // Mesh RT를 PostProcess Material로 그려 PostProcess RT에 → Quad2D로 백버퍼 합성
        Render->GizmoRenderPass();         // SceneRenderTarget(Mesh RT 또는 PostProcess RT)에 기즈모를 이어 그리고 다시 Quad2D 합성
        Render->NormalRenderPass();
        Render->ScreenSpaceCanvasRenderPass();  // Root Canvas → 자기 RT → 백버퍼에 Alpha Blend 합성
        Render->UIRenderPass();
        Render->RenderTargetPresent();
        EffectRenderList->Clear();      // 모든 Pass가 끝났으니 Effect 목록 비움 (EffectSystem 내부 시뮬레이션에는 영향 없음)
    }
}
```

```mermaid
flowchart LR
    T["Tick<br/>게임 로직 + EffectSystem Update"] --> L["Render List 생성<br/>Cam · PostProcess · Light · SkyLight · Mesh · Ocean · Gizmo · Normal · UI · SceneCapture · PlanarReflection · CascadeShadow<br/>+ EffectSystemManager::CollectRenderData"]
    L --> C["ClearDepthStencil"]
    C --> IBL["IBLBakeRenderPass"]
    IBL --> PD["PreDepthStencilRenderPass"]
    PD --> SC["SceneCaptureRenderPass"]
    SC --> P1["MeshRenderPass"]
    P1 --> WW["WorldSpaceWidgetRenderPass"]
    WW --> PP["PostProcessRenderPass"]
    PP --> P2["GizmoRenderPass"]
    P2 --> PN["NormalRenderPass"]
    PN --> CV2["ScreenSpaceCanvasRenderPass"]
    CV2 --> P3["UIRenderPass"]
    P3 --> PR["RenderTargetPresent"]
```

| Pass | 읽는 목록 | Topology | 반복 단위 | 상수 버퍼 | 정렬 |
|---|---|---|---|---|---|
| `IBLBakeRenderPass` *(신규)* | `FPAssetManager`의 IBL 굽기 대기 큐 | `TRIANGLESTRIP` | 요청 → Irradiance Quad 1번 + Prefiltered Mip마다 Quad 1번(6번) | Quad2D MVP(VS `b0`) · Prefilter Roughness(PS `b1`) | 없음. 큐가 비어 있으면 바로 끝남([IBL](#ibl-image-based-lighting)) |
| `PreDepthStencilRenderPass` | `OpaqueRenderList` | `TRIANGLELIST`(이 Pass가 직접 설정) | 카메라 → ① Pre-Depth(전체 Opaque) → ② CustomDepthStencil(`bCustomDepthStencil`인 것만) | VS 쪽 Object · Material 상수 버퍼 (**렌더 타깃 없음, PS 해제**, 시작 시 14개 슬롯 바인딩 + Letterbox 뷰포트 설정) | 카메라 거리 **앞→뒤**([Mesh 정렬](#mesh-정렬-카메라-거리)). 자세한 내용은 [Depth Pre-Pass](#depth-pre-pass) |
| `SceneCaptureRenderPass` | `SceneCaptureList` (스냅샷) × Sky · Opaque · Masked · Translucent 목록 | `TRIANGLELIST` | 캡처 항목 → 메시(전체, `HiddenActors`는 건너뜀) → 서브 메시 | Object(캡처의 View/Proj로 재계산) · Light · Material — `MeshRenderPass`와 동일한 바인딩 코드 재사용 | 없음. 각 캡처 항목을 순서대로 자신의 RenderTarget에 그리고 끝나면 바로 `Resolve` ([SceneCapture](#scenecapture--rendertarget-mirror-데모) 참고) |
| `MeshRenderPass` | Sky · Opaque · Masked · Translucent 목록 | `TRIANGLELIST` | 카메라 → 메시 → 서브 메시 (RenderTarget **하나**에 그림, 카메라마다 Resolve) | Object · **Light · Material** (Renderer가 구성, [Light · Normal](#per-pixel-light--normal-line)) | **서브 패스 순서(Sky → Opaque → Masked → Translucent)** 안에서 **카메라 거리 정렬**(Opaque · Masked 앞→뒤, Translucent 뒤→앞, Sky는 정렬 없음 — [Mesh 정렬](#mesh-정렬-카메라-거리)). Blend는 메시마다 Material의 [BlendState](#alpha-blend--blendstate), 끝에서 `BS_DEFAULT`로 복원. Rasterizer는 **메시마다** `SetRasterizerState(true, !TwoSided)` ([Two Sided](#two-sided-material)). 끝에서 `Quad2DRenderPass` 호출 ([RenderTarget 합성](#rendertarget-합성-quad2d--letterbox)) 카메라마다 `PlanarReflectionRenderPass` → **`UpdateCascadeShadowMaps`** 다음, Sky 뒤의 Opaque ~ Translucent를 **그림자를 지는 Directional Light 수만큼 반복**합니다([Cascade Shadow Map](#cascade-shadow-map-csm)) |
| `DecalRenderPass` *(신규, `MeshRenderPass` · `PlanarReflectionRenderPass` 안에서 호출)* | `DecalRenderList` | 공용 `DecalCube_Mesh`(Position 스트림만), `TRIANGLELIST` | 카메라(반사 View)마다 **Masked 이후 Translucent 이전에 1회만**(Shadow List 반복과 무관) → Decal 항목마다 `DrawDecalRenderItem` | Object(`b0`) · Light(PS `b2`) · SkyLight(PS `b1`) · Material(텍스처만, `Parameters`는 보통 비어 있음) · **Decal 전용(PS `b11`)** · Scene Depth(`t122`, MSAA면 `ResolveDecalSceneDepth`가 미리 1-Sample로 복사) · CSM(PS `b13`, Ocean과 같은 방식으로 Shadow List 첫 항목만 사용) | `RS_DECAL_CULLFRONT`(앞면 컬링 + `DepthClipEnable:false`) · `DS_DEPTH_OFF`(Depth Test/Write 모두 끔) · `BS_DECAL_ALPHA`(Straight Alpha 고정, Material의 BlendState 무시) — 목록이 비면 리소스 바인딩 없이 즉시 return ([Screen Space Decal](#screen-space-decal)) |
| `OceanRenderPass` *(신규, Mesh · SceneCapture Pass 안에서 호출)* | `OceanRenderList` | `TRIANGLELIST`(앞 서브 패스의 설정을 이어 씀) | 카메라(캡처)마다 Mesh 서브 패스가 모두 끝난 뒤 1회 → Ocean 항목마다 `DrawIndexed` | Object(VS · PS `b0`) · Light(PS `b2`) · SkyLight(PS `b1`) · Material · **Ocean(VS · PS `b4`)** · CSM(PS `b13`) | 없음 ([Ocean](#ocean-gerstner-wave)) |
| `EffectRenderPass` *(신규, `MeshRenderPass` 안에서 호출)* | `FPEffectRenderList` | `TRIANGLELIST`(앞 서브 패스의 설정을 이어 씀) | 카메라마다 Ocean 뒤에 1회 → 카메라 거리 뒤→앞으로 정렬한 뒤, 같은 Mesh/Material(`MeshBatchingKey`)이 연속으로 나오는 구간을 모아 `DrawIndexedInstancedMeshRenderItem`(`DS_DEPTH_WRITE_OFF`)으로 한 번에 그림 (GPU Instancing) | Instance별 `MVPConstBuffer` 배열(`t0`)과 `FXInstanceItem`(`Axis`/`Size`/`Color`) 배열(`t10`)을 StructuredBuffer로 VS · PS에 바인딩 (Batch당 최대 100개) | 카메라 거리 **뒤→앞**(`DistSq` 내림차순). Cascade Shadow · SceneCapture · 평면 반사에는 없음 ([Effect System](#effect-system-fpeffectsystem)) |
| `PlanarReflectionRenderPass(CamItem)` | `PlanarReflectionList` × Sky · Opaque · Masked · Translucent 목록(**`bUsePlanarForwardReflections`가 아닌** 메시) | `TRIANGLELIST` | 반사 항목 → 메시 → 서브 메시. `MeshRenderPass`의 **카메라마다 맨 앞**과 `SceneCaptureRenderPass`의 **캡처마다 맨 앞**에서 호출 | Object(반사 카메라 View로 재계산) · Light · Material, **VS `b13`에 Clip Plane 활성** | Sky → Opaque → Masked → Translucent (반사 카메라 기준 거리 정렬 — Opaque · Masked 앞→뒤, Translucent 뒤→앞). 끝에서 `Resolve`. [Planar Reflection](#planar-reflection-평면-반사) |
| `CascadeShadowMapRenderPass` (`UpdateCascadeShadowMaps`가 **Light마다 1번** 호출) | Opaque · Masked · Translucent 목록 중 `bCastShadow` 메시 | `TRIANGLELIST` | Light → 메시 (`CascadeShadowMap_N` **전체 슬라이스를 덮는 DSV 1개**(`ArrayDepthStencilView`)에, 컬러 RT 없이 · **PS 없음** · `DS_DEPTH_ON`, 뷰포트 = `ShadowResolution`²). VS `DefaultShadowVertexShader` → GS `DefaultShadowCascadeGS<CascadeCount>`가 삼각형을 Cascade 수만큼 복제 | Object(`FPShadowObjectConstBuffer`: `WorldMatrix` 64B, VS `b0`) · Cascade(`FPShadowCascadeConstBuffer`: `LightViewProj[8]` + `CascadeCount`, 528B, **GS `b0`**) | 없음. `MeshRenderPass`(카메라마다) · `PlanarReflectionRenderPass`(반사 항목마다) · `SceneCaptureRenderPass`(캡처마다)에서 매번 다시 그리고, 그 시점의 그리기가 끝나면 `ClearCascadeShadowMaps()`로 비움. 캐스터는 Light 위치(가장 가까운 Cascade 기준) 앞→뒤로 정렬해 그림 |
| `WorldSpaceWidgetRenderPass` *(신규)* | `WidgetComponentRenderList` (활성 `FPWidgetComponent`) × `CameraList` | `TRIANGLESTRIP` | ① 컴포넌트마다 `SetCanvasSize(DrawSize)` → `ArrangeChildren` → `CreateRenderData` → 자기 Canvas RT에 그림 ② 카메라마다 컴포넌트 Quad 1장 | Object(월드 행렬 · 카메라 View/Proj) · Material(`TexDiff` = Canvas RT) | **`SceneRenderTarget` + 백버퍼 DepthStencil**에 `DS_DEPTH_ON` · Cull 끔 · Letterbox 뷰포트로 그림(Quad2D 합성 없음 — 뒤이은 Pass의 Quad2D 합성에 실림). 목록이나 카메라가 비면 즉시 return |
| `PostProcessRenderPass` | `PostProcessList` (PostProcess Material이 걸린 활성 카메라) | `TRIANGLESTRIP` | PostProcess 항목 → Quad 1개(Material의 PS로 Mesh RT를 다시 그림) | Object(Quad2D MVP, VS · PS `b0`) · Material의 VS/PS 상수 버퍼 | 없음. 목록이 비어 있으면 **즉시 return**(Quad2D 호출도 안 함). 끝에서 `Quad2DRenderPass` 호출 — 자세한 내용은 [PostProcess](#postprocess-camera-단위) |
| `GizmoRenderPass` | `GizmoRenderList` | `LINELIST` | 카메라 → 기즈모 → 서브 메시 (`SceneRenderTarget`에 Clear 없이) | Object · Material | `Priority` 오름차순. 끝에서 `Quad2DRenderPass` 호출 |
| `NormalRenderPass` | `NormalRenderList` | `LINELIST` (`DrawInstanced`) | 카메라 → 메시 → 서브 메시 (**백버퍼에 직접**, Letterbox 뷰포트) | Object · **Normal Matrix** | 없음 (`bNormal`이 `true`일 때만 실행) |
| `ScreenSpaceCanvasRenderPass` *(신규)* | `CanvasRenderList` (Root `FPCanvasPanel`) | `TRIANGLESTRIP` | ① Root마다 자기 Canvas RT에 그림(중첩 Canvas는 하위 RT를 먼저 그려 Quad로 합성) ② Root RT를 **백버퍼에** `BS_PREMULT_ALPHA`로 합성(`CompositeCanvasToBackBuffer`) | Object(`MakeQuad2DMVP`) · Material · `UIConstantBuffer`(TintColor · Opacity) | 백버퍼에 직접, 전체 화면. Canvas가 없으면 즉시 return |
| `UIRenderPass` | `UIRenderList` | (SpriteBatch) | 텍스트 (**백버퍼에 직접**, 전체 화면 뷰포트) | 사용 안 함 | `Priority` 오름차순 |
| `Quad2DRenderPass` | (목록 없음 — 인자로 받은 RenderTarget) | `TRIANGLESTRIP` | Quad 1개 | Object(정사영 MVP, VS · PS `b0`) | Pass가 아니라 **Mesh · Gizmo Pass가 끝에서 호출하는 함수** (게임 루프에서 직접 호출하지 않음) |

- 모든 Pass는 시작할 때 VS / PS 상수 버퍼 14개를 바인딩합니다 ([상수 버퍼](#상수-버퍼)).
- `MeshRenderPass` · `GizmoRenderPass` · `NormalRenderPass`는 시작할 때 Depth Stencil State(`SetZEnable`), Rasterizer State(`SetbFill` / `SetbCull`), Topology를 지정합니다.
- Render List 생성 단계에서 **비활성(`Active = false`) 항목은 제외**됩니다. 따라서 Pass 안에서는 활성 여부를 다시 검사하지 않습니다.
- Render List는 **게임 로직(`Tick`)이 모두 끝난 시점의 값**을 복사합니다. 그려지는 값은 항상 그 프레임 `Tick`의 결과입니다.

| Render List 생성 함수 | 하는 일 |
|---|---|
| `CreateCamList` | `Active`인 카메라만 복사 (Location · Rotation · Scale · View · Projection). 이전의 ViewPort 첨부 · `TripleCam` 분기는 삭제됨 · Projection 설정(`Fov` · `Aspect` · `Zn` · `Zf` · `ProjectionMode` · `OrthoWidth`)도 복사 — CSM의 Cascade 절두체 계산용 |
| `CreatePostProcessList` | 카메라 목록을 다시 순회해 `Active`이고 `PostProcessMaterial`(포인터)이 `nullptr`이 아닌 것만 `PostProcessItem{Material}`로 복사. `FPCameraComponent::SetPostProcessMaterial`을 부르지 않은 카메라는 대상에서 빠짐 |
| `CreateMeshRenderList` | `Active`인 `RenderProxy`을 값으로 복사(Transform · 셰이더 이름)하고, **활성 라이트 최대 64개를 `LightItem` 하나로 묶어** **Material의 VS · PS 상수 버퍼 데이터(리플렉션으로 만들어진 `MaterialConstBuffer` 등)와 텍스처 · 샘플러 목록(`Resources` / `Samplers`)을 값으로 복사**한 뒤 Light 블록을 슬롯 2(`b2`)에 추가 등록. Directional은 메시의 Local 방향으로 변환하고, Point는 월드 위치를 함께 전달. 각 항목을 `bIsSky`(→ `SkyBoxRenderList`) 또는 `Detail`(`Opaque` / `Masked` / `Translucent`)에 따라 **4개 목록 중 하나**에 넣고, **여기서는 정렬하지 않음**(`Priority` 삭제 — 각 Pass가 그릴 때 [카메라 거리로 정렬](#mesh-정렬-카메라-거리)). `RenderProxy::Bounds`(로컬 Bounds)도 값으로 복사 |
| `CreateOceanRenderList` *(신규)* | `Active`인 `OceanRenderProxy`를 값으로 복사(Transform · 셰이더 · Material 상수 버퍼 · Resources · Samplers · `OceanConstructBuffer`)하고, Light 블록(PS `b2`)과 첫 번째 SkyLight 데이터(PS `b1`)를 추가 |
| `CreateLightRenderList` | `Active`인 라이트를 값으로 복사 (LightType · Direction · Range · Strength · Diffuse · Ambient · Specular · Attenuation · LightColor · Transform) |
| `CreateGizmoRenderList` | `GizmoRenderProxy`에 대해 동일 |
| `CreateNormalRenderList` | `Active`인 `NormalRenderProxy`을 복사하고, 오브젝트마다 **Normal Matrix**(`transpose(inverse(World))`)와 `NormalLength`를 VS 상수 버퍼 슬롯 2(`b2`)로 등록. World 행렬식이 0이거나 비정상이면 해당 항목 제외 |
| `CreateUIRenderList` | `active`인 텍스트만 복사. 정렬은 `UIRenderPass`가 `SortUIIndexByPriority`(인덱스 배열)로 수행 — `Priority` 오름차순이라 결과 순서는 이전과 같음 |
| `CreateSceneCaptureList` | `Active`이고 `CaptureThisFrame`인 `SceneCaptureProxy`만 값으로 복사(Location · Rotation · Scale · View · Projection · RenderTarget · DepthStencil · HiddenActors). 복사한 뒤 `CaptureThisFrame`을 `CaptureEveryFrame` 값으로 되돌려, 1회성 `CaptureScene()` 호출은 그 프레임에만 캡처되게 함 Projection 설정(`Fov` · `Aspect` · `Zn` · `Zf` · `ProjectionMode` · `OrthoWidth`)도 함께 복사 |
| `CreateCascadeShadowRenderList` | `FPCascadeShadowRenderProxyList`를 순회해 **`CastShadow`가 `true`인 항목만** `RenderingData::FPCascadeShadowRenderItem`(Direction · CascadeCount · ShadowResolution · DynamicShadowDistance · CascadeSplitLambda · CascadeTransitionFraction · ShadowDistanceFadeoutFraction · ShadowBias · ShadowSlopeBias · DistanceMargin · CascadeShadowMapName)으로 복사 |

#### ⚠️ Render Pass 초기화가 불안정합니다

현재 Render Pass에는 **공통 초기화(Begin) · 종료(End) 단계가 없습니다.** 각 Pass가 자기 함수 맨 앞에서 필요한 상태를 직접 지정하는 방식이며, 이 코드가 Pass마다 복사되어 있습니다. 어떤 상태를 누가 지정하는지가 Pass마다 다르고, 끝난 뒤 상태를 되돌리는 곳도 없어서 **Pass를 추가하거나 순서를 바꾸면 이전 Pass의 상태가 남아 결과가 달라질 수 있습니다.**

| 상태 | `SceneCaptureRenderPass` | `MeshRenderPass` | `GizmoRenderPass` | `NormalRenderPass` | `UIRenderPass` |
|---|:-:|:-:|:-:|:-:|:-:|
| 상수 버퍼 14개 바인딩 | ✔ | ✔ | ✔ | ✔ | ✔ (사용하지 않는데도 바인딩) |
| Depth Stencil State | ✔ (**서브 패스마다 고정**: Sky · Translucent `DS_DEPTH_WRITE_OFF`, Opaque · Masked `DS_DEPTH_ON`. `ZEnable`이 꺼지면 `DS_DEPTH_OFF`) | ✔ (**서브 패스마다 고정**: Sky · Translucent `DS_DEPTH_WRITE_OFF`, Opaque · Masked `DS_DEPTH_ON`. `ZEnable`이 꺼지면 `DS_DEPTH_OFF`) | ✔ (`ZEnable` → `DS_DEPTH_ON/OFF`, Pass 시작 시 1회) | ✔ (`ZEnable` → `DS_DEPTH_ON/OFF`, Pass 시작 시 1회) | ✘ |
| Rasterizer State | ✔ (**메시마다**: `bFill`, Cull = `!TwoSided`) | ✔ (**메시마다**: Fill **항상 Solid**, Cull = `!TwoSided`) | ✔ (`bFill` / `bCull`, Pass 시작 시 1회) | ✔ (`bFill` / `bCull`, Pass 시작 시 1회) | ✘ |
| Topology | `TRIANGLELIST` | `TRIANGLELIST` | `LINELIST` | `LINELIST` | ✘ |
| InputLayout · VS · PS | 항목마다 | 항목마다 | 항목마다 | 항목마다 | ✘ (SpriteBatch가 자체 지정) |
| Blend State · RTV / DSV | **✔** (**메시마다** Material의 `BlendState`, 기본 `BS_ADD`; 맨 앞에서 백버퍼 RTV/DSV 바인딩 후, 캡처 항목마다 그 캡처의 RTV/DSV로 다시 `OMSetRenderTargets`) | **✔** (**메시마다** Material의 `BlendState`, 기본 `BS_ADD` — [Alpha Blend · BlendState](#alpha-blend--blendstate); **Built-In RT + 백버퍼 DSV**를 바인딩하고 RT를 `ClearColor`로 Clear) | **✔** (같은 Built-In RT를 Clear 없이 다시 바인딩, Blend는 지정하지 않음) | ✘ (항상 백버퍼) | ✘ (항상 백버퍼) |
| 종료 시 상태 복원 | **✔** (Blend만 `BS_DEFAULT`로 복원) | **✔** (Blend만 `BS_DEFAULT`로 복원) | **✔** (Blend만 `BS_DEFAULT`로 복원, 끝에서 `Quad2DRenderPass`가 백버퍼를 바인딩) | ✘ | ✘ |

확인된 불안정 요소는 다음과 같습니다.

| 요소 | 내용 |
|---|---|
| **같은 초기화 코드가 Pass마다 복사됨** | 상수 버퍼 14개 바인딩, Depth / Rasterizer / Topology 설정, 슬롯 오프셋(`VS 2`, `PS 1`)과 MVP 상수 버퍼 계산이 Mesh · Gizmo · Normal에 거의 그대로 반복됩니다. 한 곳을 고치고 다른 곳을 놓치기 쉽습니다. 실제로 PS 뷰포트 슬롯 규칙이 Pass마다 달랐던 적이 있습니다. **`SceneCaptureRenderPass`는 메시 하나를 그리는 코드 전체(셰이더 바인딩 · 상수 버퍼 갱신 · 텍스처 · 정점 버퍼 5개 · `DrawIndexed`)를 `MeshRenderPass`와 거의 그대로 다시 적어 넣은 가장 큰 사례**입니다 — 다만 `RenderItem.View`/`Projection` 대신 그 캡처 항목의 `View`/`Projection`을 쓰고, `ActorName`이 `HiddenActors`에 있으면 건너뜁니다 |
| **주석과 실제 동작이 다름** | Gizmo · Normal Pass에도 "MeshRenderPass에서 …"라는 복사된 주석이 남아 있고, 슬롯 오프셋 값의 의미를 코드만으로 알 수 없습니다 |
| **UI Pass는 상태를 지정하지 않음** | Depth · Rasterizer · Topology를 설정하지 않고 `SpriteBatch::Begin()` / `End()`가 바꾸는 상태(Blend · Depth · Rasterizer · Sampler 등)를 그대로 둡니다. 엔진은 이를 복원하지 않으므로 **다음 프레임의 첫 Pass로 상태가 이어집니다.** Depth / Rasterizer / Blend는 Mesh Pass가 **메시를 그릴 때마다** 다시 지정하므로 보통 문제가 없지만, 그릴 메시가 하나도 없는 프레임에는 UI Pass가 남긴 상태가 그대로 이어집니다 |
| **Blend State는 `MeshRenderPass`/`SceneCaptureRenderPass`만 지정** | 두 Pass는 **메시마다** Material이 고른 Blend State를 `OMSetBlendState`로 걸고 끝나면 `BS_DEFAULT`로 되돌리지만, Gizmo · Normal · UI Pass는 Blend State를 전혀 건드리지 않습니다 ([Alpha Blend · BlendState](#alpha-blend--blendstate) 참고). Material에 이름을 안 적으면 **전 메시가 기본 `BS_ADD`로 그려집니다** |
| **`SceneCaptureRenderPass`가 끝나도 RTV/DSV를 백버퍼로 되돌리지 않음** | 캡처 항목을 모두 그린 뒤에도 장치에는 **마지막 캡처의 RenderTarget/DepthStencil이 그대로 바인딩된 채** 함수가 끝납니다. 바로 다음에 실행되는 `MeshRenderPass`가 자기 맨 앞에서 다시 `OMSetBackBufferRenderTargets`를 호출해 덮어쓰므로 지금은 문제가 되지 않지만, 두 Pass의 순서를 바꾸거나 둘 사이에 다른 Pass를 끼워 넣으면(위 "Pass를 만들거나 수정할 때의 규칙" 1번을 지키지 않으면) 그 Pass가 엉뚱한 렌더 타깃에 그리게 됩니다 |
| **IA · PS 슬롯이 해제되지 않음** | Mesh Pass가 바인딩한 Normal(1) · UV(3) · Tangent(4) 스트림, Index Buffer, 텍스처 `t#`, 샘플러 `s#`는 다음 Pass에도 남습니다. Gizmo Pass는 슬롯 1 · 3 · 4를 바인딩하지 않으므로 Mesh Pass가 남긴 버퍼가 그대로 걸려 있는 상태로 같은 Input Layout을 사용합니다 |
| **28개 상수 버퍼를 모든 Pass가 공유** | 같은 버퍼가 Pass마다 다른 의미로 쓰입니다 (VS `b2`: Mesh는 Light, Normal은 Normal Matrix, Material은 그 뒤 슬롯). 한 Pass가 쓰지 않은 슬롯에는 **이전 Pass의 값이 남아** 있습니다 |
| **`Normal` · `SceneCapture` Pass는 조기 반환이 있음** | `NormalRenderPass`는 `bNormal`이 `false`면 상수 버퍼 바인딩 **전에** 바로 반환합니다. `SceneCaptureRenderPass`는 백버퍼 RTV/DSV 바인딩과 상수 버퍼 14개 바인딩을 **마친 뒤** `SceneCaptureList`가 비어 있으면 반환합니다(Depth Stencil State · Blend · Topology 지정 전) — 두 Pass의 조기 반환 시점이 서로 다릅니다 |
| **Depth · Fill · Cull이 전역** | `ZEnable` · `bFill` · `bCull`이 Mesh · Gizmo · Normal · SceneCapture에 똑같이 적용되어, 기즈모만 깊이 테스트를 끄거나 와이어프레임 없이 그리는 식의 Pass별 설정이 불가능합니다. (Mesh · SceneCapture의 Depth Stencil State는 서브 패스가 고르지만 `ZEnable`을 끄면 **서브 패스와 무관하게 `DS_DEPTH_OFF`로 덮어씁니다.**) |
| **`GizmoRenderPass`가 `Renderer::SceneRenderTarget`(멤버 변수)에 암묵적으로 의존** | `MeshRenderPass`가 매 프레임 `SceneRenderTarget`을 Mesh RT로 재설정하고, `PostProcessRenderPass`가 그렸다면 PostProcess RT로 바꿉니다. `GizmoRenderPass`는 이 값을 그대로 읽어 바인딩하므로, 두 Pass 사이의 **실행 순서가 바뀌면** 기즈모가 엉뚱한(또는 이미 Quad2D로 합성되어 사라질) RenderTarget에 그려집니다 — "Pass를 만들거나 수정할 때의 규칙"에서 순서를 다시 확인해야 하는 또 다른 사례입니다([PostProcess](#postprocess-camera-단위)) |

**Pass를 만들거나 수정할 때의 규칙**

1. Pass 함수 **맨 앞에서 필요한 상태를 모두 직접 지정**합니다 (Depth · Rasterizer · Topology · 사용하는 IA 슬롯). 이전 Pass가 설정해 두었을 것이라고 가정하지 않습니다.
2. 사용하지 않는 상수 버퍼 · 텍스처 · 샘플러 슬롯은 셰이더가 읽지 않도록 합니다. 읽는다면 그 Pass에서 값을 먼저 써 넣습니다.
3. 기본 상태와 다른 상태(Blend, 렌더 타깃, 다른 Topology 등)를 쓰는 Pass는 끝날 때 **직접 원래대로 되돌립니다.**
4. 공통 초기화를 고칠 때는 Mesh · Gizmo · Normal 세 곳을 함께 확인합니다.

#### 새 Render Pass 추가 순서

1. `Renderers/FPRenderingCommon.h`에 게임 쪽 포인터 Item, `RenderingData::` 값 Item, 정렬 비교자를 추가합니다.
2. Item을 담을 목록 SubSystem을 추가합니다 (예: `FPGizmoRenderProxyList`).
3. `Renderer`에 `CreateXxxRenderList()`와 `XxxRenderPass()`를 추가합니다.
4. `GameLoop()`에서 원하는 순서에 호출합니다. 먼저 호출된 Pass가 먼저 그려집니다.

#### Rasterizer State (JSON 에셋)

Rasterizer State도 BlendState · DepthStencilState처럼 **JSON 에셋**이 됐습니다. 이전에는 `RenderingDevice::RasterStateCreate()`가 4개(`SOLID` · `WIREFRAME` · `CULLBACK` · `WIRECULLBACK`)를 하드코딩으로 만들고 `UpdateRSSetState(isFill, isCull)`이 `RMode` 비트로 고르던 구조였습니다. 지금은 아래처럼 바뀌었습니다.

```mermaid
flowchart TD
    J["Assets/RasterizerState/RS_*.json<br/>(엔진 기본 12종)"] --> L["LoadEngineAssets → LoadRasterizerState(file, Engine)<br/>FPRasterizerStateInfo 등록 (중복 이름은 'Duplicate RasterizerState name.')"]
    L --> C["AllAssetDataCreate → MakeRasterizerState<br/>RenderingDevice::CreateRasterizerState → ID3D11RasterizerState"]
    C --> S["Renderer::SetRasterizerState(AssetManager, bFillSolid, bCullBack, bFlipCull)<br/>이름 결정 → GetRasterizerStateData(이름) → Device.RSSetState"]
```

| 항목 | 내용 |
|---|---|
| 에셋 12종 | `RS_SOLID` · `RS_WIREFRM` · `RS_CULLBACK` · `RS_CULLFRONT` · `RS_WIRECULLBACK` · `RS_WIRECULLFRONT`와 각각의 **`_FCCW`** 버전. 엔진 기본으로 모두 `LoadEngineAssets()`가 로드 |
| `FrontCounterClockwise` | 기본 6종은 `true`(CCW가 앞면 — 이전 하드코딩과 같은 값). **`_FCCW` 6종은 `false`**(CW가 앞면)입니다. 이름의 `FCCW`는 "FrontCounterClockwise를 *뒤집었다*"는 뜻이며 값이 `true`가 아닙니다 |
| 이름 규칙 | `SetRasterizerState`: Solid + 뒷면 제거 → `RS_CULLBACK`, Solid → `RS_SOLID`, Wire + 뒷면 제거 → `RS_WIRECULLBACK`, Wire → `RS_WIREFRM`. `bFlipCull`이면 끝에 `_FCCW`를 붙임. **`RS_CULLFRONT` · `RS_WIRECULLFRONT`(와 `_FCCW`)는 로드만 되고 `SetRasterizerState`가 고르는 경우는 없습니다** |
| 호출처 | 메시: `SetRasterizerState(AssetManager, true, !TwoSided, bFlipCull)`(Fill 항상 Solid), SceneCapture: `(bFill, !TwoSided)`, Gizmo · Normal: `(bFill, bCull)`, Quad2D · PostProcess: Cull 끔(`RS_SOLID`, Quad2D는 `bFill`을 따름) |
| 삭제된 것 | `RenderingDevice::RasterStateCreate()` · `RasterStateRelease()` · `UpdateRSSetState(bool, bool)` · `RS_SOLID`/`RS_WIREFRAME`/… 열거형 · `RM_*` · `RMode` · `RState[]`. 대신 `RenderingDevice::CreateRasterizerState(Info, void** Out)` · `RSSetState(void*)`가 있음 |

> [!WARNING]
> - 이름을 찾지 못하면(`GetRasterizerStateData`가 `unordered_map::operator[]`로 조회) `nullptr` 항목이 생겨 `RSSetState(nullptr)` — **D3D 기본 상태(뒷면 제거 · CW가 앞면)**로 그려집니다. 메시지는 없습니다. 코드를 읽고 정리한 동작이며 실행으로 확인하지는 않았습니다.
> - `Renderer`는 기본 이름 6+6종만 사용하므로, 직접 만든 Rasterizer State JSON(`DepthBias` 등)을 쓰려면 `SetRasterizerState`를 확장해야 합니다. 에셋 로드(`LoadRasterizerState`)와 생성은 이미 지원합니다.

#### Alpha Blend · BlendState

Blend State는 이제 **JSON 에셋**(`Assets/BlendState/*.json`)이고, **Material이 이름으로 고릅니다.** 예전처럼 `RenderingDevice`가 `BS_DEFAULT` · `BS_ADD` 2개를 하드코딩으로 만들어 두고 `MeshRenderPass`가 Pass 전체에 한 번 거는 방식은 사라졌습니다 ([DepthStencilState 에셋](#depthstencil--depthstencilstate-에셋)과 같은 구조).

```mermaid
flowchart TD
    BJ["BlendState/*.json<br/>Name · AlphaToCoverageEnable · IndependentBlendEnable · RenderTargets[]"] -->|"LoadBlendState"| BI["FPBlendStateInfo<br/>(AssetManager::LoadedBlendStateData)"]
    BI -->|"AllAssetDataCreate → MakeBlendState<br/>RenderingDevice::CreateBlendState"| BD["ID3D11BlendState<br/>(AssetManager::BlendStateData[이름])"]
    MJ["Material JSON<br/>&quot;BlendState&quot;<br/>(생략 시 BS_ADD)"] --> FM["FPMaterial::SetBlendState"]
    FM --> RI["RenderProxy::BlendState (std::string* 포인터)"]
    RI --> MR["RenderingData::MeshRenderItem (문자열 값 복사)"]
    MR --> P["Mesh / SceneCapture 서브 패스 — 메시마다<br/>GetDepthStencilStateData(서브 패스가 정한 이름) → OMSetDepthStencilState<br/>GetBlendStateData(Material의 이름) → OMSetBlendState"]
    BD --> P
```

| 단계 | 내용 |
|---|---|
| 로드 | `LoadEngineAssets()`(`EngineLoader.h`)가 `LoadBlendState("BS_DEFAULT.json", Engine)` · `LoadBlendState("BS_ADD.json", Engine)`을 호출합니다 (`DepthStencilState` 3종 바로 뒤). 사용자 에셋은 `LoadAssets()`에서 `LoadBlendState(file, AssetOwner::User)` |
| 생성 | `AllAssetDataCreate()`가 `DepthStencilState` 생성 바로 뒤에 `MakeBlendState`로 **로드된 모든 BlendState**의 D3D 객체를 만듭니다. 생성 실패 시 `BlendState Create Fail!`만 출력 |
| Material 연결 | Material JSON의 `"BlendState"` 문자열 → `FPMaterialData` → `FPMaterial::SetBlendState` → `FPStaticMeshComponent`가 `RenderProxy`에 **포인터**(`GetBlendState()`)로 넘김 → `CreateMeshRenderList`가 값으로 복사. 키를 생략하면 **`"BS_ADD"`** (`LoadMaterial` · `LoadBuiltInMaterial` 모두 동일). **`"DepthStencilState"` 키는 이제 읽지 않습니다** — 있어도 무시되며(코드를 읽어 확인), 깊이 State는 [Mesh 서브 패스](#mesh-서브-패스)가 정합니다 |
| 적용 | `MeshRenderPass` · `SceneCaptureRenderPass`의 서브 패스가 메시마다 호출하는 `DrawMeshRenderItem` / `DrawSceneCaptureMeshItem`이 **서브 메시를 그리기 전, 항목(메시)마다** `OMSetDepthStencilState(ZEnable ? 서브 패스가 넘긴 이름 : "DS_DEPTH_OFF")`와 `OMSetBlendState(Material의 BlendState)`를 호출합니다 (`BlendFactor = NULL`, `SampleMask = 0xFFFFFFFF`, **StencilRef는 항상 `0`**) |
| 복원 | Pass 끝에서 `BS_DEFAULT`(Blend Off)로 되돌립니다 (예전 `BS_NULL_` = `nullptr`는 없어짐). `Quad2DRenderPass`도 `BS_DEFAULT` + `DS_DEPTH_OFF`를 직접 지정 |
| 런타임 변경 | `Mesh->GetMaterial().SetBlendState("BS_DEFAULT")` · `SetDetail(FPMaterialDetail::Translucent)` · `SetIsSky(true)` (`FPMaterialInterface`에 `Set/GetBlendState` · `Set/GetDetail` · `Set/GetIsSky`가 있음. `Set/GetDepthStencilState`는 삭제됨) |

```json
// Engine/Assets/BlendState/BS_ADD.json — 표준 알파 블렌드 (Material 기본값)
{
  "Name": "BS_ADD",
  "AlphaToCoverageEnable": true,
  "IndependentBlendEnable": false,
  "RenderTargets": [
    { "BlendEnable": true,
      "SrcBlend": "SRC_ALPHA", "DestBlend": "INV_SRC_ALPHA", "BlendOp": "ADD",
      "SrcBlendAlpha": "ONE",  "DestBlendAlpha": "ZERO",    "BlendOpAlpha": "ADD",
      "RenderTargetWriteMask": ["RED", "GREEN", "BLUE", "ALPHA"] }
  ]
}
```

```hlsl
// 결과색 = Src.Color * Src.a + Dest.Color * (1 − Src.a)   (+ AlphaToCoverage 활성화)
// 모든 JSON 키와 허용 값은 "JSON 에셋 레퍼런스 → 8. BlendState JSON" 참고
```

기본 `DefaultPixelShader.psh`는 `col.a = tex.a;`로 텍스처의 알파 채널을 그대로 출력에 반영합니다.

**Material에 쓰는 법** — 이름만 바꾸면 됩니다.

```json
{ "Material": { "Name": "Glass_Material", "VertexShader": "DefaultVertexShader", "PixelShader": "DefaultPixelShader",
                "TwoSided": true,
                "BlendState": "BS_ADD",                      // 생략하면 BS_ADD
                "Details": "Translucent",                  // 생략하면 Opaque — 불투명 메시 뒤에, 깊이는 비교만 하고 쓰지 않는 서브 패스에서 그림
                "Parameters": [ ] } }
```

> [!NOTE]
> 이름은 `BS_ADD`지만 실제 혼합 공식은 **가산(Additive)이 아니라 표준 Over 알파 블렌드**(`SrcAlpha` / `InvSrcAlpha`)입니다. `BS_DEFAULT`는 Blend Off(`SrcBlend = ONE`, `DestBlend = ZERO`)입니다.

> [!WARNING]
> - **Material이 `BlendState`를 적지 않으면 모든 메시가 `BS_ADD`로 그려집니다.** 알파 1인(완전 불투명) 메시도 블렌드 상태로 그려지므로, 불투명 메시를 Blend Off로 그리려면 Material에 `"BlendState": "BS_DEFAULT"`를 직접 적어야 합니다. FBX 변환 도구도 `"BS_ADD"` / `"Details": "Opaque"` / `"bIsSky": false`를 그대로 기록합니다.
> - **이름이 틀려도 오류가 나지 않습니다.** `GetBlendStateData`는 `std::unordered_map::operator[]`로 조회하므로, 등록되지 않은 이름(오타 · 아직 로드하지 않은 에셋)은 **`nullptr` 항목이 새로 생겨** `OMSetBlendState(nullptr)`가 호출됩니다. 결과는 D3D 기본 블렌드 상태(블렌드 Off)이고 콘솔 메시지도 없습니다. *(코드를 읽고 정리한 동작이며 실행으로 확인하지는 않았습니다.)*
> - **Translucent는 이제 뒤→앞으로 정렬됩니다.** 다만 메시(컴포넌트) 단위로 **Bounds 중심까지의 거리**만 비교하므로, 크기가 크거나 서로 관통하는 반투명 메시, 한 메시 안의 삼각형끼리는 여전히 순서가 틀릴 수 있습니다([Mesh 정렬](#mesh-정렬-카메라-거리)).
> - **`Details` 오타는 조용히 `Opaque`가 됩니다.** `StringToFPMaterialDetail`이 `Opaque` · `Masked` · `Translucent` 외의 문자열(대소문자 포함)을 **메시지 없이 `Opaque`로** 바꿉니다. 코드를 읽고 정리한 동작이며 실행으로 확인하지는 않았습니다.
> - `BS_ADD`는 `AlphaToCoverageEnable = true`라 **멀티샘플(MSAA) 렌더 타깃을 전제로 한 설정**입니다. MSAA가 아닌 렌더 타깃에 그릴 때의 결과는 확인하지 않았습니다.
> - Gizmo · Normal · UI Pass는 Blend State를 지정하지 않으므로 영향이 없습니다.

### 렌더러에 전달되는 데이터

```cpp
// Renderers/FPRenderingCommon.h  ── 게임 → 렌더러 (포인터 묶음 = Render Proxy)
struct RenderProxy            // Mesh용. Material의 상수 버퍼 · 리플렉션 정보를 포인터로 들고 있음
{
    bool* Active;   FPBoxSphereBounds* Bounds;            // Bounds: 깊이 정렬용 로컬 Bounds (Priority는 삭제됨)
    std::string* MeshPath;                              // FBX 경로 (참고용)
    std::string* NodeName;                               // AssetManager의 VertexBuffer · IndexBuffer 키
    FPMatrix* Location; FPMatrix* Rotation; FPMatrix* Scale;
    std::string* VertexShaderPath; std::string* PixelShaderPath;   // Material의 셰이더 이름
    bool* TwoSided;
    std::vector<FPReflectionResourceInfo>* Resources;   // Material 리플렉션의 텍스처 목록 (t# 슬롯 · 에셋 이름 · TextureType)
    std::vector<FPReflectionSamplerInfo>*  Samplers;    // Material 리플렉션의 샘플러 목록 (s# 슬롯 · SamplerType)
    FPConstantBufferRenderData* VertexConstBuffer;      // Material의 VS 상수 버퍼 (JSON에 적은 cbuffer들)
    FPConstantBufferRenderData* PixelConstBuffer;
};

// GizmoRenderProxy : RenderProxy에서 TwoSided · Resources · Samplers가 빠진 구조. 상수 버퍼 데이터를 그대로 사용
// NormalRenderProxy: Active, MeshPath, NormalLength*, Location / Rotation / Scale, 셰이더 이름 (상수 버퍼는 렌더러가 생성)

struct FPLightRenderProxy     // 라이트 1개 (Directional · Point 공용, LightType으로 구분)
{
    bool* Active;          unsigned int* LightType;     // LightType_Direction / Point / Spot / Rect
    FPVector3* Direction;  float* Range;
    FPVector4* Diffuse;    FPVector4* Ambient;
    FPVector4* Specular;   FPVector4* Attenuation;  FPVector4* LightColor;
    FPMatrix* Location; FPMatrix* Rotation; FPMatrix* Scale;
};

struct CameraProxy            // 카메라 1개
{
    FPMatrix* Location; FPMatrix* Rotation; FPMatrix* Scale;
    FPMatrix* View;     FPMatrix* Projection;
    bool* Active;

    FPMaterialInterface** PostProcessMaterial;   // nullptr = 없음. SetPostProcessMaterial이 채움 ([PostProcess](#postprocess-camera-단위))
};

struct UIContextProxy         // 텍스트 1줄
{
    int* Priority; bool** active; int* x; int* y; FPVector4* color;
    std::basic_string<TCHAR>* msg;
};
```

> [!NOTE]
> **이름이 `*Item` → `*Proxy`로 바뀌었습니다.** 컴포넌트가 등록하는 포인터 묶음(`RenderProxy` · `GizmoRenderProxy` · `NormalRenderProxy` · `CameraProxy` · `SceneCaptureProxy` · `PlanarReflectionProxy` · `UIContextProxy` · `FPLightRenderProxy` · `FPSkyLightRenderProxy` · `FPCascadeShadowRenderProxy`)과 이를 담는 SubSystem(`FP…RenderProxyList`, 예: `FPMeshRenderList` → `FPMeshRenderProxyList`, `FPCameraList` → `FPCameraRenderProxyList`)이 대상입니다. **그대로인 것**: 렌더러가 매 프레임 만드는 값 복사본 `RenderingData::MeshRenderItem` · `CameraItem` · `SceneCaptureItem` · `GizmoRenderItem` 등, `FPGameInstance`의 Getter(`GetMeshRenderList()` · `GetCameraList()` …)와 `GameInstanceSubSystemName` 값, 컴포넌트의 멤버 변수 이름(`FPMeshComponent::RenderItem` · `FPCameraComponent::CamItem` · `FPSceneCaptureComponent2D::SceneCaptureItem` 등 — 타입만 `*Proxy*`).
> 목록은 **`FPRenderProxyPool<…Proxy>`**(`FPRenderProxyPool.h`)로 되어 있습니다. 내부적으로는 여전히 `std::vector<std::unique_ptr<…Proxy>>`를 들고 있어 `RegistRenderList()`가 돌려준 주소는 벡터가 재할당되거나 당겨져도 무효가 되지 않지만, **`UnregistRenderList()`가 호출돼도 그 `unique_ptr`은 `erase`되지 않고 목록 뒤쪽(재사용 대기 구간)으로 밀려날 뿐**입니다 — 다음 `RegistRenderList()` 호출이 그 자리를 **다른 컴포넌트에게 재사용**시킵니다(`**It = T{}`로 리셋). 그래서 Decal · Effect처럼 자주 생기고 사라지는 Proxy도 매번 `new`/`delete`하지 않습니다. 자세한 내용과 Renderer 쪽의 비슷한 재사용 패턴은 [RenderList 재사용](#renderlist-재사용-zero-allocation-패턴) 참고.

`MeshRenderItem`은 값 복사본에 Material의 상수 버퍼 데이터와 `Resources` · `Samplers`(리플렉션된 텍스처 · 샘플러 목록)를 복사해 가집니다 ([Material JSON](#material-json), [Texture](#texture)).

렌더러는 위 항목을 `RenderingData::MeshRenderItem` · `GizmoRenderItem` · `NormalRenderItem` · `LightRenderItem` · `CameraItem` · `UIContextItem`로 **값 복사**해 Render List에 보관합니다.
메시 / 기즈모 / Normal Line은 셰이더 이름으로 VS · PS · InputLayout을 찾아 사용합니다. VertexBuffer · IndexBuffer 목록은 `MeshPath`가 아니라 **`NodeName`**으로 찾습니다 — `FPAssetManager::MakeMeshBuffer`가 버퍼를 `MeshData.NodeName`(FBX 노드 단위로 고유) 기준으로 등록하기 때문입니다. `MeshPath`(FBX 파일 경로)는 **하나의 FBX에 여러 StaticMesh/노드가 들어 있으면 값이 겹치므로** 더 이상 버퍼 조회 키로 쓰지 않습니다(이전에는 `MeshPath`를 키로 썼고, 매 조회마다 문자열 비교 비용도 더 컸음). `RenderItem::NodeName` → `RenderingData::MeshRenderItem::NodeName`으로 전달되어 `DrawMeshRenderItem` / `DrawSceneCaptureMeshItem`과 Quad2D(`"Quad2D"`, Built-In Quad2D StaticMesh JSON의 `NodeName`)가 이 값으로 버퍼를 가져옵니다. Gizmo · Normal Line Pass는 아직 `MeshPath` 필드로 조회하며, `FPStaticMeshComponent`가 Normal Line에는 `StaticMesh->GetNodeName()`(즉 `NodeName` 값)을 넘겨 버퍼 키와 맞춥니다 ([FBX 변환 도구의 NodeName 구성](#fbx-변환-도구-fbxtostaticmeshjsontranslator) 참고).

### RenderList 재사용 (Zero-Allocation 패턴)

컴포넌트가 등록하는 Proxy 목록과 Renderer가 매 프레임 채우는 RenderItem 목록 양쪽 모두, **매 프레임 `new`/`delete`하지 않고 이미 만들어 둔 객체·저장 공간을 재사용**하도록 바뀌었습니다. 세 가지 전용 컨테이너(`FPRenderProxyPool` · `FPReusableRenderList` · `FPReusablePointerList`)로 정리되어 있습니다.

| 컨테이너 | 쓰는 곳 | 핵심 동작 |
|---|---|---|
| `FPRenderProxyPool<T>`(`FPRenderProxyPool.h`) | 각 `FP…RenderProxyList` SubSystem(컴포넌트가 생성자/소멸자에서 `RegistRenderList()` / `UnregistRenderList()`) | `std::vector<std::unique_ptr<T>>`를 `[0, ValidCount)`(등록 중) / `[ValidCount, size())`(재사용 대기) 두 구간으로 나눠 관리. `Regist()`는 재사용 대기 중인 객체가 있으면 그걸 돌려주고, 없을 때만 `make_unique`. `Unregist()`는 `erase`하지 않고 `**It = T{}`로 리셋한 뒤 유효 구간 끝으로 **`rotate`**(순서 유지) 또는 **`iter_swap`**(`bKeepOrder=false`, 더 빠름). `ReleaseUnused()`를 부르기 전까지는 재사용 대기 객체도 메모리에 남아 있음 |
| `FPReusableRenderList<T>`(`Renderers/FPReusableRenderList.h`) | Renderer가 매 프레임 채우는 모든 RenderItem 목록(`OpaqueRenderList` · `CameraList` · `LightRenderList` · `GizmoRenderList` 등 전부)과 일부 Scratch 버퍼 | `Reset()`으로 유효 개수만 `0`으로 되돌리고(저장 공간 유지), `Acquire()`가 다음 슬롯을 돌려주되 **모자랄 때만** `emplace_back`. `Add(Data)`는 `Acquire()` 뒤 값만 복사. `operator[]` · `begin()/end()`는 `[0, ValidCount)` 범위만 순회(뒤쪽은 지난 프레임 쓰레기 값이 남아 있을 수 있음). `Invalidate(Cleanup)`은 **모든**(유효 범위 밖 포함) 항목에 `Cleanup`을 적용해 가리키던 외부 포인터(Material 등)를 끊은 뒤 유효 개수를 `0`으로. `Release()`는 저장 공간 자체를 해제 |
| `FPReusablePointerList<T>`(`FPReusablePointerList.h`) | Canvas(`FPCanvasRenderProxyList`) · WidgetComponent 등 **객체를 소유하지 않고 포인터만** 등록하는 목록 | `Regist`/`Unregist`가 중복·`nullptr`을 걸러내고 `rotate`로 등록 순서(= 그리는 순서)를 유지하면서 슬롯을 재사용 |

```mermaid
flowchart LR
    C["컴포넌트 생성자<br/>RegistRenderList()"] --> POOL["FPRenderProxyPool::Regist()<br/>재사용 대기 객체 있으면 재사용, 없으면 make_unique"]
    POOL --> PTR["Proxy* 반환<br/>(벡터가 자라도 주소 불변)"]
    D["컴포넌트 소멸자<br/>UnregistRenderList()"] --> UNREG["FPRenderProxyPool::Unregist()<br/>**It = T{} 로 리셋 + rotate/iter_swap<br/>(erase 하지 않음 = 메모리 유지)"]

    F["매 프레임 Renderer::Create*RenderList()"] --> RESET["FPReusableRenderList::Reset()<br/>(ValidCount = 0, 저장 공간 유지)"]
    RESET --> ACQ["Acquire()/Add() 로 다시 채움<br/>모자랄 때만 새로 생성"]
```

#### Scratch 버퍼 — 함수가 `std::vector`를 반환하지 않음

Frustum Culling · 정렬 · Cascade 계산처럼 **호출마다 임시 `std::vector`를 만들어 반환하던 함수들**이, `Renderer`가 멤버로 들고 있는 전용 Scratch 버퍼(`VisibleIndexScratch` · `SortedIndexScratch` · `ShadowIndexScratch` · `CascadeNearFarScratch` · `BatchGroupScratch` 등, `Renderer.h`에 나열)에 결과를 써넣는 `Out` 참조 매개변수 방식으로 바뀌었습니다. 예: `std::vector<size_t> SortMeshIndexByDepth(...)` → `void SortMeshIndexByDepth(..., std::vector<size_t>& OutIndices)`, `std::vector<CascadeShadowConstBuffer> UpdateCascadeShadowMaps(CamItem)` → `void UpdateCascadeShadowMaps(CamItem, OutList&)`. 평면 반사 · Shadow Map 그리기처럼 같은 프레임에 **여러 종류의 호출이 동시에 진행 중**인 경우를 위해 용도별로 별도 Scratch 버퍼를 둡니다(예: `MainShadowListScratch` / `ReflectionShadowListScratch` / `CaptureShadowListScratch` — Main View 계산 중에 반사 View가 같은 버퍼를 덮어쓰지 않도록). `GetVisibleMeshIndices()`도 값 대신 **`const std::vector<size_t>&`**를 돌려주며, 이 참조는 **다음 호출 전까지만** 유효합니다.

#### 생애주기 — `InvalidateRenderLists()` · `ReleaseRenderLists()`

| 함수 | 호출 시점 | 동작 |
|---|---|---|
| `InvalidateRenderLists()` | ① `ForestPearlEngine`의 메인 루프가 `FPGameInstance::GetLevelSerial()`이 바뀐 것을 감지했을 때(레벨 전환, Device Restore로 인한 레벨 재적재 등) ② `Renderer`가 자신의 리셋 루틴에서(평면 반사 Capture 캐시 등을 비울 때) | 외부 객체(Material 등)를 참조하는 목록은 `Invalidate(Cleanup)`로 그 참조부터 끊은 뒤, 모든 목록을 `Reset()`(저장 공간은 유지) — **메모리는 재사용 그대로 둔 채, 지난 레벨을 가리키는 포인터만 없앰** |
| `ReleaseRenderLists()` | `Renderer::Finalize()`(엔진 종료)에서만 | 모든 `FPReusableRenderList` · Scratch `std::vector`의 저장 공간을 실제로 해제(`Release()` 또는 swap 기법). 평소에는 호출되지 않으므로, 일시적으로 커진 용량(예: 한 프레임에 메시가 아주 많았던 경우)도 그대로 남아 있음 |

`Renderer::SetRenderListStatsLog(true)`를 켜면 약 60프레임(1초)마다 각 목록의 `GetValidCount()` / `GetAllocatedCount()` / `GetPeakValidCount()` / `GetCreatedCount()`(`FPRenderProxyPool`은 `GetReuseCount()`도)를 모아 `FPLogSystem`(`Log.txt`)에 남깁니다 — 재사용이 잘 되고 있는지(= `GetCreatedCount()`가 더 이상 늘지 않는지), 특정 목록만 비정상적으로 커지지 않는지 확인하는 용도입니다.

### 초기화 (`Renderer::InitializeRenderer`)

| 순서 | 호출 | 내용 |
|:-:|---|---|
| 1 | `SetDisplayMode` | 클라이언트 영역 크기, `R8G8B8A8_UNORM` |
| 2 | `CreateFactory` | `CreateDXGIFactory2` (Debug 구성은 Debug 플래그) |
| 3 | `CreateHighSpecDevice` | 어댑터를 열거해 소프트웨어 어댑터를 제외하고 **전용 VRAM이 가장 큰 GPU** 선택. Feature Level 11.1 → 11.0 |
| 4 | `CreateSwapChain` | `CreateSwapChainForHwnd`, `SampleDesc = { dwAA, 0 }`(`SetMSAA()`로 미리 설정된 값, 기본 4), 창 모드, VSync 60Hz |
| 5 | `CreateBackBufferRenderTarget` | `SwapChain->GetBuffer(0)` → `CreateRenderTargetView`로 백버퍼 RTV만 만듦. **`OMSetRenderTargets`는 여기서 호출하지 않습니다** — RTV/DSV 바인딩은 각 Render Pass가 자기 맨 앞에서 직접 합니다 |
| 6 | `GetDeviceInfo` | Feature Level 문자열, 어댑터 / 모니터 / VRAM 정보 수집 |
| 7 | `CreateSpriteBatch / CreateSpriteFont` | DirectXTK. 게임 에셋의 `Font/굴림9k.sfont` 사용 |
| 8 | ~~`RasterStateCreate`~~ | **삭제됨.** Rasterizer State는 이제 `LoadEngineAssets()`가 `LoadRasterizerState("RS_*.json", Engine)`로 등록하고 `AllAssetDataCreate()`가 `MakeRasterizerState` → `RenderingDevice::CreateRasterizerState`로 만듭니다 ([Rasterizer State](#rasterizer-state-json-에셋)) |
| 9 | `CreateVertexShaderConstBuffer(9232)`<br/>`CreatePixelShaderConstBuffer(9232)` | **9232 byte** 상수 버퍼를 **VS 14개 · PS 14개** 생성만 합니다(Light 블록 `16 + 64 × 144` byte를 담기 위해 320 byte에서 확장). `b0 ~ b13`으로의 바인딩은 각 Render Pass가 시작할 때 `VSSetConstantBuffers` / `PSSetConstantBuffers`로 직접 합니다([불안정 요소](#️-render-pass-초기화가-불안정합니다)) |

> [!NOTE]
> 깊이 버퍼(백버퍼 `DepthStencil`)와 Depth Stencil State(`DS_DEPTH_ON/OFF/WRITE_OFF` 등)는 더 이상 `InitializeRenderer`가 C++로 만들지 않습니다. 둘 다 **Built-In / 엔진 JSON 에셋**이 되어 `LoadEngineAssets()` → `AllAssetDataCreate()` 단계에서 생성됩니다([Built-In 에셋](#built-in-에셋), [DepthStencil · DepthStencilState 에셋](#depthstencil--depthstencilstate-에셋)). 샘플러도 더 이상 C++로 만들지 않습니다 — 예전의 `CreateSamplers()`가 삭제되고 [SamplerState JSON 에셋](#samplerstate-json-에셋)이 됐습니다(`AllAssetDataCreate()`가 생성).

### 상수 버퍼

#### 구조

| 항목 | 내용 |
|---|---|
| 개수 | VS용 14개 + PS용 14개 (`b0 ~ b13`). VS와 PS의 번호 체계는 **서로 독립** |
| 크기 | 버퍼 1개당 **9232 byte** 고정 (`D3D11_USAGE_DYNAMIC`, CPU Write). 슬롯마다 같은 크기이므로 28개를 합치면 약 253 KB — 커밋 메모대로 최적화는 추후 과제 |
| 바인딩 | 초기화 때, 그리고 **모든 Render Pass 시작 때** 14개 전부 VS / PS에 바인딩 |
| 갱신 | `Map(WRITE_DISCARD)` → `memcpy(Buffer + Offset, Size)` → `Unmap` |
| 데이터 보관 | `FPConstantBufferRenderData` — 바이트 배열 `Buffer` + 슬롯 목록 `ConstantBuffers[]` (`{ Slot, Offset, Size }`) |

```cpp
// Renderers/FPConstantBufferCommon.h
struct FPConstantBufferInfo       { unsigned int Slot; size_t Offset; size_t Size; };
struct FPConstantBufferRenderData { std::vector<uint8_t> Buffer; std::vector<FPConstantBufferInfo> ConstantBuffers; };

namespace FPConstantBufferRenderDataUtil
{
    template<typename T> void AddConstantBuffer   (FPConstantBufferRenderData&, unsigned int Slot, const T& Data);  // 생성자에서 등록
    template<typename T> void UpdateConstantBuffer(FPConstantBufferRenderData&, unsigned int Index, const T& Data); // 값 갱신
    bool GetConstantBufferOffset(size_t BufferOffset, unsigned Components, unsigned ArrayCount, size_t ArrayStride, size_t BufferSize, unsigned ArrayIndex, size_t& OutOffset); // 리플렉션 변수의 오프셋 계산 (범위 검사 포함)
}
```

- **Material**(`FPMaterial`)은 `VertexConstantBuffer` / `PixelConstantBuffer`를 멤버로 가지며, 메시 · 기즈모 컴포넌트가 이 주소를 `RenderProxy`에 연결합니다.
- 상수 버퍼는 구조체의 **바이트 복사본**을 보관합니다. `Add`는 등록 시점의 값을, `Update`는 호출 시점의 값을 복사합니다.

#### 슬롯 규약

> [!IMPORTANT]
> **일반 Mesh(`MeshRenderPass` 계열)는 이 표의 Object(`b0`) · Material(`b3`) · 사용자 `b4 ~ b11` ConstantBuffer를 더 이상 쓰지 않습니다.** MVP · Material · 사용자 Parameter는 StructuredBuffer(`t112 ~ t121`)로 전달되고, Light(`b2`) · SkyLight(`b1`)는 Frame 공용으로 한 번만 바인딩됩니다([Mesh GPU Instancing](#mesh-gpu-instancing)). 아래 표의 해당 행은 Ocean · Decal · UI · Effect · Gizmo 같은 **Mesh가 아닌 Pass**와 이전 설명 용도로만 유효합니다.

| 셰이더 | 레지스터 | 소유 | 내용 | 갱신 단위 |
|:-:|:-:|---|---|---|
| VS | `b0` | **엔진 예약** (Object) | `World` · `View` · `Proj` · `WV` · `WVP` 5종 각각에 대해 **원본 · Inverse · Transpose · InverseTranspose** 4개씩 = 행렬 20개 (20 × 64 = **1280 byte**, `MVPConstBuffer`) | 오브젝트 × 카메라 |
| VS | `b1` | **예약(현재 비어 있음)** | 이전 ViewPort 상수(`VertexConst`)용 슬롯. 뷰포트 시스템이 제거되어 엔진이 더 이상 채우지 않으며, 셰이더의 빈 `ViewPortConstBuffer` 선언은 남아 있음 | — |
| VS | `b2` | **엔진 예약** (Renderer) | Mesh: **Light 블록**(`LightCnt` + 최대 64개, 9232 byte) — **Per-Vertex Light 경로**(`VertexLight.hlsli`)용. 기본 Mesh VS(`DefaultVertexShader.vsh`)는 `#include "VertexLight.hlsli"`가 주석 처리되어 있어 **현재는 바인딩되지 않음**.<br/>Normal: Normal Matrix + 길이 ([Light · Normal](#per-pixel-light--normal-line)) | 오브젝트 |
| VS | `b3 ~ b12` | **Material** (Mesh) | Material JSON `Parameters`에 `"Type": "VS"`로 적은 cbuffer. **셰이더의 `register(b#)` 번호가 그대로 슬롯**입니다. 커스텀 VS cbuffer에는 여전히 쓰이지만, 기본 `MaterialConstBuffer`는 이제 PS 쪽에 있음(아래) | 오브젝트 |
| VS | `b13` | **엔진 예약** (Renderer) | `ClipPlanarReflectionConstBuffer`: `float4 GlobalClipPlane` · `uint ClipPlaneEnabled` · `float3 Padding` · `matrix ReflectionViewProj` · `float ReflectionWeight`(신규) · `float3 Padding`(16바이트 정렬). **모든 Mesh · SceneCapture · Gizmo · Normal · Quad2D · PostProcess 그리기 직전에 엔진이 채웁니다**(평소엔 `ClipPlaneEnabled = 0` · `ReflectionWeight = 0`, 평면 반사 캡처 중에만 평면 활성). 엔진 VS(`DefaultVertexShader` · `DefaultGizmoVertexShader` · `NormalDebugVertexShader` · `DefaultSkyBoxQuadVertexShader` · `DefaultQuad2DVertexShader` · `DefaultPlanarReflectionVertexShader`)가 이 cbuffer와 `SV_ClipDistance0`을 선언합니다. **커스텀 VS cbuffer는 VS `b13`을 쓰지 마세요**([Planar Reflection](#planar-reflection-평면-반사)) | 그리기 호출 |
| PS | `b0` | **엔진 예약** (Object) | `CreateMeshRenderList`가 VS `b0`과 **같은 `MVPConstBuffer`(1280 byte)** 를 `Device.UpdatePixelShaderSubresource(0, …)`로 PS `b0`에도 그대로 복사. **Per-Pixel Light 경로**(`PixelLight.hlsli`)가 `mView`를 여기서 읽음. 뷰포트 Pixel 상수는 현재 사용하지 않아 이 슬롯과 겹치지 않음 | 오브젝트 |
| PS | `b2` | **엔진 예약** (Renderer) | Mesh: **Light 블록**(VS `b2`와 같은 구조) — **Per-Pixel Light 경로**(현재 기본 활성 경로)가 여기로 바인딩됨. `CreateMeshRenderList`는 `MeshRenderData.PixelConstBuffer`에 등록(VS 쪽 등록은 주석 처리됨) | 오브젝트 |
| VS · PS | `b4` | **Ocean 그리기 전용** (Renderer) | `OceanConstructBuffer`(`OceanWave.hlsli`, 352 byte). `DrawOceanRenderItem`이 Material 상수 버퍼를 올린 **뒤에** 덮어쓰므로, Ocean에 쓰는 Material cbuffer는 `b4`를 피해야 함. Mesh Pass에서는 지금처럼 Material이 쓸 수 있음 | Ocean 항목 |
| PS | `b1, b3 ~ b11` | **Material** (Mesh) | Material JSON `Parameters`에 `"Type": "PS"`로 적은 cbuffer. `register(b#)` 번호 그대로. 기본 `MaterialConstBuffer`(`b3`)가 여기 포함 — `PixelLight.hlsli` / `PBR.hlsli`가 PS에 포함되므로. **`b12` · `b13`은 아래처럼 엔진이 예약**하므로 Material cbuffer로 쓰지 마세요 | 오브젝트 |
| PS | `b12` | **엔진 예약** (Renderer) | VS `b13`과 **같은 `ClipPlanarReflectionConstBuffer`**를 `DrawMeshRenderItem` · `DrawSceneCaptureMeshItem`이 PS `b12`에도 그대로 복사(CSM이 이미 PS `b13`을 쓰고 있어 슬롯을 피함). `PlanarReflection.hlsli`가 이 cbuffer를 선언하고, **`ReflectionWeight`** · **`FresnelBias`**(둘 다 Material이 아니라 `FPPlanarReflectionComponent`가 공급, cbuffer 끝은 `ReflectionWeight` · `FresnelBias` · 패딩 `float2`)를 담음 — `ReflectionWeight`는 PBR의 IBL과 Planar Reflection을 섞는 데, `FresnelBias`는 Planar Reflection의 Fresnel 보정에 씀. 평면 반사를 안 쓰는 메시는 `ReflectionWeight = 0`이라 `lerp(IBL, PlanarReflection, 0) = IBL` ([PBR 연동](#pbr-연동--planarreflectionhlsli--reflectionweight)) | 그리기 호출 |
| PS | `b13` | **엔진 예약** (Renderer) | `CascadeShadowConstBuffer`(`CascadeShadow.hlsli`) — Cascade별 `mLightViewProj[8]` · `CascadeNear/Far/DepthRange[8]` · `CascadeCount` · `DynamicShadowDistance` · `CascadeTransitionFraction` · `ShadowDistanceFadeoutFraction` · `ShadowBias` · `ShadowSlopeBias` · `CastShadow` · `LightDirectionView`. `DrawMeshRenderItem` · `DrawSceneCaptureMeshItem` · `DrawOceanRenderItem`이 **매 그리기마다** 덮어씀(그림자가 없으면 0으로 채운 값 → `CalculateShadow`가 1 반환). 함께 PS **`t123`**(`CascadeShadowMap`, `Texture2DArray<float>`)과 **`s13`**(`Filter_Shadow_Comparison_Sampler`)도 엔진이 바인딩하므로 Material이 쓰면 안 됩니다(IBL 추가 전에는 `t126` · `s14`). **그림자를 그리는 Light가 전혀 없어 `t123`에 바인딩할 CascadeShadowMap 자체가 없는 경우**, 엔진이 로드해 둔 더미 **`DefaultShadowMap`**(Engine 리소스, `4×4` `D32F` DepthStencilArray 1장)으로 대신 바인딩해 Null SRV가 올라가지 않도록 보장합니다 ([Cascade Shadow Map](#cascade-shadow-map-csm)) | 오브젝트마다 |
| VS | `t120` | **Shadow 전용** (`DefaultShadowVertexShader`) | `ShadowWorldBuffer`(`StructuredBuffer<matrix>`, Element 64B). Object 상수 버퍼(`b0`)와 `UseInstancing` 분기 없이 **이 Buffer 하나로 통합** — `DrawShadowMeshRenderItem`이 일반 Draw는 1개짜리, Instancing Draw는 Instance 수만큼 채워 `SV_InstanceID`로 읽음 |
| GS | `b0` | **Shadow 전용** (`DefaultShadowCascadeGS1 ~ 8`) | `FPShadowCascadeConstBuffer`: `matrix LightViewProj[8]` + `uint CascadeCount` + `float3 Padding`(528B). Cascade Shadow를 그리는 동안만 `GSSetConstantBuffers`로 바인딩 | Light마다 |
| PS | `t123 ~ t127` · `s13 ~ s15` | **엔진 예약** (Renderer) | `t127` 원본 SphereMap(`EnvTex` / `EnvironmentMap`) · `t126` Irradiance Map · `t125` Prefiltered Map · `t124` BRDF LUT · `t123` Cascade Shadow Map<br/>`s15` SphereMap 샘플러 · `s14` `Filter_Tri_Linear_Sampler_CLAMP`(BRDF LUT) · `s13` 그림자 비교 샘플러. Material의 텍스처 · 샘플러를 바인딩한 **뒤에** 엔진이 덮어씀 ([IBL](#ibl-image-based-lighting)) | 그리기 호출 |
| PS | `b11` · `t122` (**`DecalRenderPass`에서만** 예약) | **엔진 예약** (Renderer) | `DrawDecalRenderItem`이 Decal을 그릴 때만 `FPDecalConstantBuffer`(`DecalColor` · `Viewport` · `Opacity` · `MinFacing` · `MaxFacing`)를 PS `b11`에, Scene Depth(또는 MSAA Resolve 결과)를 `t122`에 덮어씀. 일반 Mesh Pass에서는 `b11`이 여전히 보통의 Material 슬롯이라 위 `b1, b3~b11` 범위에 포함되지만, **Decal Material**(`DefaultDecalPixelShader`를 쓰는 Material)은 이 두 슬롯을 피해야 합니다 ([Screen Space Decal](#screen-space-decal)) | Decal 항목마다 |

**Mesh Pass의 슬롯은 "절대 번호"입니다.** `FPConstantBufferInfo::Slot`이 곧 셰이더 레지스터 번호이며, 리플렉션이 cbuffer의 `BindPoint`를 그대로 슬롯으로 기록합니다. 따라서 Material cbuffer를 `register(b4)`로 선언하면 해당 스테이지의 `b4`로 갱신됩니다. 뷰포트 상수는 슬롯 `1`, Light 블록은 슬롯 `2`로 등록되어 있습니다.

> [!NOTE]
> 라이트 블록(`b2`)과 Material cbuffer(기본 `b3`)를 **어느 스테이지가 실제로 소비하느냐**는 그 셰이더의 HLSL이 어디서 `#include`하는지에 달려 있습니다. 지금은 `DefaultVertexShader.vsh` · `TerrainVertexShader.vsh`가 `VertexLight.hlsli` 포함을 주석 처리해 VS에는 `LIGHT`/`MATERIAL` cbuffer가 아예 없고, 대신 `DefaultPixelShader.psh`를 비롯한 PS들이 `PixelLight.hlsli`를 포함해 PS 쪽에 바인딩됩니다. Material JSON의 `Parameters`에 적는 `"Type"`도 반드시 이와 일치해야 합니다 (현재는 `"PS"`).

> [!NOTE]
> **Mesh · Gizmo · Normal Pass 모두 같은 절대 슬롯 규칙**을 씁니다. 이전에는 Gizmo · Normal Pass만 오프셋(VS `+2`, PS `+1`, 뷰포트 `1 + Slot`)을 더해 슬롯을 계산해서, 뷰포트 상수(슬롯 `1`)가 VS `b2`에 쓰이며 Normal Matrix 버퍼를 덮어쓰는 문제가 있었습니다. 지금은 오프셋을 없애고 `FPConstantBufferInfo::Slot`을 그대로 레지스터 번호로 사용하며, Normal Matrix는 슬롯 `2`로 등록합니다 (`NormalDebugVertexShader`의 `register(b2)`와 일치). 새 Pass를 만들 때도 오프셋 없이 절대 슬롯으로 등록하세요.

> [!NOTE]
> 뷰포트 상수 버퍼(VS `b1` · PS `b0`/`Slot`)는 뷰포트 시스템과 함께 사라졌습니다. `b1`에는 엔진이 값을 쓰지 않지만 Material cbuffer로 쓰는 것은 피하세요.

`World = Scale × Rotation × Location`, `WVP = World × View × Proj` 로 CPU에서 계산하고, **가능한 모든 행렬의 Inverse · Transpose · InverseTranspose를 함께** `b0`에 전달합니다 (`mInverseTranseposeWV`는 Point Light의 노멀 변환에 사용). 원본 행렬은 전치 없이 전달되므로 셰이더에서는 `mul(mWVP, pos)` 순서로 사용합니다. 셰이더의 `ObejctConstBuffer` 선언은 `MVPConstBuffer`의 멤버 순서(World 4종 → View 4종 → Proj 4종 → WV 4종 → WVP 4종)와 같아야 하며, 기본 Mesh · Gizmo · Normal Debug 셰이더가 이 순서로 확장되었습니다 ([`DefaultVertexShader.vsh`](Engine/ForestPearlEngine/Assets/ShaderResource/DefaultVertexShader.vsh) 참고).

#### 갱신 흐름

```mermaid
flowchart TD
    A["MakeMaterial<br/>ReflectionShader가 cbuffer 크기만큼 CPU 버퍼 생성<br/>Parameters 초기값 SetParameter"] --> B["Actor::Tick<br/>Material.SetParameter(이름, 값)<br/>CPU 버퍼의 해당 오프셋에 memcpy"]
    B --> C["CreateMeshRenderList<br/>Material 상수 버퍼 · Resources · Samplers를 값으로 복사 - 스냅샷<br/>+ Light 블록 추가(슬롯 2)"]
    C --> D["MeshRenderPass - 항목마다<br/>상수 버퍼 Map/memcpy (슬롯 = register 번호)<br/>PSSetShaderResources t# · PSSetSamplers s#"]
    D --> E["MeshRenderPass - 메시마다<br/>Object(MVP) → VS b0 · PS b0"]
    E --> F["Draw"]
```

> [!NOTE]
> 값을 바꾸는 `SetParameter`는 Material의 **CPU 버퍼**만 갱신하고, GPU로의 복사는 Pass가 합니다. `UpdateMaterial()`은 이제 비어 있어 호출할 필요가 없습니다.

Material 값을 다루는 방법은 [커스텀 Material과 상수 버퍼](#8-커스텀-material과-상수-버퍼)를 참고하세요.

### Mesh GPU Instancing

일반 Mesh는 **Instance가 1개여도 항상 `DrawIndexedInstanced`** 로 그립니다. 같은 Mesh · Shader · 상태(`MeshBatchingKey`)의 항목은 Renderer가 자동으로 한 Draw로 묶고, Instance별 데이터(MVP · Material · 사용자 정의 Parameter)는 **StructuredBuffer** 로 전달합니다. `UseInstancing` Flag도, Instancing용 Shader Variant도, 일반 Draw Fallback도 없습니다.

| 구분 | 내용 |
|---|---|
| 데이터 전달 | **ConstantBuffer는 Engine 공용 데이터만**(Light `b2` · SkyLight `b1` · ClipPlane/PlanarReflection `b13`/`b12` · CascadeShadow `b13`). Instance 데이터는 StructuredBuffer: MVP `MeshMVPBuffer`(`t120`, 1280B) · PBR `PBRMaterialBuffer`(`t121`, 64B) · PixelLight `PixelLightMaterialBuffer`(`t119`, 96B) · Shadow `ShadowWorldBuffer`(`t120`, 64B) · **사용자 정의 Buffer**(`t112 ~ t118` 권장) |
| Register Slot | `Assets/ShaderResource/ShaderSlot.hlsli` ↔ `Renderers/FPShaderSlot.h`. Material Texture는 `t119 ~ t121`을 쓰지 말 것 |
| Engine Material | C++ `FPPBRMaterialData`(64B) · `FPPixelLightMaterialData`(96B)(`Renderers/FPEngineMaterial.h`, `sizeof`/`offsetof` static_assert로 HLSL Layout 검증). **Shader Reflection으로 분석하지 않음**. 기존 Material JSON의 `"ConstantBuffer": "MaterialConstBuffer"` + `"Material.BaseColor"` 형식은 Engine Material의 **별칭**으로 인식되어 그대로 동작 |
| Shader Resource Layout | Shader Asset을 만들 때(`MakeVertexShader`/`MakePixelShader`) `RenderingDevice::ReflectShaderResources`가 Texture · Sampler · StructuredBuffer(`D3D_SIT_STRUCTURED`) · ConstantBuffer 이름을 **한 번만** 분석해 `FPShaderResourceLayout`로 Shader Asset에 보관하고, 같은 Shader를 쓰는 Material은 이를 공유(Material마다 Reflection을 반복하지 않음). Engine StructuredBuffer는 이름 · Slot · Stride가 Engine 정의와 같은지 검증하고, 사용자 Buffer가 Engine 예약 Slot(`t119 ~ t127`)을 쓰면 오류를 기록 |
| 사용자 정의 StructuredBuffer | HLSL에서 `struct`와 `StructuredBuffer<T> 이름 : register(t112)`를 선언하고, **Shader Asset JSON**(`Assets/Shader/*.json`)에 `"InstanceBuffers": [{ "Name", "StructureByteStride", "Members": [{ "Name", "Type"(float~float4 · int/uint 계열 · float4x4), "Offset", "ArrayCount" }] }]`를 등록(Slot은 Reflection이 확인, `Offset`/`StructureByteStride`를 생략하면 앞 Member 뒤에 이어 붙여 자동 계산). Layout의 Stride가 Shader와 다르거나 Member가 Element 범위를 벗어나면 Shader 등록 시 오류. 예: `Tri_World`의 `SeasonConstBuffer`, `PROTO2`의 `WaterSettings` |
| Material | `FPMaterial`은 Layout만 참조하고 **Instance 하나의 CPU 데이터**(`std::vector<FPInstanceBufferData>`)만 보관(GPU Buffer는 Renderer가 Batch 단위로 생성). 기존 `SetParameter(Type, "버퍼 이름", "Member 이름", 값)` · `SetParameterElement`/`GetParameter`가 Instance Buffer를 먼저 찾아 같은 이름으로 동작하므로 게임 코드 수정이 없음. C++ 구조체째 전달: `SetStructuredBufferData("WindBuffer", WindData)`(`sizeof`가 등록된 Stride와 다르면 거부, 데이터는 복사해 보관), 멤버 단위: `SetStructuredBufferParameter("WindBuffer", "WindStrength", 1.5f)` |
| Shader 작성 | VS: `uint InstanceID : SV_InstanceID` → `MeshMVPBuffer[InstanceID]`, `VSOutput`에 `nointerpolation uint InstanceID : TEXCOORD7`. PS: 같은 `InstanceID` 입력(**`SV_*` 입력보다 앞에**) → `PBRMaterialBuffer[InstanceID]` 등. 기존 코드를 거의 안 고치려면 `#define FP_MVP_GLOBALS` 후 `MVPData.hlsli`를 include하고 진입 함수 맨 앞에서 `LoadMVPGlobals(InstanceID)`(`mWorld` · `mView` … 전역 변수를 채움)와 `Material = PBRMaterialBuffer[InstanceID];`(`PBR.hlsli`/`PixelLight.hlsli`의 기존 시그니처가 쓰는 전역 `Material`)를 호출 |
| 변환되지 않은 Shader | MeshMVPBuffer를 읽지 않는 VS, 또는 `b0`/`b3 ~ b11` ConstantBuffer를 읽는 PS를 쓰는 Mesh는 **오류를 한 번 Log로 남기고 그리지 않음**(이전 ConstantBuffer 방식으로 잘못 그리지 않음). Ocean · Decal · UI · Effect · Gizmo · PostProcess는 Mesh Pass가 아니므로 기존 ConstantBuffer 방식 유지(`PBR.hlsli`는 `#define FP_MATERIAL_CBUFFER`를 먼저 쓰면 `MaterialConstBuffer(b3)`를 선언) |
| Batch 기준 | `MeshBatchingKey`(NodeName · VS/PS · BlendState · Detail · TwoSided · bIsSky · bUsePlanarForwardReflections · bCustomDepthStencil · StencilRefValue · Texture/Sampler 목록)와 같은 항목을 **제자리 비교**(`IsSameMeshBatch`, 매 프레임 Key 복사 없음). Instance별 값(Transform · Material · 사용자 Buffer 값)은 제외 |
| 정렬 · 묶는 방식 | **Opaque · PreDepth · CustomDepth · Planar Opaque**: 같은 Key를 떨어져 있어도 한 Group으로 모으고 Group의 가장 가까운 항목 거리로 Front to Back(`Grouped`). **Masked(Front to Back) · Translucent(Back to Front) · SkyBox · Effect**: 정렬 순서를 유지한 채 연속된 같은 Key만(`Consecutive`). Batch당 최대 2048 Instance, 넘으면 나눔. Depth만 그릴 때는 PS용 Buffer(Material 등)를 만들지 않고 VS의 사용자 Buffer만 전달 |
| Cascade Shadow | `ShadowBatchingKey`(NodeName · TwoSided)로 Group → `DrawShadowMeshRenderItem`이 Instance별 World Matrix를 `ShadowWorldBuffer`(`t120`)로 올려 **항상** `DrawIndexedInstanced`(GS Instancing · Layered Rendering 그대로). Object ConstantBuffer(`b0`)와 `UseInstancing` 분기 없음 |
| Planar Reflection · SceneCapture | `ReflectedCamera` / Capture Camera 기준으로 Instance별 MVP를 계산. HiddenActors 제외 · Clip Plane · `bFlipCull`은 Batch 전체에 적용. 반사 Texture · ReflectionViewProj · Weight · FresnelBias는 Engine 공용 ConstantBuffer 방식 유지(같은 Resource인 항목만 같은 Batch) |
| Decal | Decal Pass 도 GPU Instancing : `DefaultDecalVertexShader`가 `MeshMVPBuffer`를 읽고, `DefaultDecalPixelShader`는 Instance별 `DecalDataBuffer`(`t118`, `FPDecalInstanceData` 32B : Color · Opacity · MinFacing · MaxFacing) + `PBRMaterialBuffer`(`t121`)를 읽음. Pass 공용 Viewport만 ConstantBuffer(`DecalViewConstBuffer`, `b11`). Alpha Blending 순서가 있으므로 **리스트 순서를 유지한 채 연속된 같은 Material(Shader · Texture · Sampler)** 만 한 Batch로 묶음(`DrawDecalBatch`, 최대 2048). World 역행렬이 유효하지 않은 Decal은 Batch 구성 전에 제외 |
| Global Lighting | Mesh · Ocean · Decal `RenderItem`마다 만들어 복사하던 Light(최대 64개, 9232B) · SkyLight를 `UpdateGlobalLightingData()`가 Frame당 한 번만 만들고 `BindGlobalLightingResources()`(Light `b2` · SkyLight `b1`)와 `BindGlobalIBLResources()`(`t124 ~ t127` · `s14` · `s15`)로 Pass 단위 바인딩(Material의 빈 Texture 항목이 덮어쓰지 않도록 IBL Slot은 Material 바인딩에서 제외) |
| StructuredBuffer 재사용 | `FPAssetManager::MakeStructuredBuffer`가 같은 이름의 Dynamic Buffer를 Capacity(2의 거듭제곱)로 재사용하고 `Map(WRITE_DISCARD)`로 갱신(Draw에는 실제 Instance 수 전달). 이름은 `MeshInstance|Stage|BufferName`으로 Stage · Layout별로 구분. 사용 후 이번 Batch가 바인딩한 Slot만 해제. Device Lost 때는 `ReleaseStructuredBufferData`로 사라지고 자동 재생성 |

**측정 결과** (Release, TEST_CubeField 큐브 N개 · 같은 Mesh/Material · VSync Off). 첫 열은 Instancing 도입 전(Draw마다 `DrawIndexed`):

| N | DrawCall (PreDepth + Shadow + Opaque) | 프레임 시간 (도입 전 → 현재) |
|--:|:-:|:-:|
| 169 | 507 → **3** | 4.23 ms → **2.38 ms** |
| 1,000 | 3,000 → **3** | 26.5 ms → **11.6 ms** |
| 10,000 | 30,000 → **15** (2048 단위 Batch) | 246 ms → **105 ms** |

RenderItem마다 Light 블록(9KB)을 복사하던 비용이 Global Lighting으로 사라져 10,000개 구간이 크게 줄었습니다. PROTO2 타이틀 장면은 전체 510 → **118** (Opaque 216 → 20 · Planar 217 → 21 · Shadow 432 → 40 · PreDepth 216 → 20).

### 메시 · 기즈모 렌더링 (`MeshRenderPass` / `GizmoRenderPass`)

두 Pass는 Topology(`TRIANGLELIST` / `LINELIST`)와 읽는 목록만 다르고 구조가 같습니다.

```mermaid
flowchart TD
    S["Pass 시작<br/>Built-In RenderTarget 바인딩(+ Mesh는 Clear)<br/>상수 버퍼 14개 · Topology (Gizmo는 + DepthStencil State)<br/>Letterbox 뷰포트"] --> C{"CameraList<br/>활성 카메라마다"}
    C --> I{"RenderList<br/>Mesh: Pass마다 카메라 거리 정렬 · Gizmo: Priority 오름차순<br/>(Mesh는 Sky → Opaque → Masked → Translucent 목록 순서대로)"}
    I --> ST["(Mesh) 서브 패스 고정 DepthStencilState · Material의 BlendState 적용<br/>InputLayout · VS / PS 설정 · Material 상수 버퍼 갱신"]
    ST --> MVP["Object 상수 버퍼 b0 갱신 (VS · PS)"]
    MVP --> DR["서브 메시마다<br/>스트림별 IASetVertexBuffers<br/>+ IASetIndexBuffer → DrawIndexed"]
    DR --> I
    I --> C
    C --> RS["카메라마다 ResolveRenderTarget<br/>모든 카메라 뒤 Quad2DRenderPass"]
```

- **텍스처** — `MeshRenderPass`는 항목마다 Material 상수 버퍼 갱신 뒤 텍스처 슬롯을 `PSSetShaderResources(t#)`, 샘플러를 `PSSetSamplers(s#)`로 바인딩합니다 (Gizmo · Normal Pass는 해당 없음).
- **정렬** — 메시는 **카메라 거리**로 정렬합니다([Mesh 정렬](#mesh-정렬-카메라-거리)). `Priority`(값이 작은 항목부터)는 이제 **기즈모(`FPGizmoComponent::SetPriority`)와 UI 텍스트에만** 남아 있습니다.
- **Fill / Cull** — `bFill`은 `ForestPearlEngine::SetbFill(bool)`로 바꾸는 전역 값입니다. **Cull은 Pass마다 다릅니다.** `MeshRenderPass`는 메시마다 `SetRasterizerState(true, !TwoSided)`를 호출하므로 `SetbFill`(Fill은 항상 Solid)과 `SetbCull`(<kbd>F4</kbd>) 모두의 영향을 받지 않고 Material의 `TwoSided`로 결정됩니다. `GizmoRenderPass` · `NormalRenderPass`는 여전히 `bFill` · `bCull` 전역 값으로 Pass 시작 시 한 번 지정합니다.
- **Draw** — Mesh Pass는 Index Buffer로 `DrawIndexed(Index_Cnt, 0, 0)`을, Gizmo Pass는 인덱스 없이 `Draw(VB_Cnt, 0)`을, Normal Pass는 `DrawInstanced(2, VB_Cnt, 0, 0)`을 호출합니다. FBX 로딩 시 코너마다 만든 정점은 `ufbx_generate_indices`로 중복을 병합합니다 ([정점 스트림 분리와 Index Buffer](#정점-스트림-분리와-index-buffer)).
- **깊이 테스트** — `ForestPearlEngine::SetZEnable(bool)`로 전역 On/Off. 꺼지면 Mesh · SceneCapture Pass도 서브 패스의 State를 무시하고 `DS_DEPTH_OFF`를 씁니다. 켜져 있으면 Mesh · SceneCapture는 **서브 패스마다 고정된 State**(Sky · Translucent `DS_DEPTH_WRITE_OFF`, Opaque · Masked `DS_DEPTH_ON`), Gizmo · Normal은 `DS_DEPTH_ON`을 씁니다. 다만 **Opaque 메시 중 `bCustomDepthStencil`인 것은 `DS_DEPTH_ON` 대신 `DS_DEPTH_ON_STENCIL_ON` + `StencilRef`**를 씁니다([Depth Pre-Pass](#depth-pre-pass)).
- **Blend** — Mesh · SceneCapture Pass는 메시마다 Material의 `BlendState`를 걸고 끝나면 `BS_DEFAULT`로 되돌립니다 ([Alpha Blend · BlendState](#alpha-blend--blendstate)). 서브 패스와는 무관하게 Material이 정합니다.
- **카메라** — 활성 카메라를 모두 순회하며, 카메라마다 Render List 전체를 다시 그립니다.
- **Material 상수 버퍼와 Object 상수 버퍼는 메시마다**(카메라 루프 안) 갱신됩니다. 뷰포트는 Pass 시작 때 **한 번**(Letterbox) 지정합니다.

#### Mesh 서브 패스

`MeshRenderPass`(와 `SceneCaptureRenderPass`)는 더 이상 `MeshRenderList` 하나를 순서대로 그리지 않습니다. `CreateMeshRenderList`가 Material의 `Details` · `bIsSky`에 따라 메시를 **4개 목록**에 나눠 담고, 카메라(캡처)마다 아래 순서로 그립니다.

```mermaid
flowchart LR
    CL["CreateMeshRenderList<br/>항목마다 분류"] --> Q{"bIsSky ?"}
    Q -->|true| SK["SkyBoxRenderList"]
    Q -->|false| D{"Detail"}
    D -->|"Opaque (기본)"| OP["OpaqueRenderList"]
    D -->|Masked| MK["MaskedRenderList"]
    D -->|Translucent| TR["TranslucentRenderList"]
    SK --> P1["① SkyBoxRenderPass<br/>DS_DEPTH_WRITE_OFF"]
    OP --> P2["② OpaqueRenderPass<br/>DS_DEPTH_ON (bCustomDepthStencil이면 DS_DEPTH_ON_STENCIL_ON)"]
    MK --> P3["③ MaskedRenderPass<br/>DS_DEPTH_ON"]
    TR --> P4["④ TranslucentRenderPass<br/>DS_DEPTH_WRITE_OFF"]
    P1 --> P2 --> P3 --> P4
```

| 서브 패스 | 목록 | 분류 기준 (Material JSON) | Depth Stencil State | 용도 |
|---|---|---|---|---|
| ① `SkyBoxRenderPass` | `SkyBoxRenderList` | `"bIsSky": true` (`Details` 값은 무시) | `DS_DEPTH_WRITE_OFF` | [SkyBox](#skybox)를 가장 먼저 |
| ② `OpaqueRenderPass` | `OpaqueRenderList` | `"Details": "Opaque"`(기본) | `DS_DEPTH_ON` (`bCustomDepthStencil`이면 `DS_DEPTH_ON_STENCIL_ON` + `StencilRef`, [Depth Pre-Pass](#depth-pre-pass)) | 일반 불투명 메시 |
| ③ `MaskedRenderPass` | `MaskedRenderList` | `"Details": "Masked"` | `DS_DEPTH_ON` | 알파 마스크 메시 (Tri_World의 `Tree` · `Windmill`) |
| ④ `TranslucentRenderPass` | `TranslucentRenderList` | `"Details": "Translucent"` | `DS_DEPTH_WRITE_OFF` | 반투명 메시 — 깊이는 비교만 하고 쓰지 않음 |

- **한 메시를 그리는 코드는 하나**입니다. 네 서브 패스는 목록과 깊이 State 이름만 다르고 모두 `Renderer::DrawMeshRenderItem(RenderItem, CamItem, AssetManager, DepthStencilState)`를 호출합니다(`SceneCaptureRenderPass`는 같은 구조의 `DrawSceneCaptureMeshItem`). 이전에 `MeshRenderPass` 안에 있던 긴 그리기 루프가 이 두 함수로 옮겨졌습니다.
- **정렬은 서브 패스마다** 카메라 거리 기준입니다([Mesh 정렬](#mesh-정렬-카메라-거리)). Sky 목록은 정렬하지 않으며, `bIsSky`만으로 이미 가장 먼저 그려집니다(예전 `SetPriority(-999)` 호출은 삭제됨).
- **깊이 State는 Material이 고르지 않습니다.** 이전 버전의 Material `"DepthStencilState"` 키와 `SetDepthStencilState` / `GetDepthStencilState`는 삭제됐습니다. 예전에 `"DepthStencilState": "DS_DEPTH_WRITE_OFF"`로 반투명을 표현하던 Material은 `"Details": "Translucent"`로 바꿔야 합니다. `ZEnable`(<kbd>F5</kbd>)을 끄면 모든 서브 패스가 `DS_DEPTH_OFF`로 그립니다.
- **BlendState는 여전히 Material이 고릅니다.** `Masked`나 `Opaque`여도 `BlendState` 기본값이 `BS_ADD`라서, `Details`를 바꿔도 블렌드 동작은 자동으로 바뀌지 않습니다([Alpha Blend · BlendState](#alpha-blend--blendstate)).
- **`Masked`는 현재 `Opaque`와 State가 같습니다.** `MaskedRenderPass`가 쓰는 Depth State도 `DS_DEPTH_ON`이고, 마스킹(알파 컷아웃)은 엔진이 하지 않으며 셰이더와 `BlendState`가 결정합니다. 차이는 **그려지는 순서(Opaque 뒤)** 뿐입니다 (코드를 읽어 확인한 내용).
- 같은 구조가 `SceneCaptureRenderPass`에도 적용되므로 거울(`AMirror`)의 캡처에도 SkyBox가 먼저 그려지고 Opaque → Masked → Translucent 순서를 따릅니다.
- **[Ocean](#ocean-gerstner-wave)은 위 4개 목록에 들어가지 않습니다.** 별도 목록(`OceanRenderList`)을 네 서브 패스가 모두 끝난 뒤에 그립니다(평면 반사 캡처에는 그리지 않음).

```json
// Material JSON 예 — 모두 생략 가능 (기본: Opaque · bIsSky false)
{ "Material": { "Name": "Tree_Material", ..., "BlendState": "BS_ADD", "Details": "Masked", "bIsSky": false, ... } }
```

> [!WARNING]
> - `Details`가 `Opaque` · `Masked` · `Translucent`가 아니면 **오류 없이 `Opaque`로** 처리됩니다. `bIsSky`가 `true`이면 `Details`를 무시하고 항상 Sky 서브 패스로 갑니다.
> - **스텐실 State 6종**(`DS_DEPTH_ON_STENCIL_ON` · `DS_DEPTH_OFF_STENCIL_ON` · `DS_DEPTH_WRITE_OFF_STENCIL_ON` · `DS_DEPTH_ON_STENCIL_EQUAL_KEEP` · `DS_DEPTH_ON_STENCIL_EQUAL_INCR` · `DS_DEPTH_ON_STENCIL_NOTEQUAL_KEEP`)는 `LoadEngineAssets()`가 로드합니다. 이 중 **`DS_DEPTH_ON_STENCIL_ON`만** 실제로 쓰입니다 — `CustomDepthStencilPass`와 `OpaqueRenderPass`(`bCustomDepthStencil`인 메시) 둘 다 이름으로 조회합니다([Depth Pre-Pass](#depth-pre-pass)). 나머지 5개는 어떤 Pass도 쓰지 않습니다. StencilRef는 `OMSetDepthStencilState(State, StencilRef = 0)`로 전달할 수 있으며 `DrawMeshRenderItem`이 그 값을 받습니다. 코드를 읽고 `grep`으로 확인했으며 실행해 보지는 않았습니다.


#### Mesh 서브 패스 — Planar Reflection 목록

`Material`의 `"bUsePlanarForwardReflections": true`인 메시(호수 같은 **반사면 자신**)는 위 4개 목록이 아니라 `Details`에 따라 **`PlanarReflectionOpaqueRenderList` · `PlanarReflectionMaskedRenderList` · `PlanarReflectionmTranslucentRenderList`**(`m`은 코드의 실제 오타)로 분류됩니다(`bIsSky`가 먼저). `MeshRenderPass`의 카메라 루프는 이제 다음 순서로 그립니다.

`PlanarReflectionRenderPass(CamItem)` → Sky → **PR Opaque** → Opaque → **PR Masked** → Masked → **PR Translucent** → Translucent → `Resolve`

| 항목 | 내용 |
|---|---|
| 깊이 State · Blend | PR 목록도 같은 서브 패스 규칙(`DS_DEPTH_ON` / `DS_DEPTH_ON` / `DS_DEPTH_WRITE_OFF`)을 쓰고, Opaque는 `bCustomDepthStencil`이면 `DS_DEPTH_ON_STENCIL_ON` + `StencilRefValue` |
| 카메라 루프 안의 상태 복원 | `PlanarReflectionRenderPass`가 RT · 상수 버퍼 · Topology · 뷰포트를 바꾸므로, `MeshRenderPass`는 호출 직후 Mesh RT / 상수 버퍼 14개 / `TRIANGLELIST` / Letterbox 뷰포트를 **다시 설정**합니다. `SceneCaptureRenderPass`도 같은 이유로 상수 버퍼와 Topology를 복원합니다 |
| Pre-Pass | `PreDepthStencilRenderPass`는 여전히 `OpaqueRenderList`만 그리므로, **PR Opaque 메시는 Pre-Pass에 포함되지 않습니다** (코드를 읽어 확인) |

#### Mesh 정렬 (카메라 거리)

메시 컴포넌트의 **`Priority` · `SetPriority()`가 삭제**됐습니다(`RenderProxy::Priority`, `RenderingData::MeshRenderItem::Priority`, `MeshRenderItemCompare` · `UIRenderItemCompare`도 삭제). 대신 각 Pass가 **그리기 직전에** 목록의 인덱스 배열을 카메라 거리로 정렬해 그 순서대로 그립니다. `CreateMeshRenderList`는 더 이상 정렬하지 않습니다.

| 함수 (`Renderer`) | 동작 |
|---|---|
| `CalculateDistanceFromCamera(Item, CamItem)` | `Item.Bounds.Origin`(로컬 Bounds 중심)을 `Scale × Rotation × Location`으로 월드로 옮기고, `CamItem.Location`(이동 행렬)의 위치까지의 **유클리드 거리**를 반환 |
| `SortMeshIndexByDepth(List, CamItem, bFrontToBack)` | `0 … N-1` 인덱스 배열을 거리로 `std::sort`. `true` = 가까운 것부터(앞→뒤), `false` = 먼 것부터(뒤→앞) |
| `SortMeshIndexForShadow(List, CamItem)` | `bCastShadow`인 항목만 남기고 가까운 것부터 정렬 (예전 `continue` 검사를 대신함) |
| `SortUIIndexByPriority(List)` | UI 텍스트를 `Priority` 오름차순으로 정렬한 인덱스 배열 |

| Pass | 순서 | 기준 카메라 |
|---|---|---|
| Pre-Depth (`PreDepthStencilPass`) | 앞→뒤 | 카메라 |
| Opaque · Masked · PlanarReflection Opaque/Masked | 앞→뒤 (Early-Z로 가려진 픽셀의 PS를 줄임) | 카메라 |
| Translucent · PlanarReflection Translucent | **뒤→앞** (알파 블렌딩이 올바르게 겹치도록) | 카메라 |
| Sky | 정렬 없음 | — |
| `PlanarReflectionRenderPass` (반사 RT) | Opaque · Masked 앞→뒤, Translucent 뒤→앞 | `ReflectedCamera` — 단 `Location`은 **원래 카메라의 위치**를 그대로 씀 |
| `SceneCaptureRenderPass` (+ 캡처의 PlanarReflection 목록) | 같은 규칙 | 캡처 카메라 |
| Shadow Map (`CascadeShadowMapMeshRenderPass`) | 앞→뒤 | Light 위치(`CalculateCascadeLightViewProj`가 새로 `OutLightPosition`으로 돌려주고, `UpdateCascadeShadowMaps`가 가장 가까운 Cascade의 위치를 `RepresentativeLightPosition`으로 `CascadeShadowMapRenderPass`에 넘기고 거기서 `ShadowCamItem.Location`에 넣음) |
| Gizmo | `Priority` 오름차순 (변경 없음) | — |
| UI | `Priority` 오름차순 (`SortUIIndexByPriority`) | — |

**정렬용 Bounds** — `FPMeshComponent::RegistMeshRenderList()`가 등록할 때 `CalculateBounds()`(StaticMesh면 FBX AABB에서 만든 로컬 Bounds, [Bounds](#bounds-aabb--boxspherebounds))를 멤버 `LocalBounds`에 저장하고 `RenderProxy::Bounds`에 그 주소를 연결합니다. `SetStaticMesh()`가 다시 등록할 때 함께 갱신되며, 이때 **이전 렌더 항목을 먼저 해제**합니다.

> [!NOTE]
> 코드를 읽어 정리한 것이며 성능은 측정하지 않았습니다.
> - 정렬은 **Pass를 그릴 때마다** 다시 합니다. `MeshRenderPass`는 그림자를 지는 Light마다 Opaque ~ Translucent를 반복하므로([Cascade Shadow Map](#cascade-shadow-map-csm)) 같은 목록을 Light 수만큼, 평면 반사 · SceneCapture · Shadow Map을 그릴 때(Light마다 1번)도 정렬합니다. 비교 함수가 호출될 때마다 월드 행렬 곱과 거리 계산을 다시 하므로(캐시 없음) 메시가 많으면 CPU 비용이 늘어납니다.
> - 거리는 **Bounds 중심까지의 직선 거리**입니다(View 공간 Z 아님). 크거나 길쭉한 메시, 서로 관통하는 반투명 메시는 순서가 틀릴 수 있습니다.
> - 평면 반사 RT를 그릴 때는 반사된 카메라가 아니라 **원래 카메라 위치**로 거리를 재므로, 반사 화면의 Translucent 순서가 실제 반사 시점과 다를 수 있습니다.

#### Depth Pre-Pass

`Renderer::PreDepthStencilRenderPass()`가 새로 생겼고, `ForestPearlEngine::GameLoop()`에서 `ClearDepthStencil()` **바로 뒤**, `SceneCaptureRenderPass()` **앞**에 호출됩니다. 활성 카메라마다 아래 두 단계를 차례로 실행합니다.

```mermaid
flowchart TD
    CL["ClearDepthStencil<br/>(CustomDepthStencil도 Clear)"] --> PRE["PreDepthStencilRenderPass<br/>카메라마다"]
    PRE --> A["① PreDepthStencilPass<br/>OMSetRenderTargets(0, nullptr, BackBufferDepthStencil)<br/>OpaqueRenderList 전체 → DS_DEPTH_ON, StencilRef 0, PS 해제"]
    A --> B["② CustomDepthStencilPass<br/>OMSetRenderTargets(0, nullptr, CustomDepthStencil)<br/>Opaque 중 bCustomDepthStencil이고 StencilRefValue != 1인 메시만<br/>DS_DEPTH_ON_STENCIL_ON, StencilRef = StencilRefValue, PS 해제"]
    B --> SC["SceneCaptureRenderPass → MeshRenderPass(OpaqueRenderPass가 bCustomDepthStencil 메시의 스텐실을 BackBuffer에도 기록) → PostProcessRenderPass → …"]
```

| 항목 | 내용 |
|---|---|
| 시작 설정 | `PreDepthStencilRenderPass()`는 카메라 루프 전에 ① MeshRenderPass와 같은 **Letterbox 뷰포트**(`MeshRenderPass-RT-BuiltIn`의 크기로 `CalculateViewPortSize` → `SetViewPort`), ② Topology `TRIANGLELIST`, ③ 상수 버퍼 14개 슬롯 바인딩(`VSSetConstantBuffers` · `PSSetConstantBuffers`)을 직접 설정합니다. 앞 프레임의 마지막 Pass(Normal · UI 등)가 남긴 상태에 의존하지 않기 위해서입니다 |
| ① Pre-Depth | 컬러 타깃 없이(`OMSetRenderTargets(0, nullptr, DSV)`) **백버퍼 DepthStencil**만 바인딩하고 `OpaqueRenderList`를 모두 그립니다. `DrawMeshRenderItem(..., "DS_DEPTH_ON", 0, true)`의 마지막 인자 `bDisablePixelShader`가 `true`라 **PS를 `nullptr`로 설정**하므로 깊이만 기록됩니다. Masked 처리는 코드에 주석 처리돼 있어 **아직 없음**, Sky · Translucent도 대상이 아닙니다 |
| ② CustomDepthStencil | Built-In `DepthStencil` 에셋 `CustomDepthStencil`(**`D24_S8_UINT`** — 스텐실 비트가 있는 형식, `ScaleX`/`ScaleY` = 1, `ClearStencil` = 0, **`ShaderResource: true`**)에 그립니다. `bCustomDepthStencil`이 `true`인 **Opaque** 메시 중 **`StencilRefValue == 1`은 건너뜁니다**(`continue`) — 이 값은 "Wall(가림막)" 전용으로 예약되어 있고, 아래 "본 패스와의 관계"에서 설명하는 `OpaqueRenderPass`가 그 대신 **BackBuffer 쪽** 스텐실에 직접 기록합니다. 나머지는 `DS_DEPTH_ON_STENCIL_ON` + `StencilRef = StencilRefValue`로 그립니다. Masked / Translucent는 주석 처리(미구현) |
| 본 패스와의 관계 | ①이 백버퍼 깊이를 이미 채워 두므로, 뒤의 `OpaqueRenderPass`가 같은 깊이에서 통과하도록 **`DS_DEPTH_ON`의 `DepthFunc`가 `LESS` → `LESS_EQUAL`로 바뀌었습니다**(`Assets/DepthStencilState/DS_DEPTH_ON.json`). 이 State는 Masked · Gizmo · Normal에도 같이 쓰입니다 (이유는 코드에서 읽은 추정). 같은 이유로 `OpaqueRenderPass`는 이제 `bCustomDepthStencil`인 메시를 `DS_DEPTH_ON` 대신 **`DS_DEPTH_ON_STENCIL_ON` + `StencilRef = StencilRefValue`**로 그려(`Renderer::OpaqueRenderPass`), **BackBuffer 자신의 DepthStencil에도 같은 StencilRef를 기록**합니다 — 이 때문에 `DS_DEPTH_ON_STENCIL_ON.json`의 `DepthFunc`도 `LESS` → `LESS_EQUAL`로 바뀌었습니다(Pre-Depth가 이미 쓴 깊이와 같은 값을 통과시켜야 하므로). 결과적으로 `StencilRefValue == 1`(Wall)인 메시는 **CustomDepthStencil이 아니라 BackBufferDepthStencil에만** 스텐실 값이 남습니다 ([PostProcess](#postprocess-camera-단위) 참고) |
| `ZEnable` | `DrawMeshRenderItem`이 그대로 적용하므로 <kbd>F5</kbd>로 깊이 테스트를 끄면 Pre-Pass도 `DS_DEPTH_OFF`로 그립니다 |
| `ClearDepthStencil` | 백버퍼 외 등록된 모든 DepthStencil을 Clear하는데, 이제 Built-In 에셋(`CustomDepthStencil`)도 `HasDepthStencilInfoData`로 먼저 일반 Info를 찾고 없으면 `GetBuiltInDepthStencilInfoData`로 찾아 Clear합니다 |
| 함수 시그니처 변경 | `DrawMeshRenderItem(RenderItem, CamItem, AssetManager, DepthStencilState, UINT StencilRef = 0, bool bDisablePixelShader = false)`, `RenderingDevice::OMSetDepthStencilState(void*, UINT StencilRef = 0)` (이전엔 StencilRef가 항상 `0`) |

**메시별 값의 전달 경로** — `FPStaticMeshData`(`StencilRefValue`, `bCustomDepthStencil`) → `FPAssetManager::GetStaticMesh`가 `FPStaticMesh::SetStencilRefValue` / `SetCustomDepthStencil`로 복사 → `FPStaticMeshComponent`가 생성자 · `SetStaticMesh`에서 `FPStaticMesh`의 값을 받아 보관 → `SetRenderItemData`가 `RenderItem`에 **포인터**로 넘김 → `CreateMeshRenderList`가 `MeshRenderItem`에 **값으로 복사**.

> [!WARNING]
> - **메시에 켜는 방법**: `FPStaticMeshComponent`의 Setter를 호출합니다. 값은 `RenderProxy`이 **포인터**로 들고 있어 다음 프레임부터 바로 반영됩니다.
>   ```cpp
>   FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, "Sphere_StaticMesh");
>   Mesh->SetCustomDepthStencil(true);   // CustomDepthStencilPass 대상으로 등록 (Opaque 메시만)
>   Mesh->SetStencilRefValue(1);         // 스텐실에 쓸 값. 0 ~ 255로 잘림(clamp). 1은 Wall 전용 값으로 예약(위 참고)
>   ```
>   `GetCustomDepthStencil()` · `GetStencilRefValue()`도 있습니다. **`SetStaticMesh()`를 다시 부르면** 값이 `FPStaticMesh`가 가진 값(`false` / `0`)으로 되돌아갑니다. `FPStaticMeshData`에 필드는 있지만 `FPAssetLoader`가 **StaticMesh JSON에서 읽지는 않으므로** JSON으로 지정할 수는 없습니다 (코드와 `grep`으로 확인).
> - **스텐실 값을 읽는 곳이 있습니다.** `BackBufferDepthStencil` · `CustomDepthStencil` 모두 `D24_S8_UINT` + `ShaderResource: true`라, `CreateDepthStencilStencilSRView`가 **스텐실 채널만 보는 별도 SRV**(`FPDepthStencilData::StencilShaderResourceView`, 포맷 `X24_TYPELESS_G8_UINT`)를 만듭니다. Material JSON `Textures[].TextureType`의 `"StencilTexture2D"`로 이 SRV를 셰이더에 연결할 수 있고, `PostProcessMaterial`이 실제로 두 DepthStencil의 스텐실을 모두 읽습니다 ([PostProcess](#postprocess-camera-단위) 참고).
> - Pre-Pass의 렌더 상태(Rasterizer 등)는 `DrawMeshRenderItem`이 메시마다 지정하는 값을 쓰며 Blend는 Material의 `BlendState`가 그대로 걸리지만, PS가 없어 색은 기록되지 않습니다.

### RenderTarget 합성 (Quad2D) · Letterbox

장면은 이제 **백버퍼에 곧바로 그려지지 않습니다.** `MeshRenderPass`와 `GizmoRenderPass`가 먼저 Built-In RenderTarget에 그리고, `Quad2DRenderPass`가 그 결과를 전체 화면 사각형(Quad)으로 백버퍼에 옮깁니다. 이전의 뷰포트 시스템(`FPViewPortClient`)은 이 구조로 대체되었습니다.

```mermaid
flowchart TD
    CL["ClearDepthStencil<br/>백버퍼 + 모든 DepthStencil Clear"] --> PD["PreDepthStencilRenderPass<br/>RTV 없이 백버퍼 DSV에 Opaque 깊이만 기록"]
    PD --> SC["SceneCaptureRenderPass<br/>(캡처 항목마다 자신의 RenderTarget)"]
    SC --> M1["MeshRenderPass<br/>OMSetRenderTargets(MeshRenderPass-RT-BuiltIn, BackBufferDepthStencil)<br/>RT를 ClearColor로 Clear → Letterbox 뷰포트 → 메시 그리기 → ResolveRenderTarget"]
    M1 --> Q1["Quad2DRenderPass(MeshRenderPass-RT-BuiltIn)<br/>백버퍼에 RT를 전체 화면 Quad로 출력"]
    Q1 --> G1["GizmoRenderPass<br/>같은 RT를 Clear 없이 다시 바인딩 → 기즈모 그리기 → Resolve"]
    G1 --> Q2["Quad2DRenderPass(MeshRenderPass-RT-BuiltIn)<br/>RT를 백버퍼에 다시 출력"]
    Q2 --> N["NormalRenderPass<br/>백버퍼에 직접, Letterbox 뷰포트"]
    N --> CV3["ScreenSpaceCanvasRenderPass<br/>Root Canvas를 각자의 RT에 그린 뒤 백버퍼에 Alpha Blend 합성"]
    CV3 --> U["UIRenderPass<br/>백버퍼에 직접, 전체 화면 뷰포트"]
    U --> P["RenderTargetPresent"]
```

| 단계 | 내용 |
|---|---|
| 대상 RenderTarget | `"MeshRenderPass-RT-BuiltIn"`. `Assets/BuiltIn/RenderTarget/MeshRenderPass_RenderTargetTexture2D-BuiltIn.json` — `RGBA8`, `ScaleX/Y = 1`, `ClearColor = (1, 0, 1, 1)`(마젠타). 깊이 버퍼는 백버퍼 DepthStencil(`BackBufferDepthStencil`)을 그대로 씀 |
| Letterbox | `Renderer::CalculateViewPortSize(Width, Height, …)`가 `FPGameProjectSetting::GetDisplayAspect()`의 기준 화면비를 유지하는 가장 큰 사각형을 구해 가운데 정렬합니다. 창이 기준 화면비보다 가로로 넓으면 높이에 맞추고(좌우 Pillarbox), 아니면 너비에 맞춥니다(위아래 Letterbox). `MeshRenderPass` · `GizmoRenderPass`는 **RenderTarget 크기**로, `NormalRenderPass`는 백버퍼 DepthStencil 크기로 계산해 `SetViewPort`를 호출 |
| 남는 영역 | RenderTarget 크기는 GameSetting 해상도 × Scale입니다(리사이즈 시 `SyncGameSettingData()`로 갱신). Letterbox 바깥은 RenderTarget의 `ClearColor`로 칠해진 채로 Quad에 실려 화면에 보입니다 (현재 마젠타). 백버퍼 자체의 배경색은 `RenderingDevice::BackGroundColor`(`(0, 1, 0, 1)` 초록, `SetBackGroundColor`로 변경) |
| Resolve | MSAA RenderTarget은 `Device.ResolveRenderTarget(포맷, Texture, ResolveTexture)`로 샘플 가능한 텍스처로 만든 뒤 Quad가 `ShaderResourceView`로 읽음. Mesh Pass는 **카메라마다** 그린 뒤 Resolve하고, Quad 출력은 모든 카메라가 끝난 뒤 한 번 |
| Quad 출력 (`Quad2DRenderPass`) | 백버퍼 RTV/DSV 바인딩, `SetRasterizerState(bFill, false)`(Cull 끔), `BS_DEFAULT`(블렌드 끔), Topology `TRIANGLESTRIP`, `DS_DEPTH_OFF`, 전체 화면 뷰포트. View = 단위 행렬, Projection = `MatrixOrthographicOffCenterLH(0, 화면폭, 화면높이, 0, 1, 100)`, World = 화면 크기로 Scale한 `Quad2D_Mesh`를 화면 중앙(`z = 2`)에 배치. `MVPConstBuffer`(1280 byte)를 VS `b0`과 PS `b0`에 올리고, RenderTarget SRV를 `t0`, `Filter_Tri_Linear_Sampler_CLAMP`를 `s0`에 바인딩해 `DefaultQuad2DVertexShader` / `DefaultQuad2DPixelShader`로 `DrawIndexed` |

> [!NOTE]
> 현재 구현에서 눈여겨볼 점은 다음과 같습니다 (코드를 읽어 확인한 내용이며 실행으로 확인하지는 못했습니다).
> - **Gizmo Pass는 자신의 RenderTarget(`GizmoRenderPass-RT-BuiltIn`)을 쓰지 않습니다.** JSON은 로드되어 리소스가 만들어지지만 `GizmoRenderPass`는 `"MeshRenderPass-RT-BuiltIn"`을 그대로 다시 바인딩하고(Clear 주석 처리), 끝나면 `Quad2DRenderPass`로 같은 RenderTarget을 한 번 더 출력합니다.
> - `MeshRenderPass`는 `SetRasterizerState(true, !TwoSided)`를 호출하므로 **Fill이 항상 Solid**입니다. `SetbFill`(<kbd>Space</kbd>)은 `GizmoRenderPass` · `NormalRenderPass` · `SceneCaptureRenderPass`와 `Quad2DRenderPass`에 영향을 줍니다. `Quad2DRenderPass`도 `SetRasterizerState(bFill, false)`를 쓰므로 Fill을 끄면 **합성용 Quad 자체가 와이어프레임으로 그려져** 화면 내용이 보이지 않을 수 있습니다.
> - `NormalRenderPass` · `UIRenderPass`는 RenderTarget을 거치지 않고 백버퍼에 직접 그리므로, Quad 출력 **뒤**에 그려져 항상 화면 맨 위에 보입니다.
> - `Quad2DRenderPass`는 호출될 때마다 `Device.OMSetBackBufferRenderTargets`로 백버퍼를 바인딩한 채 끝나므로, 호출 뒤에는 RTV가 백버퍼입니다 (`MeshRenderPass` 끝에서 Blend만 `BS_DEFAULT`로 복원).

#### 뷰포트 시스템 제거

| 이전 | 현재 |
|---|---|
| `FPViewPortClient` SubSystem — `MainGameViewPort` · `UIViewPort` · `TripleWaySplitViewPort`(3분할) | **생성하지 않음** (`FPGameInstance` 생성자에서 주석 처리). 파일(`FPViewPortClient.h/.cpp`)과 `GetViewPortClient()`는 남아 있으나 쓰지 않음 |
| `CameraItem::ViewPort[]` · `RenderingData::FPViewPort`(+ 뷰포트 상수 버퍼 VS `b1`) | 삭제. 카메라마다 뷰포트를 순회하지 않고 Pass마다 **뷰포트 하나**만 지정 |
| `FPCameraComponent::OnTripleCam()` · `TripleCam` | 삭제 (삭제된 `ShaderCode_Triangle/GameCamera`의 `IA_OnTripleCam`도 함께 제거됨) |
| `FPCameraComponent::RenderTarget` / `DepthStencil` 필드와 `Set/Get…` | 삭제. 카메라는 더 이상 자기 RenderTarget을 지정할 수 없고, 별도 RenderTarget에 비추려면 `FPSceneCaptureComponent`를 사용 |
| `WM_SIZE` 시 모든 ViewPort 재계산 | `Renderer::ResizeRenderTarget`이 스왑체인 · Built-In RenderTarget/DepthStencil을 다시 만듦 ([리사이즈](#리사이즈-rendererresizerendertarget)) |
| VS `b1`(ViewPort 상수 `VertexConst{AniOn, BlendOn}`) | 엔진이 더 이상 채우지 않음. Material cbuffer로 쓰지 않는 편이 안전하지만 `b1` 자체는 비어 있음 |

### PostProcess (Camera 단위)

`Renderer::PostProcessRenderPass()`가 `MeshRenderPass` **바로 뒤**, `GizmoRenderPass` **앞**에 호출됩니다. 카메라에 PostProcess Material을 걸어 두면, `MeshRenderPass`가 그린 결과(Mesh RT)를 그 Material의 Pixel Shader로 다시 한 번 그려 별도의 PostProcess RT에 담고, `Quad2DRenderPass`로 백버퍼에 합성합니다. 걸어 둔 카메라가 하나도 없으면 `PostProcessList`가 비어 있어 **함수가 즉시 return**하므로 기존 파이프라인과 동일하게 동작합니다.

```mermaid
flowchart TD
    CAM["FPCameraComponent::SetPostProcessMaterial(이름)<br/>MakeMaterial(이름, bPostProcess = true)"] --> CPL["CreatePostProcessList<br/>Active && PostProcessMaterial != nullptr인 카메라만"]
    CPL --> M["MeshRenderPass<br/>SceneRenderTarget = &quot;MeshRenderPass-RT-BuiltIn&quot;"]
    M --> PP["PostProcessRenderPass<br/>PostProcess 항목마다"]
    PP --> B1["PostProcessRenderPass-RT-BuiltIn에 OMSetRenderTargets(깊이 없음)"]
    B1 --> B2["Topology TRIANGLESTRIP · Cull Off(RS_SOLID) · BS_DEFAULT · DS_DEPTH_OFF"]
    B2 --> B3["VS = DefaultQuad2DVertexShader(고정) · PS = Material.PixelShader"]
    B3 --> B4["Material의 VS/PS 상수 버퍼 갱신 · Textures[]/Samplers[] 바인딩<br/>(SceneColorTex 등 Mesh RT · Stencil 텍스처 포함 가능)"]
    B4 --> B5["Quad2D_Mesh DrawIndexed → ResolveRenderTarget"]
    B5 --> SR["SceneRenderTarget = &quot;PostProcessRenderPass-RT-BuiltIn&quot;"]
    SR --> Q["Quad2DRenderPass(SceneRenderTarget) → 백버퍼"]
    Q --> G["GizmoRenderPass가 이어서 SceneRenderTarget에 그림"]
```

| 항목 | 내용 |
|---|---|
| 적용 단위 | **카메라**(`FPCameraComponent`). `SetPostProcessMaterial(MaterialName)`이 `FPAssetManager::MakeMaterial(MaterialName, /*bPostProcess=*/true)`로 **새 `FPMaterial`**을 만들어 멤버 `PostProcessMaterial`에 보관하고, `RegistCamera()`가 등록해 둔 `CameraItem::PostProcessMaterial`(`FPMaterialInterface**`, 멤버의 주소)을 통해 Renderer가 매 프레임 역참조합니다. 빈 문자열을 주거나 로드되지 않은 이름을 주면 기존 Material을 지우고 `nullptr`로 되돌립니다(해당 카메라는 PostProcess 없이 그려짐). 소멸자에서 `delete PostProcessMaterial` |
| Vertex Shader 강제 | `MakeMaterial(..., true)`는 Material JSON에 적힌 `VertexShader` 값을 무시하고 **항상 `"DefaultQuad2DVertexShader"`**로 리플렉션합니다 — PostProcess Material은 메시가 아니라 `Quad2DRenderPass`와 같은 전체 화면 Quad를 그리기 때문입니다. `PixelShader` · `Parameters` · `Textures[]` · `Samplers[]`는 일반 Material과 같은 방식으로 읽습니다 |
| 대상 RenderTarget | `"PostProcessRenderPass-RT-BuiltIn"`(`Assets/BuiltIn/RenderTarget/PostProcessRenderPass_RenderTargetTexture2D-BuiltIn.json`, `LoadEngineAssets()`가 추가 로드) — 해상도 · 포맷은 Mesh RT와 같은 Built-In 규칙을 따름 ([Built-In 에셋](#built-in-에셋)) |
| 입력 텍스처 | PostProcess Material이 `Textures[]`에 `"TextureType": "RenderTargetTexture2D"`로 `"MeshRenderPass-RT-BuiltIn"`을 가리키면 **PostProcess 전 화면(Scene Color)**을 그대로 샘플링할 수 있습니다. 깊이 · 스텐실을 읽으려면 `"DepthStencilTexture2D"` / `"StencilTexture2D"`로 `BackBufferDepthStencil` · `CustomDepthStencil`을 가리킵니다 ([Texture](#texture)) |
| `SceneRenderTarget` | `Renderer`의 멤버 변수(기본값 `"MeshRenderPass-RT-BuiltIn"`). `MeshRenderPass`가 매 프레임 Mesh RT로 재설정하고, `PostProcessRenderPass`가 **무언가를 그렸다면**(`bDrawn == true`) PostProcess RT로 바꿉니다. `GizmoRenderPass`는 하드코딩된 Mesh RT 이름 대신 **이 변수**를 읽어 기즈모를 올바른(가장 마지막으로 완성된) RT 위에 이어 그립니다 |
| 다중 카메라 | `PostProcessList`의 각 항목을 **순서대로** 같은 PostProcess RT에 덮어 그립니다(매 항목 `OMSetRenderTargets`로 Clear 없이 재바인딩). 활성 카메라가 여럿이고 그중 일부만 PostProcess Material을 가지면, Mesh RT는 모든 카메라가 함께 그린 **합성 결과**이므로 PostProcess는 카메라별이 아니라 **화면 전체**에 한 번씩 적용됩니다 |
| MVP | Quad2D와 같은 `MakeQuad2DMVP(DisplayWidth, DisplayHeight)`(`Quad2DRenderPass`와 공유하도록 분리된 함수)로 계산한 정사영 MVP를 Material의 VS · PS `b0`에 올립니다 |

> [!NOTE]
> - `PostProcessRenderPass`가 그릴 게 하나도 없으면(`PostProcessList`가 비었거나 `bDrawn == false`) `Quad2DRenderPass`를 호출하지 않고 **그냥 return**하므로, `SceneRenderTarget`은 `MeshRenderPass`가 설정한 값(Mesh RT) 그대로 남고 `GizmoRenderPass`는 평소처럼 Mesh RT에 그립니다.
> - PostProcess Material의 텍스처 리플렉션은 **`Texture2DMS`**(MSAA 멀티샘플 텍스처)도 허용합니다 — `BackBufferDepthStencil` / `CustomDepthStencil`의 스텐실 SRV는 프로젝트 MSAA 설정을 그대로 받으므로, `GameSetting.json`의 `MSAA`가 1보다 크면 HLSL에서 `Texture2DMS<uint2>`로 선언하고 `.Load(TexelPos, SampleIndex)`로 읽어야 합니다(`FPMaterial::SetNamedTexture`가 `RenderTargetTexture2D` / `DepthStencilTexture2D` / `StencilTexture2D`에 대해 `Texture2D`뿐 아니라 `Texture2DMS`도 호환 타입으로 인정).
> - PS에서 샘플링을 마친 뒤 `PostProcessRenderPass`는 바인딩했던 모든 텍스처 슬롯을 `nullptr`로 되돌립니다(`PSSetShaderResources(Slot, 1, nullptr)`) — 같은 리소스가 바로 다음 Pass에서 **렌더 타깃으로도** 쓰일 수 있기 때문입니다.

**데모 — Tri_World `AWall` / `PostProcessMaterial`** ([Demo 프로젝트](#-demo-프로젝트--tri_world) 참고)

| 구성 | 내용 |
|---|---|
| `AWall` | `Plane_StaticMesh` 하나. `SetStencilRefValue(1)` + `SetCustomDepthStencil(true)` — 위 [Depth Pre-Pass](#depth-pre-pass)의 "본 패스와의 관계"에 따라 `OpaqueRenderPass`가 이 메시의 스텐실 `1`을 **`BackBufferDepthStencil`에** 기록(`CustomDepthStencilPass`에서는 건너뜀) |
| `Player`(ToonLink) | 모든 서브메시(`BodyAndHat` · `Hair` · `Eye` · …)에 `SetStencilRefValue(8)` + `SetCustomDepthStencil(true)` — `CustomDepthStencilPass`가 `CustomDepthStencil`에 스텐실 `8`을 기록 |
| `PlayerCamera` | `SetPostProcessMaterial("PostProcessMaterial")` — `PostProcessMaterial.json`은 `PixelShader: "PostProcessPixelShader"`, `Textures[]`로 `SceneColorTex`(`MeshRenderPass-RT-BuiltIn`, `RenderTargetTexture2D`) · `WallStencilTex`(`BackBufferDepthStencil`, `StencilTexture2D`) · `CustomStencilTex`(`CustomDepthStencil`, `StencilTexture2D`)를 연결 |
| `PostProcessPixelShader.psh` | 픽셀마다 `CustomStencilTex`로 **ToonLink(8)** 여부를 먼저 확인하고, 아니면 원래 색을 그대로 반환. ToonLink이면 `WallStencilTex`로 그 픽셀에서 실제로 보이는 표면이 **Wall(1)**인지 확인해, 그렇다면 **Wall에 가려진 ToonLink를 주황색으로 덧칠**(벽 뒤 캐릭터를 비춰 보이게 하는 X-Ray 아웃라인 효과) |

### Built-In 에셋

**Built-In 에셋**은 엔진이 화면 해상도를 따라가며 직접 소유하는 에셋입니다. 게임이 로드하는 일반 에셋과 달리 **`Assets/BuiltIn/` 아래에만 있고(엔진 에셋 루트 고정, `AssetOwner` 인자 없음)**, `AssetManager`의 별도 저장소(`LoadedBuiltIn…`)에 보관되며 해상도가 바뀌면 크기를 다시 계산해 재생성됩니다.

| 종류 | 폴더 | 로더 (`FPAssetLoader`) | 엔진이 기본 로드하는 에셋 |
|---|---|---|---|
| StaticMesh | `BuiltIn/StaticMesh/` | `LoadBuiltInStaticMesh(file)` | `Quad2D_Mesh.json` |
| Vertex Shader | `BuiltIn/Shader/` (소스 `BuiltIn/ShaderResource/`) | `LoadBuiltInVertexShader(file)` | `DefaultQuad2DVertexShader.json` |
| Pixel Shader | `BuiltIn/Shader/` | `LoadBuiltInPixelShader(file)` | `DefaultQuad2DPixelShader.json` |
| RenderTarget (Texture2D) | `BuiltIn/RenderTarget/` | `LoadBuiltInRenderTargetTexture2D(file)` | `MeshRenderPass_…`, `GizmoRenderPass_…`, `PostProcessRenderPass_RenderTargetTexture2D-BuiltIn.json`([PostProcess](#postprocess-camera-단위)) |
| DepthStencil | `BuiltIn/DepthStencil/` | `LoadBuiltInDepthStencil(file)` | `BackBufferDepthStencil.json` · `CustomDepthStencil.json`([Depth Pre-Pass](#depth-pre-pass)) |
| Material | `BuiltIn/Material/` | `LoadBuiltInMaterial(file)` | 없음 (`DefaultQuad2DMaterial.json`은 있지만 로드하지 않고 `Quad2DRenderPass`가 셰이더 · 텍스처 · 샘플러를 직접 바인딩) |

`LoadEngineAssets()`가 위 항목을 로드하고, `AllAssetDataCreate()`가 `BuiltIn Mesh 버퍼 → BuiltIn Vertex/Pixel Shader → BuiltIn RenderTarget → BuiltIn DepthStencil` 순으로 GPU 리소스를 만듭니다. `EX)…json`으로 시작하는 파일은 로드되지 않는 **작성 예시**입니다.

**크기와 MSAA는 JSON이 아니라 엔진이 정합니다.** RenderTarget · DepthStencil JSON에는 픽셀 크기 대신 `ScaleX` / `ScaleY`를 적고, `MakeBuiltInRenderTarget` / `MakeBuiltInDepthStencil`이 `GameSetting`의 `Width × ScaleX`, `Height × ScaleY`로 크기를 계산하며, **MSAA는 항상 `FPGameProjectSetting::GetMSAA()`** 로 덮어씁니다 (`Renderer::InitializeRenderer`가 C++로 등록하던 `BackBufferDepthStencil` 정보도 JSON으로 옮겨졌습니다).

```json
// BuiltIn/RenderTarget/MeshRenderPass_RenderTargetTexture2D-BuiltIn.json
{
  "Name": "MeshRenderPass-RT-BuiltIn",
  "Type": "Texture2D",
  "ScaleX": 1, "ScaleY": 1,
  "RenderTargetFormat": "RGBA8",
  "ClearColor": [ 1.0, 0.0, 1.0, 1.0 ],
  "MipMap": false
}
```
```json
// BuiltIn/DepthStencil/BackBufferDepthStencil.json
{
  "Name": "BackBufferDepthStencil",
  "ScaleX": 1.0, "ScaleY": 1.0,
  "DepthStencilFormat": "D24_S8_UINT",
  "ClearDepth": 1.0, "ClearStencil": 0,
  "ShaderResource": true
}
```
```json
// BuiltIn/Shader/DefaultQuad2DVertexShader.json  (일반 Shader JSON과 같은 형식)
{ "Name": "DefaultQuad2DVertexShader", "Path": "DefaultQuad2DVertexShader.vso", "InputLayout": "Default" }
```

| JSON 키 | RenderTarget | DepthStencil | 비고 |
|---|:-:|:-:|---|
| `Name` | ✔ | ✔ | 등록 이름 (`GetRenderTargetData(Name)`으로 조회) |
| `Type` | ✔ | — | `"Texture2D"` |
| `ScaleX` / `ScaleY` | ✔ | ✔ | 실수. 최종 크기 = GameSetting 해상도 × Scale |
| `RenderTargetFormat` | ✔ | — | 예: `"RGBA8"` |
| `DepthStencilFormat` | — | ✔ | 예: `"D32F"`, `"D24_S8_UINT"` |
| `ClearColor` | ✔ | — | `[r, g, b, a]` |
| `ClearDepth` / `ClearStencil` | — | ✔ | `ClearDepthStencil()`이 사용 |
| `MipMap` | ✔ | — | `true` / `false` |
| `ShaderResource` | — | ✔ | `true`면 깊이를 텍스처로 읽을 수 있게 SRV 생성(`CreateDepthStencilSRView`). 스텐실 채널이 있는 포맷(`D24_S8_UINT` · `D32F_S8X24_UINT`)이면 **스텐실만 읽는 SRV**도 함께 생성됨(`CreateDepthStencilStencilSRView` → `FPDepthStencilData::StencilShaderResourceView`, [Texture](#texture)) |

> [!NOTE]
> `BackBufferDepthStencil`은 이제 `D32F`가 아니라 **`D24_S8_UINT`** + `ShaderResource: true`입니다. 백버퍼의 DepthStencil 자체에 스텐실 채널이 생겨, `OpaqueRenderPass`가 `bCustomDepthStencil`인 메시를 그릴 때 거기에도 `StencilRefValue`를 기록할 수 있게 됐습니다([Depth Pre-Pass](#depth-pre-pass)의 "본 패스와의 관계" 참고). `CustomDepthStencil`도 `ShaderResource: false` → `true`로 바뀌어, 두 DepthStencil 모두 PostProcess Material에서 `"StencilTexture2D"`로 읽을 수 있습니다([PostProcess](#postprocess-camera-단위)).

**`Quad2D_Mesh`** — FBX가 아니라 JSON에 정점 배열이 **직접** 들어 있는 Built-In StaticMesh입니다.

| 키 | 형식 |
|---|---|
| `Name` · `NodeName` | 문자열 |
| `Position_Vertices[]` | `{ "x", "y", "z" }` |
| `Normal_Vertices[]` | `{ "nx", "ny", "nz" }` |
| `Color_Vertices[]` | `{ "r", "g", "b", "a" }` |
| `UV_Vertices[]` | `{ "u", "v" }` |
| `Tangent_Vertices[]` | `{ "x", "y", "z", "w" }` (`w` 기본 1) |
| `Index[]` | `{ "A", "B", "C" }` (삼각형 1개) |
| `VertexAdjacency[]` | 정점별 인접 정보 — 정수 목록의 배열 |

각 배열은 생략할 수 있고(빈 스트림), 값이 생략된 키는 `0`(`Tangent.w`는 `1`, 색은 `1`)으로 채워집니다. `Quad2D_Mesh`는 `±0.5` 크기의 정점 4개(`TRIANGLESTRIP`용)이며, 화면 해상도로 Scale해서 사용합니다.

> [!NOTE]
> Built-In Vertex/Pixel Shader의 HLSL 소스는 `Assets/BuiltIn/ShaderResource/`에 있지만, 엔진 프로젝트의 FxCompile 출력은 다른 셰이더와 같은 `Assets/ShaderResource/bin/`입니다. 로더는 Built-In 셰이더 JSON의 `Path`를 `ShaderResource/bin/` 기준으로 찾습니다.

### Per-Pixel Light · Normal Line

한 프레임에서 Light와 Normal Line이 어떻게 만들어지고 그려지는지 정리합니다.

```mermaid
flowchart LR
    DL["FPDirectionalLightComponent<br/>FPPointLightComponent"] -->|"등록"| LL["FPLightRenderProxyList"]
    LL --> CL["CreateLightRenderList<br/>Active 라이트 값 복사"]
    CL --> CM["CreateMeshRenderList<br/>메시마다 LightItem(최대 64개) 구성<br/>PS b0 Object, PS b2 Light, PS b3 Material"]
    CM --> MP["MeshRenderPass<br/>VS: 노멀 · posv를 View 공간으로 변환해 보간<br/>PS(DefaultPixelShader): CalculateLight 픽셀 계산"]
    SM["FPStaticMeshComponent"] -->|"자동 생성"| NL["FPGizmoNormalLineComponent"]
    NL -->|"등록"| NR["FPMeshNormalRenderProxyList"]
    NR --> CN["CreateNormalRenderList<br/>Normal Matrix 계산"]
    CN --> NP["NormalRenderPass<br/>bNormal = true 일 때만"]
```

#### Light (Directional · Point)

Light는 **컴포넌트 → `FPLightRenderProxyList` → `CreateLightRenderList`(값 복사) → `CreateMeshRenderList`(메시마다 `LIGHT` 상수 버퍼 하나로 묶음) → `DefaultPixelShader`의 `CalculateLight()`** 순서로 처리됩니다. VS(`DefaultVertexShader.vsh`)는 이제 라이팅을 계산하지 않고, 노멀을 View 공간으로 변환(`mInverseTranseposeWV`)하고 `posv`(View 공간 위치)를 구해 PS로 넘기기만 합니다. 실제 Diffuse · Specular · Ambient · Emissive 계산은 **픽셀 셰이더**(`PixelLight.hlsli`)에서 픽셀 단위로 이루어집니다(Per-Pixel Light).

> [!NOTE]
> `LIGHT` 구조체와 `LightConstBuffer`는 `PixelLight.hlsli`에서 새 **`LightData.hlsli`** 로 옮겨져 [PBR](#pbr-metallic--roughness) 경로와 공유합니다(`VertexLight.hlsli`는 아직 자기 선언을 씀). `LIGHT`를 직접 다시 선언하는 커스텀 HLSL은 `float2 Padding_2; float Strength;`로 맞춰야 합니다.
>
> 라이트 계산 코드는 `VertexLight.hlsli`(Per-Vertex) · `PixelLight.hlsli`(Per-Pixel) 두 파일에 거의 동일한 내용으로 중복돼 있습니다. 기존 `Light.hlsli`는 삭제되었습니다. `DefaultVertexShader.vsh`는 `#include "VertexLight.hlsli"`와 `CalculateLight` 호출을 모두 주석으로만 남겨 둬서, 주석을 풀면 Per-Vertex 경로로 되돌릴 수 있는 상태입니다. 현재 활성 경로는 PS 쪽(Per-Pixel)입니다.

| 클래스 | 설명 |
|---|---|
| `FPLightComponentBase` | `FPSceneComponent`를 상속만 하는 **빈 뼈대**(생성자/소멸자뿐). 예전엔 여기 있던 `FPLightConstantBuffer`·`RegistLightRenderList` 등이 모두 아래 `FPLightComponent`로 옮겨졌습니다 — Directional/Point류와 전혀 다른 데이터를 갖는 `FPSkyLightComponent`가 같은 조상을 공유하면서도 불필요한 필드를 물려받지 않도록 분리한 것입니다 |
| `FPLightComponent` (`FPLightComponentBase` 상속) | Directional/Point/Spot/Rect 라이트의 공통 베이스. `FPLightConstantBuffer`(Direction · Range · **Strength** · Diffuse · Ambient · Specular · Attenuation · LightColor · LightType)를 들고 `FPLightRenderProxyList`에 등록(`RegistLightRenderList`)합니다. `SetActive` · `SetDirection` · `SetRange` · `SetStrength` · `SetDiffuse` · `SetAmbient` · `SetSpecular` · `SetAttenuation` · `SetLightColor` + 읽기용 **`GetDirection()`** · **`GetLightColor()`**(신규, 둘 다 `const`) — 게임 코드가 Tick마다 빛의 방향·색을 읽어야 할 때 쓰며([TEST_PBR의 `ALightColorSphere`](#-dev-테스트-프로젝트--test_pbr)가 예시) |
| `FPLightComponent` → `FPDirectionalLightComponent` | `LightType_Direction`. 생성자에서 기본값을 채우고 렌더 목록에 등록 생성자에서 `AssetManager->CreateCascadeShadowMap(CascadeCount, ShadowResolution)`으로 **Cascade Shadow Map을 만들고** `FPCascadeShadowRenderProxyList`에도 등록합니다. 그림자 설정 Setter는 [Cascade Shadow Map](#cascade-shadow-map-csm) 참고 |
| `FPLightComponent` → `FPLocalLightComponent` → `FPPointLightComponent` | `LightType_Point`. 위치(컴포넌트의 월드 위치)와 `Range` · `Attenuation`을 사용 |
| `FPSpotLightComponent` · `FPRectLightComponent` | 헤더만 있는 골격. `FPLightType`에는 `LightType_Spot` · `LightType_Rect`가 정의되어 있지만 셰이더는 아직 계산하지 않음(결과 0) |
| `FPSkyLightComponent` (`FPLightComponentBase` 직접 상속, `FPLightComponent`는 거치지 않음) | **더 이상 골격이 아니라 실제로 동작합니다.** `FPLightRenderProxyList`가 아니라 별도의 `FPSkyLightRenderProxyList`에 등록됩니다 — 아래 [Environment Mapping](#environment-mapping-sky-light--sphere-map) 참고 |

| 기본값 | Directional | Point |
|---|---|---|
| Direction | `(0, 1, 0)` | `(0, 0, 0)` (사용 안 함) |
| Range | `1000` | `10` |
| Strength *(신규)* | `1.0` | `1.0` |
| Diffuse | `(1, 1, 1, 1)` | `(1, 1, 1, 1)` |
| Ambient | `(0.2, 0.2, 0.2, 1)` | `(0, 0, 0, 1)` |
| Specular · Attenuation · LightColor | `(1, 1, 1, 1)` | `(1, 1, 1, 1)` |

> `SetDirection`은 이제 방향을 **정규화만** 합니다. 이전처럼 부호를 반전하지 않으며, 렌더러가 메시마다 "광원 쪽을 향하는 방향"으로 뒤집어 전달합니다 (`Direction = (0, -1, 0)`처럼 **빛이 나아가는 방향**을 그대로 넣으면 됩니다).

**Light 상수 버퍼 (`b2`)**

라이트마다 `LightDataItem`(144 byte)을 만들고 최대 `Light_MAX = 64`개를 `LightItem` 하나로 묶어 **PS `b2`**에 전달합니다(`CreateMeshRenderList`가 `MeshRenderData.PixelConstBuffer`에 등록 — VS 쪽 등록 줄은 주석 처리됨). 크기는 `16 + 64 × 144 = 9232 byte`입니다 ([상수 버퍼 크기가 9232 byte로 확장](#상수-버퍼)된 이유).

```cpp
// Renderers/FPRenderingCommon.h
struct alignas(16) LightDataItem {
    unsigned int LightType; unsigned int padding[3];   // HLSL 배열 요소는 16 byte 단위로 해석되므로 패딩 필수
    FPVector4 LightPosition;                           // 라이트의 월드 위치 (Location 행렬의 4행)
    FPVector4 Direction;
    float Range; float padding_2[2]; float Strength;     // Strength가 예전 패딩 자리를 사용 → 크기는 144 byte 그대로
    FPVector4 Diffuse, Ambient, Specular, Attenuation, LightColor;
};
struct alignas(16) LightItem { unsigned int LightCnt; unsigned int Padding[3]; LightDataItem Light[Light_MAX]; };
```

```hlsl
// Assets/ShaderResource/PixelLight.hlsli — 기본 Mesh PS가 포함 (Per-Pixel, 현재 활성 경로)
cbuffer LightConstBuffer    : register(b2) { uint LightCnt; float3 Padding; LIGHT Light[Light_MAX]; };  // 9232 byte
cbuffer MaterialConstBuffer : register(b3) { MATERIAL Material; };   // BaseColor · Diffuse · Ambient · Specular · Roughness · Emissive(96 byte) — Material JSON의 Parameters로 채워짐
void CalculateLight(float4 posv, float4 nrm, matrix mView, matrix mInverseView, out float4 OutDiffuse, out float4 OutSpecular, out float4 OutEmissive, out float4 OutAmbient);   // mInverseView(b0)가 추가됨 — 환경맵 반사용
// VertexLight.hlsli 쪽은 여전히 float4 CalculateLight(posv, nrm, mWV, mView, mInverseTranseposeWV) 하나만 돌려줌(비활성 경로, 시그니처가 다름)
// PixelLight.hlsli의 CalculateLight 전방 선언은 예전에 OutAmbient가 빠져 정의와 달랐고, 지금은 같게 고쳐짐
```

> [!NOTE]
> `PixelLight.hlsli`에는 **3개 `out` 매개변수짜리 `CalculateLight` 전방 선언도 그대로 남아 있습니다**(실제 정의는 4개짜리). HLSL은 매개변수 개수가 다르면 오버로드로 취급해 컴파일은 되지만, 그 3개짜리 선언에 대응하는 정의가 없으므로 — 아무도 그 오버로드를 호출하지 않는 한 문제가 되지 않는 죽은 선언입니다. [Environment Mapping](#environment-mapping-sky-light--sphere-map) 추가 당시 전방 선언을 같이 고치지 않은 흔적으로 보입니다.

> [!IMPORTANT]
> 이전에는 라이트마다 슬롯을 하나씩 차지해 Material 슬롯이 라이트 수에 따라 밀렸지만, 지금은 **`b2` = Light 블록(항상 1개), `b3` = Material로 고정**입니다. 라이트가 0개여도(`LightCnt = 0`) 위치는 바뀌지 않습니다.

**계산 방식 (`PixelLight.hlsli`)**

`CalculateLight`는 더 이상 색 하나를 `return`하지 않고 **`Diffuse` · `Specular` · `Emissive`를 각각 `out` 매개변수로 돌려줍니다.** 세 값을 어떻게 섞을지는 `CalculateLight`가 아니라 **그 결과를 받는 각 Pixel Shader**가 결정합니다(아래 "기본 셰이더" · "Specular Map" 참고).

| 항목 | 내용 |
|---|---|
| 초기화 | `OutDiffuse = OutSpecular = (0,0,0,0)`, `OutEmissive = Material.Emissive × Material.BaseColor`로 시작한 뒤 `LightCnt`만큼 반복해 `DirLight`/`PointLight`가 `OutDiffuse`/`OutSpecular`에 `inout`으로 **누적** |
| Directional · Point 공용 | `DirLight`/`PointLight`는 노멀 · 위치 변환 행렬을 받지 않습니다. **VS가 이미 View 공간으로 변환해 보간해 준 값**을 그대로 씀(`N = Normal`, 추가 행렬 곱 없음). 뷰 벡터 `V = normalize(-posv)`(`posv`도 VS에서 View 공간으로 변환되어 보간됨, `w = 0`) |
| Directional | 렌더러가 메시마다 `Direction`을 정규화 → **부호만 반전**해 전달(이전의 `World` 역행렬 곱은 삭제됨). 셰이더가 `mul(mView, Direction)`으로 View 공간으로 변환해 사용 |
| Point | 광원 위치 = `mul(mView, LightPosition)`. 감쇠 `att = 1 / max(Attenuation.x + y·d + z·d², 0.0001)`, 추가로 `Fade = 1 - smoothstep(Range × 0.8, Range, Distance)`로 `Range` 경계를 부드럽게 0까지 줄임. **`Ambient`에도 `att`를 곱하도록 고쳐짐**(이전엔 `Fade`만 곱했음) |
| Diffuse | Half-Lambert에서 **일반 Lambert로 변경**: `LambertLight()`가 `max(dot(N, L), 0) × LightDiffuse × MaterialDiffuse`를 반환(`saturate` 제거, `Ambient` 인자는 여전히 받지 않음). 결과에 `Material.BaseColor`를 곱한 뒤 `Ambient`와 합쳐 `(Diff + Amb) × LightColor`로 `OutDiffuse`에 누적 |
| Specular | `SpecularBlinPhongLight()`(`SpecularBlinPhong.hlsli`) — Half Vector `H = normalize(L + V)`, `Shininess = lerp(128, 2, saturate(Material.Roughness.r))`, `pow(saturate(dot(N, H)), Shininess) × LightSpecular × MaterialSpecular`. 반환값의 `saturate`는 **제거됨**. `dot(N, L) ≤ 0`이거나 `L + V`가 0에 가까우면 0. `Spec × LightColor`를 `OutSpecular`에 누적 |
| Ambient | `LightData.Ambient × Material.Ambient × Material.BaseColor`로 분리 계산해 `Diffuse` 쪽에 합산(별도 출력은 없음) |
| Strength *(신규)* | `DirLight` · `PointLight`가 누적할 때 **`LightData.Strength`를 곱함** — `(Diff + Amb) × LightColor × Strength`, `Spec × LightColor × Strength`. `VertexLight.hlsli`에도 같은 곱이 추가됨. 위 Diffuse · Specular 행의 식 뒤에 이 배율이 붙음 |
| Ambient(Env) *(신규)* | 라이트 반복문이 끝난 뒤 **조건 없이 매번** `EnvLight(posv, mInverseView, nrm, OutAmbient)`를 호출해 `OutAmbient`(4번째 `out`)를 채웁니다. 이름은 비슷하지만 바로 위 "Ambient"(라이트별 `LightData.Ambient`)와는 **무관한 별도 값**입니다 — [Environment Mapping](#environment-mapping-sky-light--sphere-map) 참고 |
| 클램프 | **파이프라인 전체에서 `saturate`가 사라졌습니다**(`LambertLight` · `SpecularBlinPhongLight` 내부, 그리고 예전의 `saturate(Diff+Spec+Amb)` 모두). 값이 1을 넘어도 그대로 누적되므로 라이트가 겹치면 과다 노출처럼 보일 수 있습니다 |
| 버그 수정 | `switch`는 **Directional · Point 모두 `DirLight`/`PointLight`를 호출해 `OutDiffuse`/`OutSpecular`에 누적** — `VertexLight.hlsli`(비활성 경로)에만 남아 있던 "Directional이 덮어써 Point 결과를 지우는" 버그는 여전히 고쳐진 상태 |
| Spot · Rect | 타입 정의만 있고 실제 계산 호출은 주석 처리되어 있어 여전히 **기여하지 않음**(`OutDiffuse`/`OutSpecular`에 0을 더함) |
| 노멀 | `NORMAL_VERTEX`(`nx, ny, nz`) 스트림(Input Slot 1). FBX 로딩 시 노드의 `node_to_world`로 변환 후 정규화해 저장. VS가 `mInverseTranseposeWV`로 View 공간 변환 후 `TEXCOORD2`로 넘기고, PS는 `IsFrontFace`가 거짓이면(`TwoSided` 뒷면) `nrm = -nrm`으로 뒤집음 |

> [!NOTE]
> `LambertLight.hlsli` · `SpecularBlinPhong.hlsli`는 `VertexLight.hlsli`(비활성)도 함께 `#include`하므로 Lambert/Specular **공식 변경은 두 경로 모두에 적용**됩니다. 다만 `VertexLight.hlsli`의 `CalculateLight`/`DirLight`/`PointLight`는 여전히 예전 방식대로 **`float4`를 `return`하고 `saturate(Diff+Spec+Amb)`로 합쳐서 돌려주므로**, `PixelLight.hlsli`와 함수 시그니처(`out` 매개변수 유무)·최종 합성 방식이 서로 다릅니다 — Per-Vertex 경로를 다시 켜려면 이 차이를 맞춰야 합니다.

> [!NOTE]
> `saturate` 제거로 반사광이 더 쉽게 튀므로, `Terrain_Material.json`의 `Material.Specular`를 `(0,0,0,1)`로 꺼고 `Material.Roughness.r`을 `0.5` → `1.0`으로 낮춰(Shininess 감소) 지형이 과다 노출되지 않도록 함께 조정했습니다.

> [!NOTE]
> `WindmillWingBody.psh`에는 디버그용 변수(`nrm_col`)와 주석 처리된 대체 `return`문이 남아 있어, Specular·Half-Lambert·Per-Pixel 전환을 디버깅하던 흔적으로 보입니다.

> [!NOTE]
> `CreateMeshRenderList`는 **메시마다** 9232 byte의 `LIGHT` 블록을 만들어 `RenderingData::MeshRenderItem`에 복사하므로 메시 수 × 프레임에 비례해 비용이 듭니다 (커밋 메모: "최적화는 추후에 진행"). 활성 라이트가 적을수록 `LightCnt`만큼만 셰이더가 반복하지만, 복사 크기는 항상 고정입니다.

**Specular Map (텍스처로 반사광 세기 지정) — `DwarfPixelShader`**

Dwarf 캐릭터용 `Assets/ShaderResource/DwarfPixelShader.psh`(Tri_World)는 `TexDiff`(`t0`) 외에 `TexSpec`(`t1`) 텍스처를 추가로 샘플링해 `SpecularLit`에 곱합니다: `col = DiffuseLit × col × TexDiff + (TexSpec × SpecularLit) + EmissiveLit`. 반사광 세기를 `Material.Specular`(단색 상수) 대신 **텍스처(흑백 마스크)로 부위별로 다르게** 줄 수 있습니다.

| 단계 | 내용 |
|---|---|
| 셰이더 | `DwarfPixelShader.psh` — `PixelLight.hlsli` 포함, `TexDiff`(`t0`) · `TexSpec`(`t1`) 두 텍스처 사용 |
| 텍스처 에셋 | `Dwaf/Armor_spec_bmp.json` 등 6개(`Armor` · `Body` · `DwarfHead` · `Headgear` · `Pack` · `Weapons`) — `"Type": "WIC"`, 원본은 `TextureResource/Dwaf/*_spec.BMP` |
| Material Instance | Dwarf Material Instance 6개가 `PixelShader`를 `DefaultPixelShader` → `DwarfPixelShader`로 바꾸고, `Textures`에 `{"Parameter": "TexSpec", "Asset": "..._spec_bmp"}`를 추가 |
| 등록 | `Shader/DwarfPixelShader.json`(`LoadPixelShader`) · `GameProjectLoader::LoadAssets()`에 6개의 `LoadTexture("Dwaf/..._spec_bmp.json")` 호출 추가 |
| 빌드 | `Tri_World.vcxproj`에 `DwarfPixelShader.psh` FxCompile 항목 추가. 엔진의 `PixelLight.hlsli`를 참조하므로 HLSL 컴파일러 → 일반 → 추가 포함 디렉터리 설정도 함께 포함됨 |

> [!NOTE]
> 텍스처 로드 실패 메시지에 실패한 텍스처 이름이 포함되도록 개선됐습니다(`FPAssetManager::MakeMaterial`의 `"Material texture failed : " << T.Name`).

**Bump Mapping (Normal Map) · Tangent Space**

노멀 맵 텍스처(`TexBumpMap`)로 픽셀 단위 노멀을 바꿔 쓰는 기능입니다. [정점 스트림 분리와 Index Buffer](#정점-스트림-분리와-index-buffer)에서 FBX 로딩 때 만든 **Tangent**를 VS가 View 공간으로 가져오고, PS가 `BumpMapping.hlsli::CalculateBumpNormal()`로 노멀 맵을 TBN 변환해 `CalculateLight`에 넘기는 노멀을 바꿔치기합니다.

| 단계 | 내용 |
|---|---|
| VS | `TANGENT` 입력(`T`)을 `mul(mWV, T.xyz)`로 View 공간으로 옮긴 뒤 Normal(`N`)에 대해 Gram-Schmidt로 다시 직교화. Mirror(음수 스케일) 메시를 대비해 `determinant((float3x3)mWV) < 0`이면 `T.w`(`TangentSign`)를 반전. `TEXCOORD2`(`T`) · `TEXCOORD3`(`N`)로 출력(`DefaultVertexShader.vsh` · `TerrainVertexShader.vsh`) |
| PS | `BumpMapping.hlsli::CalculateBumpNormal(texNorm, T, N, mWV, NormalStrength, out Normal)` — 노멀 맵을 `[-1,1]`로 복원한 뒤 **`xy`에 `NormalStrength`를 곱하고 다시 정규화**(`1.0`이면 예전과 같음). `N`을 다시 정규화하고 `Tangent = normalize(T.xyz − dot(N,T.xyz)·N)`로 직교화, `BiTangent = H × cross(N, Tangent)`(`H = sign(T.w)`이고, **`determinant((float3x3) mWV) < 0`이면 `H`를 뒤집음**)로 TBN 행렬(모두 View 공간)을 구성. 노멀 맵 텍셀을 `texNorm × 2 − 1`로 `[-1,1]` 범위로 복원해 `mul(TBN, NormalTS)`로 View 공간 노멀을 얻고, 이 값을 그대로 `CalculateLight`의 노멀 인자로 사용 |
| 적용 셰이더 | `DwarfPixelShader`(`TexDiff` t0 · `TexSpec` t1 · `TexBumpMap` t2 — Specular Map + Bump Mapping 둘 다) · 신규 `ToonLinkPixelShader`(`TexDiff` t0 · `TexBumpMap` t1 — Bump Mapping만, Specular Map 없음) |
| 미적용 셰이더 | `TerrainPixelShader` · `BoxPixelShader` · `TreePixelShader` · `WindmillWingBody.psh`도 `VSOutput`이 같아 `T`/`N`을 입력으로 받지만, `BumpMapping.hlsli`를 포함하지 않아 **Bump Mapping은 적용되지 않습니다**(받은 `T`를 쓰지 않음) |
| 텍스처 에셋 | Dwarf 쪽은 이전 커밋에서 이미 로드해 뒀지만 Material에서는 쓰지 않던 `Dwaf/*_bumpmap_dds`를 이번에 `TexBumpMap`으로 연결. ToonLink 쪽도 마찬가지로 기존 `*_bump_png`를 `TexBumpMap`으로 연결하고, Material Instance의 `PixelShader`를 `DefaultPixelShader` → `ToonLinkPixelShader`로 바꿈(10개) |

> [!NOTE]
> `DwarfPixelShader.psh`는 이번에 안 쓰는 `SeasonConstBuffer`(`b1`, `AutumnColor`/`WinterColor`/`SeasonCnt`)도 함께 제거했습니다. Dwarf는 계절 텍스처 블렌딩을 쓰지 않으므로 원래부터 불필요했던 코드입니다.

> [!NOTE]
> 셰이더 등록 JSON은 `Shader/ToonLinkPixelShader.json`(`"Path": "ToonLinkPixelShader.pso"`), HLSL 소스는 `ShaderResource/ToonLinkPixelShader.psh`이며 `GameProjectLoader::LoadAssets()`에 `LoadPixelShader("ToonLinkPixelShader.json", ...)` 호출이 추가됐습니다. `Tri_World.vcxproj`에도 FxCompile 항목이 추가됐고, 엔진의 `BumpMapping.hlsli`/`PixelLight.hlsli`를 참조하므로 추가 포함 디렉터리 설정도 함께 들어 있습니다.

#### Environment Mapping (Sky Light · Sphere Map)

`FPSkyLightComponent`가 실제로 동작하게 되면서(위 클래스 표 참고), **모든 메시가 공용 환경맵을 받아 비추는** 기능이 추가됐습니다. `Material.Specular`처럼 메시마다 다른 텍스처를 지정하는 Bump/Specular Map과 달리, 이건 **씬에 등록된 SkyLight 하나를 모든 Mesh Pass 그리기 호출에 전역으로 바인딩**하는 방식입니다 — 그래서 Material JSON에는 손댈 게 전혀 없고(아래 참고), 대신 **렌더러·`PixelLight.hlsli` 쪽 바인딩 코드가 바뀌었습니다.**

```mermaid
flowchart TD
    A["FPSkyLightComponent::SetSphereMap(텍스처 이름)<br/>SetLightColor · SetLightIntnesity"] --> B["FPSkyLightRenderProxyList(새 15번째 SubSystem)에 등록"]
    B --> C["Renderer::CreateSkyLightRenderList<br/>Active인 것만 복사, FPSkyLightList[0]만 사용"]
    C --> D["CreateMeshRenderList<br/>메시마다 PS b1에 LightColor·LightIntensity 추가"]
    C --> E["MeshRenderPass / SceneCaptureRenderPass<br/>메시마다 EnvTex(t127)·EnvSampler(s15) 고정 바인딩"]
    D --> F["PixelLight.hlsli::EnvLight()<br/>View 공간 반사 벡터 → mInverseView로 월드 방향<br/>→ atan2·acos로 위경도 UV → Texture2D SampleLevel"]
    E --> F
```

| 단계 | 내용 |
|---|---|
| 컴포넌트 | `FPSkyLightComponent` — `SphereMap`(`std::string`, 텍스처 **에셋 이름**, 기본값 **`"DefaultSphereMap"`**. `"CubeMap": false`로 로드한 SphereMap(Equirectangular) 2D 텍스처여야 함. 예전 필드 이름은 `CubeMap`), `IrradianceMap` · `PrefilteredMap`(`<SphereMap>_IrradianceMap` · `<SphereMap>_PrefilteredMap`, [IBL](#ibl-image-based-lighting) 결과 이름), `LightColor`(기본 흰색), `LightIntensity`(기본 `1.0`), `RealTimeCapture`(bool, **저장만 하고 어디서도 읽지 않는 죽은 필드**). `SetActive` · `SetRealTimeCapture` · `SetLightIntnesity`(오타, 실제 이름) · `SetLightColor` · `SetSphereMap`(예전 `SetCubeMap`) |
| 등록 | `RegistSkyLightRenderList()`가 새 15번째 `GameInstanceSubSystem`인 `FPSkyLightRenderProxyList`(`GetSkyLightRenderList()`)에 `FPSkyLightRenderProxy*`(필드 포인터 6개: `Active`·`LightIntensity`·`LightColor`·`SphereMap`·`IrradianceMap`·`PrefilteredMap`)를 등록 — Light/Camera와 같은 "포인터 등록, 매 프레임 역참조" 패턴 |
| 프레임당 수집 | `ForestPearlEngine::GameLoop()`가 `CreateLightRenderList()`와 `CreateMeshRenderList()` 사이에 `Render->CreateSkyLightRenderList()`를 새로 호출. `Active`인 항목만 `Renderer::FPSkyLightList`(멤버)로 스냅샷 |
| **여러 개를 등록해도 1개만 적용** | 매 프레임 `FPSkyLightList[0]`**만** 읽습니다. 두 번째 이상의 `FPSkyLightComponent`는 등록은 되지만 렌더링에는 전혀 반영되지 않습니다 |
| PS 상수 버퍼 주입 | `CreateMeshRenderList()`가 Light 블록(`AddConstantBuffer(..., 2, LightBuffer)`)을 추가한 직후, **메시마다 조건 없이** `AddConstantBuffer(MeshRenderData.PixelConstBuffer, 1, SkyLightDataItem)`을 추가합니다(`SkyLightDataItem = {LightColor, LightIntensity}`, SkyLight가 하나도 없으면 전부 0으로 채운 기본값) |
| 텍스처 바인딩 | `MeshRenderPass`·`SceneCaptureRenderPass` 둘 다, 메시 하나를 그릴 **때마다** `Device.PSSetShaderResources(127, 1, EnvTex)` / `Device.PSSetSamplers(15, 1, Filter_Tri_Linear_Sampler_SphereMap)`로 `FPSkyLightList[0].SphereMap`의 SRV를 **t127 · s15에 고정** 바인딩합니다(샘플러는 커밋 `669a7bc`에서 `Filter_Tri_Linear_Sampler_CLAMP` → `…_SphereMap`). `AssetManager->GetTextureData(...).ShaderResourceView`를 그대로 쓰므로 Material JSON에 `"TextureType"`을 추가하거나 `Textures[]`에 등록할 필요가 없습니다. 다만 에셋은 **일반 2D SRV**(`"CubeMap": false`)여야 하며, PS의 `EnvTex`도 `Texture2D`로 선언돼 있습니다. 텍스처 종류는 검사하지 않으므로 큐브맵 이름을 넘기면 경고 없이 잘못된 SRV가 바인딩됩니다 |
| 샘플러 `Filter_Tri_Linear_Sampler_SphereMap` *(신규)* | `Assets/SamplerState/Filter_Tri_Linear_Sampler_SphereMap.json` — `TriLinear`, **`AddressU: WRAP`**(경도 방향은 0과 1이 이어짐), `AddressV: CLAMP`(위도 방향은 극에서 멈춤), `MaxAnisotropy: 1`. `LoadEngineAssets()`가 로드하며 SkyLight `s15`와 `DefaultSkyBoxMaterial`이 씀 |

```hlsl
// Assets/ShaderResource/PixelLight.hlsli
#define PI 3.14159265359f

Texture2D EnvTex : register(t127);              // 커밋 669a7bc 전에는 TextureCube
SamplerState EnvSampler : register(s15);        // Filter_Tri_Linear_Sampler_SphereMap

cbuffer SkyLightConstantBuffer : register(b1)
{
    float4 LightColor;
    float LightIntensity;
};

void EnvLight(float4 posv, matrix mInverseView, float4 nrm, inout float4 OutAmbient)
{
    float3 N = normalize(nrm.xyz);              // View 공간 노멀
    float3 V = normalize(posv.xyz);             // 눈 → 표면 방향 (View 공간. 예전 변수 이름은 L, 계산은 같음)
    float3 R = reflect(V, N);                   // View 공간 반사 벡터

    R = mul(mInverseView, float4(R, 0)).xyz;    // 월드 방향으로 되돌림

    float3 Dir = normalize(R);
    float Roughness = saturate(Material.Roughness.r);          // float4의 x(r)만 사용
    float ReflectionLOD = lerp(0.0f, 14.0f, Roughness);        // 거칠수록 낮은 Mip

    // 월드 방향 → SphereMap(Equirectangular) UV
    float2 UV;
    UV.x = atan2(Dir.z, Dir.x) / (2.0f * PI) + 0.5f;           // 경도 (-π ~ π → 0 ~ 1)
    UV.y = acos(clamp(Dir.y, -1.0f, 1.0f)) / PI;               // 위도 (+Y 위쪽 = 0, -Y 아래쪽 = 1)

    OutAmbient = EnvTex.SampleLevel(EnvSampler, UV, ReflectionLOD) * LightColor * LightIntensity * Material.BaseColor;
}

// 예전 MatCap 방식 주석 블록과 MatrixEnv 상수는 삭제됨
```

> [!IMPORTANT]
> **이제 실제 반사 기반 환경맵입니다.** 이전에는 이름(`CubeMap`)과 달리 View 공간 Normal의 xy를 `0.5·N + 0.5`로 `[0,1]` UV에 매핑하는 MatCap 방식이었지만(View 벡터를 쓰지 않고 카메라에 대한 노멀 방향만 반영), 지금은 `reflect(normalize(posv), N)`로 **시선 반사 벡터**를 구해 월드 방향으로 되돌린 뒤, 그 방향을 **위경도 UV**로 바꿔 SphereMap(`Texture2D`)을 샘플합니다(커밋 `669a7bc` 전에는 같은 방향으로 `TextureCube`를 샘플했음). 이름이 같은 "Sphere Map"이지만 예전 MatCap과는 전혀 다른 방식입니다. 카메라 위치 · 방향이 바뀌면 반사 내용도 달라지고, `Material.Roughness`는 반사의 **흐림(Mip LOD)에만** 쓰이고 세기와는 섞이지 않는 **가산 텀**(`LightColor × LightIntensity × BaseColor`)입니다.

> [!NOTE]
> **Roughness로 환경맵 흐리게 하기 (Mip LOD).** `EnvLight`는 `saturate(Material.Roughness.r)`(**`float4`의 첫 값만** 사용)을 `lerp(0, 14, Roughness)`로 바꿔 `EnvTex.SampleLevel(EnvSampler, UV, ReflectionLOD)`의 **LOD**로 넘깁니다. 큐브맵 시절의 `Sample(s, loc, Clamp)`(세 번째 인자가 **최소 LOD 하한**)과 달리 `SampleLevel`은 **읽을 Mip을 직접 지정**합니다. 거칠수록 해상도가 낮은 Mip을 읽어 반사가 흐려집니다.
> - `DefaultSphereMap`(8192×4096)은 WIC로 로드되며, `CreateWICTextureFromFileEx`에 `DeviceContext`를 넘기므로 DirectXTK가 Mip을 자동 생성합니다. 계산상 Mip은 14단계(0~13)라 `Roughness = 1`의 LOD `14`는 마지막 Mip(1×1)에서 멈춥니다.
> - **`Roughness = 0`이면 항상 Mip 0(8192×4096 원본)을 읽습니다.** `SampleLevel`은 화면에서 축소되는 정도를 보지 않으므로, 작게 보이거나 곡률이 큰 표면에서는 반사가 자글거릴(에일리어싱) 수 있습니다. 예전 `Sample(…, Clamp)`는 하드웨어가 축소 정도에 맞춰 더 낮은 Mip을 고를 수 있었습니다. (코드를 읽어 추정한 내용이며 화면으로 확인하지 않았습니다.)
> - 데모는 `default_UtaTeapot_Bottom_StaticMesh_MaterialInstance.json`의 `Material.Roughness` 첫 값을 Tri_World에서 `0.0`(선명한 반사)으로 두었습니다. (코드와 에셋을 읽어 확인한 내용이며 렌더링 결과를 본 것은 아닙니다.)

> [!WARNING]
> **`CalculateLight` 시그니처가 바뀌었습니다.** 4번째 인자로 `matrix mInverseView`가 추가되어 (`CalculateLight(posv, N, mView, mInverseView, DiffuseLit, SpecularLit, EmissiveLit, AmbientLit)`) `PixelLight.hlsli`를 포함하는 **모든 커스텀 PS를 함께 고쳐야 합니다** (엔진 `DefaultPixelShader`와 Tri_World의 Box · Dwarf · Terrain · ToonLink · Tree · WindmillWingBody PS는 이미 수정됨). PS에는 `b0`의 `ObejctConstBuffer`가 `mInverseView`를 포함해 선언되어 있어야 하며, 그렇지 않으면 컴파일되지 않습니다.

> [!IMPORTANT]
> `SkyLightConstantBuffer`가 **PS `b1`**을 차지하게 되면서, 그 전까지 `b1`을 쓰던 Tri_World의 `SeasonConstBuffer`(`AutumnColor`/`WinterColor`/`SeasonCnt`, `Box`·`Terrain`·`Tree`·`WindmillWingBody`의 PS)가 전부 **`b1` → `b4`로 옮겨졌습니다.** (`FPConstantBufferRenderDataUtil::AddConstantBuffer`는 슬롯이 겹쳐도 그냥 뒤에 추가만 하므로, 슬롯이 그대로 `b1`이었다면 SkyLight 블록이 뒤에 덮어써 계절 텍스처 블렌딩이 깨졌을 것입니다.)

> [!NOTE]
> 엔진 기본 `DefaultPixelShader.psh`에 남아 있던 디버그용 줄(`col = col * 0.0000001 + AmbientLit * tex;` — 바로 위에서 정상적으로 합성한 결과를 거의 0으로 지우고 환경맵 텀만 남기던 코드)은 **삭제되어 수정됐습니다.** 지금은 다른 커스텀 PS들과 동일하게 한 줄로 합성합니다:
> ```hlsl
> col = col * DiffuseLit * tex + SpecularLit + EmissiveLit + col * AmbientLit * DiffuseLit;   // 환경 항의 마지막 곱이 tex → DiffuseLit로 바뀜
> col.a = tex.a;
> ```
> `DefaultPixelShader`를 쓰는 메시도 이제 Diffuse·Specular·Emissive·라이트 색과 환경맵이 모두 정상적으로 더해져 보입니다.

> [!WARNING]
> **`CalculateBumpNormal`에 네 번째 인자 `matrix mWV`가 추가됐습니다**(`CalculateBumpNormal(texNorm, T, N, mWV, out Normal)`). 월드-뷰 행렬의 행렬식이 음수(좌우가 뒤집힌 변환 — 예: 평면 반사의 `ReflectionMatrix`나 음수 스케일)이면 바이탄젠트 방향을 뒤집어 노멀 맵이 거울상에서도 맞게 보이도록 한 것입니다. **이 함수를 부르는 모든 커스텀 PS를 함께 고쳐야 합니다** — PS의 `b0` `ObejctConstBuffer`가 `mWV`를 선언하고 있어야 하며, Tri_World의 `DwarfPixelShader` · `ToonLinkPixelShader`는 `CalculateBumpNormal(BumpMap, T, N, mWV, BumpNormal)`로 이미 수정됐습니다. 인자 수가 달라 **이전 호출은 컴파일되지 않습니다**.

> [!WARNING]
> **이후 다섯 번째 인자 `float NormalStrength`가 더 추가됐습니다**(`CalculateBumpNormal(texNorm, T, N, mWV, NormalStrength, out Normal)`). Tri_World의 `DwarfPixelShader` · `ToonLinkPixelShader`와 DEMO_WATER_SHIP의 `FrigatePixelShader`는 `1.0f`를 넘기도록 수정됐고, 바로 위의 5인자 호출은 이제 컴파일되지 않습니다.

> [!NOTE]
> `BumpMapping.hlsli::CalculateBumpNormal`의 바이탄젠트 계산이 `cross(NormalVS, T.xyz)`(직교화하지 않은 원본 Tangent)에서 `cross(NormalVS, Tangent)`(Gram-Schmidt로 이미 직교화한 지역 변수)로 바뀌었습니다. 환경맵과는 무관한, TBN 기저를 실제로 직교로 만드는 버그 수정입니다.

> [!NOTE]
> `ASkyLight`(Tri_World): 생성자에서 `SkyLightComponent = new FPSkyLightComponent(this); SkyLightComponent->SetSphereMap("DefaultSphereMap"); SkyLightComponent->SetLightIntnesity(0.5f);`로 엔진 에셋 SphereMap을 지정합니다(커밋 `669a7bc` 전에는 큐브맵 `"rustig_koppie_puresky_2k"`, 그 전에는 `"uffizi_cross_dds"`). DEMO_WATER_SHIP · DEMO_WATER의 `ASkyLight`는 `SetSphereMap`을 부르지 않고 **컴포넌트 기본값(`DefaultSphereMap`)** 을 그대로 쓰며 세기는 `1.0`입니다. 실행 중에 바꾸려면 Tri_World의 새 함수 **`ASkyLight::SetEnvironmentMap(std::string TextureName)`** 을 부릅니다. 이 함수는 그대로 `SkyLightComponent->SetSphereMap(TextureName)`을 호출하므로(처음 쓰는 이름이면 다음 프레임에 IBL도 새로 구움), **`"CubeMap": false`로 로드한 2:1 이미지** 이름을 넘겨야 합니다. 예전 <kbd>F9</kbd> 토글(`ToggleEnvironmentMap()` · `bUseAlternateEnvironmentMap`)은 SphereMap 전환 뒤 큐브맵 `uffizi_cross_Mark_dds`와 타입이 맞지 않아 깨져 있었고, 지금은 이 Set 함수로 **대체됐습니다**(DEMO_WATER_SHIP의 `ASkyLight`에는 Set 함수가 없음). 렌더러가 텍스처 종류를 검사하지 않으므로 큐브맵 이름을 넘기면 경고 없이 반사가 깨집니다.

> [!NOTE]
> 환경맵 텀을 합성하는 방식도 PS마다 조금씩 바뀌었습니다. `DwarfPixelShader`는 `EnvColor = col * AmbientLit * SpecMap * DiffuseLit * 0.5`를 만들어 `col = BaseCol + SpecularCol + EmissiveLit + EnvColor`로 더하고(환경 반사를 Specular Map으로 변조), `ToonLinkPixelShader`의 환경 항은 `col * AmbientLit * DiffuseLit`(이전에는 `* DiffMap`)입니다.

#### SkyBox

`SkyBox`는 조명용 환경맵(`FPSkyLightComponent`)과 **별개로**, 배경에 SphereMap(Equirectangular) 환경맵을 보여 주는 기능입니다(커밋 `669a7bc` 전에는 큐브맵). 새 렌더 패스나 전용 컴포넌트는 없고, **화면을 덮는 Quad 하나짜리 StaticMesh + 전용 셰이더 + Material**이 `MeshRenderPass`에서 평범한 메시처럼 그려집니다.

```mermaid
flowchart TD
    A["ASkyBox::Initialize<br/>FPStaticMeshComponent(this, SkyBoxQuad_StaticMesh)"] --> B["bIsSky=true → SkyBoxRenderList<br/>MeshRenderPass의 Sky 서브 패스에서 가장 먼저 그려짐"]
    B --> C["Material DefaultSkyBoxMaterial<br/>bIsSky true · BS_DEFAULT · TwoSided false<br/>(깊이 State는 서브 패스의 DS_DEPTH_WRITE_OFF)"]
    C --> D["VS: 정점을 변환 없이 SV_POSITION으로 출력<br/>mInverseProj → mInverseView로 픽셀별 월드 방향 uvw 계산"]
    D --> E["PS: uvw → atan2·acos로 위경도 UV<br/>EnvTex.Sample(EnvSampler, EnvUV) 색을 그대로 출력"]
```

| 에셋 | 위치 (엔진 `Assets/`) | 내용 |
|---|---|---|
| StaticMesh `SkyBoxQuad_StaticMesh` | `StaticMesh/SkyBoxQuad_StaticMesh.json` · `Model/Primitive_Model/SkyBoxQuad.fbx` | Quad 1장. Material은 `DefaultSkyBoxMaterial` |
| Vertex / Pixel Shader | `Shader/DefaultSkyBoxQuad{Vertex,Pixel}Shader.json` · `ShaderResource/*.vsh · *.psh` | VS InputLayout은 `Default`. 엔진 `vcxproj`에 FxCompile 항목 추가 |
| Material `DefaultSkyBoxMaterial` | `Material/DefaultSkyBoxMaterial.json` | 아래 JSON. `"bIsSky": true`가 Sky 서브 패스로 보내는 키 |
| Texture `DefaultSphereMap` *(신규)* | `Texture/DefaultSphereMap.json` · `TextureResource/DefaultSphereMap.jpg` | `"Type": "WIC"`, `"CubeMap": false`. 8192×4096(2:1) Equirectangular JPG, 파일 약 21MB. SkyLight의 기본 환경맵과 같은 에셋 |
| Sampler `Filter_Tri_Linear_Sampler_SphereMap` *(신규)* | `SamplerState/Filter_Tri_Linear_Sampler_SphereMap.json` | TriLinear, U `WRAP` · V `CLAMP` |

로드는 `LoadEngineAssets()`가 `AssetOwner::Engine`으로 처리합니다(VS · PS → `SkyBoxQuad_StaticMesh.json` → `DefaultSphereMap.json` → `DefaultSkyBoxMaterial.json`, SamplerState는 그 뒤 `Filter_Tri_Linear_Sampler_SphereMap.json` 포함 38종).

```jsonc
// Assets/Material/DefaultSkyBoxMaterial.json
{
    "Material": {
        "Name": "DefaultSkyBoxMaterial",
        "VertexShader": "DefaultSkyBoxQuadVertexShader",
        "PixelShader": "DefaultSkyBoxQuadPixelShader",
        "TwoSided": false,
        "BlendState": "BS_DEFAULT",
        "Details": "Translucent",   // bIsSky가 true라 무시됨
        "bIsSky": true,
        "Parameters": [ ],
        "Textures": [ { "Type": "PS", "Parameter": "EnvTex", "Asset": "DefaultSphereMap", "TextureType": "Texture2D" } ],   // 예전: rustig_koppie_puresky_2k(삭제됨) / CubeMap
        "Samplers": [ { "Type": "PS", "Parameter": "EnvSampler", "SamplerType": "Filter_Tri_Linear_Sampler_SphereMap" } ] // 예전: Filter_Tri_Linear_Sampler_CLAMP
    }
}
```

```hlsl
// DefaultSkyBoxQuadVertexShader.vsh (핵심)
float4 ViewPos = mul(mInverseProj, pos);                              // 클립 공간 정점 → View 공간
ViewPos.xyz /= ViewPos.w;
float3 WorldDir = mul(mInverseView, float4(ViewPos.xyz, 0.0f)).xyz;   // View → 월드 "방향" (w = 0)
o.pos = pos;                                                          // 변환 없이 그대로 SV_POSITION
o.uvw = WorldDir;                                                     // TEXCOORD4로 PS에 전달

// DefaultSkyBoxQuadPixelShader.psh
#define PI 3.14159265359f
Texture2D    EnvTex     : register(t0);    // 예전: TextureCube
SamplerState EnvSampler : register(s0);
...
float3 Dir = normalize(uvw);               // 보간된 월드 방향
float2 EnvUV;
EnvUV.x = atan2(Dir.z, Dir.x) / (2.0f * PI) + 0.5f;
EnvUV.y = acos(clamp(Dir.y, -1.0f, 1.0f)) / PI;
col = EnvTex.Sample(EnvSampler, EnvUV);    // SkyLight와 같은 위경도 변환
return col;
```

| 항목 | 내용 |
|---|---|
| **Quad의 정점은 클립 공간 좌표** | VS가 `mWVP`를 쓰지 않고 입력 `pos`를 그대로 `SV_POSITION`에 씁니다. 그래서 **액터의 위치 · 회전 · 크기는 SkyBox에 영향을 주지 않습니다**(레벨 JSON의 `transform`은 의미 없음). 카메라가 움직이면 `mInverseView`가 바뀌어 보는 방향만 달라집니다 |
| **그리는 순서 · 깊이** | Material의 `"bIsSky": true` 덕분에 `SkyBoxRenderList`로 분류되어 `MeshRenderPass`의 **Sky 서브 패스에서 불투명 메시보다 먼저** 그려집니다. 깊이 State는 Material이 아니라 서브 패스가 정하며 `DS_DEPTH_WRITE_OFF`(깊이 비교는 하고 쓰지는 않음)라서 뒤따르는 메시가 위에 덮어씁니다. Sky 목록은 정렬하지 않습니다(예전 `ASkyBox`의 `SetPriority(-999)` 호출은 삭제됨). [서브 패스](#mesh-서브-패스) 참고 |
| **SkyLight와는 별개 에셋** | PS의 `EnvTex`(`t0`)는 Material이 직접 바인딩하는 **일반 텍스처 슬롯**이고, `PixelLight.hlsli`의 `EnvTex`(`t127`, SkyLight 전역 바인딩)와 **이름만 같을 뿐 다른 변수**입니다. SkyBox PS는 `PixelLight.hlsli`를 포함하지 않으며 라이팅도 하지 않습니다 |
| **BlendState / TwoSided** | Material에서 `BS_DEFAULT`(블렌드 끔)와 `TwoSided: false`로 지정합니다. Material의 `BlendState` 기본값이 `BS_ADD`이므로, 직접 만든 SkyBox Material에서도 `BS_DEFAULT`를 명시하는 편이 안전합니다([Alpha Blend · BlendState](#alpha-blend--blendstate)) |
| **BuiltIn → Engine 에셋 이동** | 커밋 `2733d3d`에서는 같은 에셋이 `Assets/BuiltIn/` 아래에 있고 `LoadBuiltInStaticMesh` · `LoadBuiltInVertexShader` · `LoadBuiltInPixelShader` · `LoadBuiltInMaterial`로 로드됐습니다. 커밋 `f4c5d92`("SkyBox")에서 `BuiltIn/`의 파일을 삭제하고 `Assets/` 일반 폴더로 옮겨 **`Load*`(`AssetOwner::Engine`)** 로 로드합니다. Built-In 에셋은 RenderTarget 크기를 따라가는 에셋이라는 성격이 있어 SkyBox와는 맞지 않기 때문으로 보입니다(추정) |

**사용 — `ASkyBox` (Tri_World)**

```cpp
// Games/Release_Game/Tri_World/ASkyBox.cpp
void ASkyBox::Initialize()
{
    SkyBoxMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
    SkyBoxMesh->SetupAttachment(RootComponent);
}

//배경 환경맵 교체. SkyBox PS의 EnvTex가 Texture2D(SphereMap)이므로 "CubeMap": false로 로드한 2:1 이미지 이름을 넘겨야 함
void ASkyBox::SetEnvironmentMap(std::string TextureName)
{
    SkyBoxMesh->GetMaterial().SetNamedTexture(FPShaderType::PS, "EnvTex", TextureName, FPTextureType::Texture2D, 0);   // 예전: FPTextureType::CubeMap
}
```

사용하려면 ① 게임 `LoadClassRegist()`에 `ClassRegistry->Register<ASkyBox>("ASkyBox")`, ② 레벨 JSON에 `{ "class": "ASkyBox", "name": "SkyBox_1", "transform": { ... } }` 액터 1개를 추가하면 됩니다(Tri_World 레벨에 `SkyBox_1`이 들어 있음).

**환경맵 바꾸기** — 기본 배경은 `DefaultSkyBoxMaterial`의 `EnvTex`(`DefaultSphereMap`)입니다. 실행 중에 바꾸려면 반사(SkyLight)와 배경(SkyBox)에 **같은 2:1 이미지 이름**을 각각 넘깁니다.

```cpp
// 예: 게임 LoadAssets()에서 "CubeMap": false로 미리 로드한 SphereMap 텍스처로 교체
std::vector<FPActor*> ActorList;
FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ASkyLight", ActorList);
for (FPActor* Actor : ActorList) static_cast<ASkyLight*>(Actor)->SetEnvironmentMap("MySphereMap");
ActorList.clear();

FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ASkyBox", ActorList);
for (FPActor* Actor : ActorList) static_cast<ASkyBox*>(Actor)->SetEnvironmentMap("MySphereMap");
```

예전에는 Tri_World의 <kbd>F9</kbd>(`IA_SetEnvironmentMap` → `GameController::SetEnvironmentMap`)가 위와 같은 일을 `DefaultSphereMap` ↔ `uffizi_cross_Mark_dds` 토글로 했습니다. 하지만 SphereMap 전환 뒤에는 토글 대상이 큐브맵이라 배경은 타입 검사에서 실패하고 반사는 깨졌기 때문에, **토글만 삭제했습니다**. 삭제한 것은 입력 매핑, 바인딩, `GameController::SetEnvironmentMap`, `ASkyLight::ToggleEnvironmentMap`, `uffizi_cross_Mark_dds` 로드입니다. 환경맵을 지정하는 `ASkyBox::SetEnvironmentMap` · `ASkyLight::SetEnvironmentMap`은 남아 있습니다.

> [!WARNING]
> - `SetNamedTexture`는 에셋이 로드됐는지 확인하지 않으므로, 로드하지 않은 이름으로 `ASkyBox::SetEnvironmentMap`을 부르면 그릴 때 빈 SRV가 바인딩됩니다([Texture 사용](#9-texture-사용)의 유의사항 참고). 텍스처 **타입**(`Texture2D` ↔ `CubeMap`)은 리플렉션 결과와 비교해 검사하지만, **에셋 자체가 큐브맵인지**는 검사하지 않습니다. `ASkyLight::SetEnvironmentMap`(→ `SetSphereMap`)은 타입 검사도 없어, 큐브맵 이름을 넘기면 경고 없이 반사가 깨집니다.
> - **경도 이음매(seam)가 보일 수 있습니다.** SkyBox PS는 `SampleLevel`이 아닌 `Sample`(자동 Mip 선택)을 씁니다. `atan2`가 -π ↔ π로 넘어가는 지점(`Dir.z ≈ 0`, `Dir.x < 0` 방향)에서는 이웃 픽셀의 `EnvUV.x`가 1 → 0으로 뛰어 미분값이 커지므로, 그 줄에서만 아주 낮은 Mip이 선택돼 **가는 세로선**이 생길 수 있습니다. 극(위 · 아래)에서는 위경도 맵 특성상 텍스처가 한 점으로 모입니다. (코드를 읽어 추정한 내용이며 화면으로 확인하지 않았습니다.)
> - `DefaultSphereMap`은 **8192×4096**이라 Mip까지 RGBA8로 올리면 VRAM을 대략 170MB 쓰고, 시작할 때 21MB JPG를 디코딩하므로 로드 시간도 늘어납니다(계산값, 측정하지 않음). 예전 기본 큐브맵 `rustig_koppie_puresky_2k`(DDS)는 쓰이지 않아 **삭제했습니다**(`LoadEngineAssets()`의 로드 줄 · JSON · DDS).
> - `ASkyBox::SetEnvironmentMap`은 **그 메시의 Material**에 값을 저장하므로 `ASkyBox`가 여러 개면 각각 따로 바꿔야 합니다. 반대로 `ASkyLight`는 여러 개를 두어도 매 프레임 첫 번째만 적용됩니다([위 표](#environment-mapping-sky-light--sphere-map) 참고).
> - 위 내용은 코드와 에셋을 읽어 정리한 것이며, SkyBox가 화면에 올바르게 그려지는지는 **실행해서 확인하지 못했습니다.**

**Emissive (자체 발광)**

`MATERIAL` 구조체(`MaterialConstBuffer`, `b3`, **96 byte** — `BaseColor` · `Diffuse` · `Ambient` · `Specular` · `Roughness` · `Emissive` 6개의 `float4`)의 `Emissive`는 `CalculateLight`가 라이트 반복문 **진입 전에** `OutEmissive = Material.Emissive × Material.BaseColor`로 먼저 계산해 돌려주고, 각 Pixel Shader가 `Diffuse`/`Specular` 결과에 그대로 더합니다(예: `col = col × DiffuseLit × tex + SpecularLit + EmissiveLit`). 라이트의 영향을 받지 않고 밝게 보이게 할 때 씁니다. 이전의 `SetEmissive` / `SetBaseColor` 등은 사라졌고, Material JSON의 `Parameters`에서 지정하거나 `SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Emissive", 값)`으로 바꿉니다 ([Material JSON](#material-json)). `MaterialConstBuffer`가 이제 `PixelLight.hlsli`를 포함하는 **PS**에서 선언되므로 `FPShaderType`도 `VS`가 아니라 `PS`를 씁니다.

```cpp
// Games/Release_Game/Tri_World/ADirectionalLight.cpp
ADirectionalLight::ADirectionalLight()
{
    LightComponent = new FPDirectionalLightComponent(this);
    FPVector3 Dir{ 0.43f, -0.64f, 0.64f };            // 빛이 나아가는 방향 (SetDirection이 정규화)
    LightComponent->SetDirection(Dir);
}

void ADirectionalLight::SetDirectionalLightColor()    // F7 : 조명 색을 순환 (흰색 → 주황 → 짙은 파랑 → 연한 남색)
{
    NowLight = (NowLight + 1) % MaxLight;
    FPVector4 LightColor = /* NowLight에 해당하는 색 */;
    LightComponent->SetLightColor(LightColor);
}
```

**Point Light 사용 예 — `ATorchLight`** (`Games/Release_Game/Tri_World/ATorchLight.cpp`)

```cpp
ATorchLight::ATorchLight()
{
    LightComponent = new FPPointLightComponent(this);            // 월드 위치 = 컴포넌트 위치
    LightComponent->SetupAttachment(RootComponent);
    LightProbe = new FPStaticMeshComponent(this, "Sphere_StaticMesh");   // 불꽃 대신 구
    LightProbe->SetupAttachment(RootComponent);

    FPVector4 Color = { 1, 0.5f, 0, 1 };
    LightComponent->SetLightColor(Color);                          // Set* 함수는 FPVector4& (lvalue)를 받음
    FPVector4 Attenuation = { 0.0f, 0.05f, 0.05f, 1.0f };          // 1 / (0 + 0.05d + 0.05d²)
    LightComponent->SetAttenuation(Attenuation);
    LightComponent->SetRange(100.0f);

    LightProbe->GetMaterial().SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", Color);
    FPVector4 EmissiveColor = { 1, 1, 1, 1 };                      // 라이트와 무관하게 밝게
    LightProbe->GetMaterial().SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Emissive", EmissiveColor);
    LightProbe->GetMaterial().SetTwoSided(true);
}
void ATorchLight::OnTorch() { isActive = !isActive; LightComponent->SetActive(isActive); LightProbe->SetActive(isActive); }
```

`Player::OnTorch()`가 `1`번 키에서 처음 한 번 `SpawnActor("ATorchLight", "PlayerTorch")`로 토치를 만들고 `AttachToComponent(Hand, "TorchPoint")`로 손(`ToonLink_Hand_StaticMesh.json`에 추가된 `TorchPoint` Socket)에 붙인 뒤, 이후에는 켜고 끄기만 합니다. `ATorchLight`는 `LoadClassRegist()`에 `Register<ATorchLight>("ATorchLight")`로 등록되어 있습니다.

Level JSON에 `"class": "ADirectionalLight"`로 배치하며, 클래스는 `LoadClassRegist()`에서 등록해야 합니다. 메시 색은 `Mesh->GetMaterial().SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", Color)`로 지정합니다.

#### PBR (Metallic / Roughness)

기존 Blinn-Phong 경로(`PixelLight.hlsli`)는 그대로 두고, **PBR 셰이딩 경로 `PBR.hlsli`** 가 추가됐습니다. 어느 쪽을 쓸지는 Material의 `PixelShader`가 정합니다. 렌더 패스와 VS(`DefaultVertexShader`)는 공용입니다.

```mermaid
flowchart TD
    S["PBR 픽셀 셰이더<br/>PBRSurfaceData 채우기 (텍스처 또는 1)"] --> C["CalculatePBR()<br/>Material 상수(b3)와 곱함 · 노멀 맵 적용"]
    C --> D["직접광: Light(b2) 반복<br/>Lambert Diffuse + Cook-Torrance Specular"]
    S --> IBLF["CalculatePBRIBL() (IBL.hlsli)<br/>같은 Surface 데이터로 독립 계산"]
    S --> PRF["CalculatePBRPlanarReflection() (PlanarReflection.hlsli)<br/>ReflectionClip으로 반사 RT 샘플 + F0 Fresnel + FresnelBias"]
    IBLF --> LERP["lerp(IBL, PlanarReflection, saturate(ReflectionWeight))<br/>× SkyLight 색 · 세기"]
    PRF --> LERP
    SH["CalculateShadow() (CSM)"] --> O
    D --> O["출력 = 직접광 × Shadow + 간접광 + Emissive<br/>alpha = BaseColor.a"]
    LERP --> O
```

> [!NOTE]
> 예전에는 `CalculatePBR` 하나가 직접광 + IBL까지 모두 계산해 `float4`를 돌려줬습니다. **지금은 세 함수가 파일까지 나뉘어 있습니다** — `CalculatePBR`(직접광만, `out` 매개변수로 반환, `PBR.hlsli`) · `CalculatePBRIBL`(간접광 중 Specular/Diffuse IBL, `IBL.hlsli`) · `CalculatePBRPlanarReflection`(간접광 중 평면 반사, `PlanarReflection.hlsli`, [Planar Reflection과 연동](#pbr-연동--planarreflectionhlsli--reflectionweight)). 세 파일은 공통 기반 **`PBRMaterialData.hlsli`**(`MATERIAL` · `MaterialConstBuffer`(`b3`) · `PBRSurfaceData` · `CalculateMaterialSurfaceData` · `CalculatePBRWorldData`)를 include하고, **`PBR.hlsli`는 더 이상 IBL · Planar Reflection을 include하지 않으므로** PBR 픽셀 셰이더가 `PBR.hlsli` 뒤에 `IBL.hlsli` · `PlanarReflection.hlsli`를 **직접 include**해야 합니다. 셰이더가 둘 중 쓸 결과를 **`ReflectionWeight`로 직접 `lerp`** 해야 합니다(`PixelLight.hlsli`도 같은 패턴으로 `PixelLightMaterialData.hlsli`를 따로 둠 — 둘은 멤버가 달라 별개 파일입니다).

```hlsl
// Assets/ShaderResource/PBRMaterialData.hlsli (PBR.hlsli · IBL.hlsli · PlanarReflection.hlsli가 공유하는 기반 계층)
struct MATERIAL                  // PS b3 MaterialConstBuffer, 64 byte (Blinn-Phong의 MATERIAL과 다름)
{
    float4 BaseColor;
    float  Metallic, Roughness, AmbientOcclusion, NormalStrength;
    float3 Emissive;   float EmissiveIntensity;
    float  Specular;   float3 Padding;
};

struct PBRSurfaceData            // PS가 텍스처를 샘플해 채움. 텍스처가 없으면 값 1, Normal은 (0.5, 0.5, 1, 1)
{
    float4 BaseColor;  float4 Normal;
    float  Metallic;   float  Roughness;  float AmbientOcclusion;
    float3 Emissive;
};

// Surface × Material 값 합성 + 노멀 맵 적용 (세 함수가 공통으로 호출)
PBRSurfaceData CalculateMaterialSurfaceData(PBRSurfaceData Surface, float4 T, float3 nrm, matrix mWV);

struct PBRWorldData              // F0 · 월드 노멀 · 월드 뷰 방향
{
    float4 F0;  float3 WorldNormal;  float3 ViewDir;  float3 WorldViewDir;
};
PBRWorldData CalculatePBRWorldData(PBRSurfaceData MaterialSurfaceData, float4 posv, matrix mInverseView);

// Assets/ShaderResource/PBR.hlsli — 직접광만
void CalculatePBR(PBRSurfaceData Surface, float4 posv, float4 nrm, float4 T,
                  matrix mWV, matrix mView, matrix mInverseView, float Shadow,
                  out float3 OutDirectLighting, out float3 OutEmissive, out float OutAlpha);

// Assets/ShaderResource/IBL.hlsli
float3 CalculatePBRIBL(PBRSurfaceData Surface, float4 posv, float4 nrm, float4 T,
                       matrix mWV, matrix mView, matrix mInverseView);

// Assets/ShaderResource/PlanarReflection.hlsli
// ReflectionClip: VS가 ReflectionViewProj로 계산해 넘긴, 아직 w로 나누지 않은 반사 카메라 클립좌표
// Fresnel 보정값 FresnelBias는 PS b12(ClipPlanarReflectionConstBuffer)에서 직접 읽음
float3 CalculatePBRPlanarReflection(PBRSurfaceData Surface, float4 posv, float4 nrm, float4 T,
                                    matrix mWV, matrix mView, matrix mInverseView, float4 ReflectionClip);
```

| 항목 | 내용 |
|---|---|
| 값 합성 | `BaseColor` · `Metallic` · `Roughness` · `AmbientOcclusion`은 **Surface 값 × Material 값**, `Emissive = Surface × Material.Emissive × EmissiveIntensity` — 계산식은 `PBRMaterialData.hlsli`의 `CalculateMaterialSurfaceData` **한 곳에만** 있고, `CalculatePBR` · `CalculatePBRIBL` · `CalculatePBRPlanarReflection` 세 함수가 모두 이 함수를 호출해 같은 값을 얻음(예전에는 세 함수가 같은 계산을 각자 따로 했음) |
| 노멀 | `CalculateBumpNormal(Surface.Normal, T, N, mWV, Material.NormalStrength, ...)` — 노멀 맵이 없으면 `(0.5, 0.5, 1)`을 넘겨 기하 노멀을 그대로 씀 |
| F0 | `CalculatePBRWorldData`가 `lerp(0.08 × Material.Specular, BaseColor, Metallic)`로 계산해 `PBRWorldData.F0`(+ 월드 노멀 · 월드 뷰 방향)에 담음 — 직접광 · IBL · Planar Reflection이 **같은 함수를 공유**하므로 값이 항상 같음(Planar Reflection의 `CalculatePlanarReflectionF0`는 삭제되고 F0을 인자로 받음) |
| Diffuse | Lambert `(BaseColor − BaseColor × Metallic) / π` |
| Specular | Cook-Torrance `D·F·G / (4·NoL·NoV)` — D: GGX, F: UE 방식 Schlick(`F90 = saturate(50·F0.g)`), G: Schlick-GGX(`k = (R+1)²/8`). Roughness는 `[0.045, 1]`로 제한 |
| 직접광 | `(Diffuse × Light.Diffuse + Specular × Light.Specular) × Strength × NoL × LightColor`. Point는 `1 / (a.x + a.y·d + a.z·d²)` 감쇠와 `Range` 80~100% 구간 Fade, `Range` 밖은 제외. `CalculatePBR`이 `Shadow`를 곱한 값을 `OutDirectLighting`으로 돌려줌 |
| 간접광 | `CalculatePBRIBL`(`IBL.hlsli`, = [IBL](#ibl-image-based-lighting)) 과 `CalculatePBRPlanarReflection`(`PlanarReflection.hlsli`, = [Planar Reflection](#pbr-연동--planarreflectionhlsli--reflectionweight)) 중 **`lerp(IBL, PlanarReflection, saturate(ReflectionWeight))`** 로 섞은 뒤 SkyLight의 `LightColor × LightIntensity`를 곱함 — 이 `lerp`와 곱은 **각 PBR 픽셀 셰이더가 직접** 수행 (두 함수 어느 쪽도 자동으로 하지 않음). 직접광 함수 `DirLight`/`PointLight`는 간접광을 다루지 않으므로 `OutIndirectLighting` 매개변수가 **삭제**됨 |
| Planar Reflection Fresnel | `CalculatePlanarReflectionColor`가 반사 RT 색에 `saturate(F0 + (F90 − F0) · pow(saturate(1 − NdotV), 5) + FresnelBias)`를 곱함. **`FresnelBias`**(PS `b12`)는 `FPPlanarReflectionComponent::SetFresnelBias`로 공급하는 보정값으로, 0보다 크면 정면(NdotV = 1)에서도 반사가 더 뚜렷해지고 **기본 `0.0`이면 기존과 동일** |
| 그림자 | `Shadow`는 **직접광에만** 곱함. IBL · Planar Reflection · Emissive는 영향 없음 |

| 셰이더 | 위치 | `PBRSurfaceData`를 채우는 방법 |
|---|---|---|
| `DefaultPBRPixelShader` | 엔진 `Assets/ShaderResource/` (`LoadEngineAssets()`가 로드) | **텍스처 없음.** `BaseColor = 정점 색`, `Metallic` · `Roughness` · `AO` · `Emissive`는 `1` → 실질적으로 Material 상수만 사용. `CalculatePBRPlanarReflection`은 `ReflectionClip`을 전달할 TEXCOORD가 없어 `float4(0,0,0,1)` 더미로 호출(평면 반사를 쓰는 Material이면 `ReflectionWeight`가 커도 항상 원점 샘플) |
| `FrigatePBRPixelShader` | DEMO_WATER_SHIP `Assets/ShaderResource/KM/` | `DiffuseColor`(`t0`) × 정점 색, `NormalMap`(`t1`), 샘플러 `Smpler`(`s0`). 나머지는 `1`. `ReflectionClip`도 `DefaultPBRPixelShader`와 같은 더미 |
| `TexturedPBRPixelShader` | [TEST_PBR](#-dev-테스트-프로젝트--test_pbr) `Assets/ShaderResource/` | `BaseColorMap` · `MetallicMap` · `RoughnessMap` · `AOMap` · `NormalMap`(전부 `t0~t4`) 5장을 그대로 `PBRSurfaceData`에 샘플. Substance Painter로 만든 텍스처 기반 PBR 모델(`SubstanceSphere`) 전용 |
| `DefaultOceanPixelShader` | 엔진 `Assets/ShaderResource/` | 텍스처 없음. 노멀은 VS가 Gerstner Wave로 계산한 값을 씀 ([Ocean](#ocean-gerstner-wave)) |
| `BumpWaterPixelShader` | [DEMO_WATER](#-demo-프로젝트--demo_water) `Assets/ShaderResource/` | 높이 텍스처 `BumpTex`(`t0`, Bump를 끄면 `Default_Texture512`로 교체돼 평평해짐)에서 노멀을 만들어 넣고, VS가 전달한 `ReflectionClip`(TEXCOORD4)으로 `CalculatePBRPlanarReflection`을 호출해 IBL과 **`ReflectionWeight`로 섞음**(예전의 Fresnel 림 덧셈 연출은 삭제됨) |
| `DebugBRDFLUTPixelShader` | DEMO_WATER `Assets/ShaderResource/` | PBR을 쓰지 않는 **디버그 전용** PS. `PBR.hlsli`의 `UE_SchlickFresnel`만 떼어내 화면에 그대로 출력(Ocean과 같은 F0). `DebugBRDFLUTMaterial`로 로드는 되어 있으나 **DEMO_WATER의 어떤 액터에도 아직 자동 적용되지 않음**(수동 테스트용) |

```jsonc
// PBR Material 예 (DEMO_WATER_SHIP의 Frigate Material Instance)
{
  "Material": {
    "Name": "M_Ship01B_BarrelMetal_01_Object_2_StaticMesh_MaterialInstance",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "FrigatePBRPixelShader",
    "TwoSided": false, "BlendState": "BS_ADD", "Details": "Opaque",
    "Parameters": [ { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer", "Values": {
        "Material.BaseColor": [0.8, 0.8, 0.8, 1.0],
        "Material.Metallic": 0.0,  "Material.Roughness": 0.817,  "Material.AmbientOcclusion": 1.0,
        "Material.NormalStrength": 2.0,
        "Material.Emissive": [0.0, 0.0, 0.0],  "Material.EmissiveIntensity": 1.0,
        "Material.Specular": 0.25 } } ],
    "Textures": [ { "Type": "PS", "Parameter": "DiffuseColor", "Asset": "Image_0", "TextureType": "Texture2D" },
                  { "Type": "PS", "Parameter": "NormalMap",    "Asset": "Image_1", "TextureType": "Texture2D" } ],
    "Samplers": [ { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Tri_Linear_Sampler_Wrap" } ]
  }
}
```

엔진 기본 PBR Material로 **`DefaultPBRMaterial`**(`DefaultVertexShader` + `DefaultPBRPixelShader`, `BaseColor` 흰색 · `Metallic 0` · `Roughness 0.5` · `Specular 0.5`)도 추가돼 `LoadEngineAssets()`가 로드합니다.

**커스텀 PBR 셰이더 만들기** — `#include "PBR.hlsli"` 뒤에 쓸 간접광 파일(`"IBL.hlsli"` · `"PlanarReflection.hlsli"`)과 `"CascadeShadow.hlsli"`를 차례로 넣고, `b0`에 `ObejctConstBuffer`를 선언한 뒤 `PBRSurfaceData`를 채워 `CalculatePBR`(직접광) · `CalculatePBRIBL`(IBL) · `CalculatePBRPlanarReflection`(평면 반사, `ReflectionClip`이 없으면 `float4(0,0,0,1)` 더미로 호출)을 직접 호출하고 **`lerp(IBL, PlanarReflection, saturate(ReflectionWeight))`로 섞어서** 직접광 · Emissive와 더해 최종 색을 만듭니다. Metallic · Roughness · AO 텍스처를 쓰려면 `PBRSurfaceData`의 해당 값에 샘플 결과를 넣으면 됩니다. 게임 `vcxproj`의 FxCompile 항목에는 엔진 `ShaderResource/`를 추가 포함 디렉터리로 지정합니다. `PixelLight.hlsli`와 `PBR.hlsli`는 같은 cbuffer(`b1` · `b2` · `b3`)를 선언하므로 **한 셰이더에 둘 다 넣지 마세요.** `PlanarReflection.hlsli`(PS `t122` · `s12` · `b12`)를 include하는 커스텀 셰이더는 **PS `b12`를 Material cbuffer로 쓰면 안 됩니다**([슬롯 규약](#슬롯-규약)). `PBR.hlsli`만 include하면 `b12`는 선언되지 않으며, 엔진 PBR 셰이더(`DefaultPBRPixelShader` · `FrigatePBRPixelShader` · `TexturedPBRPixelShader` · `DefaultOceanPixelShader` · `BumpWaterPixelShader`)는 모두 `PBR.hlsli` → `IBL.hlsli` → `PlanarReflection.hlsli` → `CascadeShadow.hlsli` 순으로 include합니다.

> [!WARNING]
> 코드를 읽어 정리한 현재 한계입니다(실행해서 확인하지 않음).
> - **Spot · Rect 라이트는 계산하지 않습니다**(호출이 주석 처리됨). 라이트의 `Ambient` 값도 PBR에서는 쓰지 않고, 주변광은 IBL만 담당합니다.
> - **그림자 값 하나를 모든 직접광에 곱합니다.** Directional Light의 그림자 영역에서는 Point Light의 빛도 함께 어두워집니다.
> - 셰이더에 **톤 매핑 · 감마 보정이 없고** 장면 RenderTarget이 `RGBA8`이라, `1.0`을 넘는 밝기는 잘립니다.
> - `PBR.hlsli`의 `ViewDir = normalize(-posv)`는 원근 투영을 전제로 합니다([투영 모드](#투영-모드-perspective--orthographic)).

#### IBL (Image Based Lighting)

SkyLight의 SphereMap을 미리 적분한 텍스처로 PBR의 간접광(Diffuse · Specular)을 계산합니다(Split-Sum 근사). 굽기는 CPU가 아니라 **전체 화면 Quad를 그리는 GPU 패스**입니다.

```mermaid
flowchart TD
    A["PreInitialize 끝<br/>Renderer::BakeBRDFLUT()"] --> L["BRDF_LUT 512×512 RG16F (한 번만)"]
    B["FPSkyLightComponent::SetSphereMap(이름)<br/>(생성자도 기본값으로 호출)"] --> Q["FPAssetManager::RequestIBLBake<br/>결과가 이미 있으면 무시, 없으면 대기 큐에 추가"]
    Q --> P["프레임의 Renderer::IBLBakeRenderPass()<br/>큐를 비우며 굽기"]
    P --> IR["이름_IrradianceMap 128×64 RGBA16F"]
    P --> PF["이름_PrefilteredMap 1024×512 RGBA16F, Mip 6"]
    L --> U["MeshRenderPass / SceneCaptureRenderPass<br/>PS t124 ~ t127에 바인딩 → CalculateIBL()"]
    IR --> U
    PF --> U
```

| 결과물 | 셰이더 (엔진) | 크기 · 방식 | PS 슬롯 |
|---|---|---|---|
| `BRDF_LUT` | `IBLBRDFIntegrationPixelShader` | 512×512 `RG16F`. `uv = (NdotV, Roughness)`의 Scale · Bias 적분, 픽셀당 1024 샘플. SkyLight와 무관하게 부팅 때 한 번 | `t124` (`s14` Clamp) |
| `<SphereMap>_PrefilteredMap` | `IBLPrefilterConvolutionPixelShader` | 1024×512 `RGBA16F`, Mip 6단계(→ 32×16). Mip마다 `Roughness = Mip / 5`로 GGX 중요도 샘플 1024개(Mip 0은 원본 복사) | `t125` (`s15`) |
| `<SphereMap>_IrradianceMap` | `IBLIrradianceConvolutionPixelShader` | 128×64 `RGBA16F`. 법선 방향 반구의 코사인 가중 샘플 1024개 평균(`E/π`를 저장) | `t126` (`s15`) |
| 원본 SphereMap | — | 굽기의 입력. Blinn-Phong 경로의 환경 반사(`EnvTex`)도 같은 슬롯 | `t127` (`s15`) |

`CalculateIBL`(`IBL.hlsli`)은 월드 공간 `N` · `V`로 `Diffuse = Irradiance × BaseColor`, `Specular = Prefiltered(R, Mip = Roughness × 5) × (F0 × LUT.x + F90 × LUT.y)`를 구해 `((1 − F0)(1 − Metallic) × Diffuse + Specular) × AO`를 돌려줍니다. 스펙큘러 부분은 **`CalculateSpecularIBL(N, V, Roughness, F0)`**로 분리돼 있어 `CalculateIBL`이 이 함수를 그대로 호출합니다(`Roughness`는 `[0.045, 1]`로 제한, `F90 = saturate(50 · F0.g)`, Prefiltered Map + `BRDF_LUT`의 Split-Sum). 평면 반사가 닿지 않는 픽셀에서 **스펙큘러만 IBL로 대체**하는 용도로 쓰려고 나눈 것입니다.

| 추가된 엔진 코드 | 내용 |
|---|---|
| `FPAssetManager` | Mip Chain RenderTarget(`MakeMipChainRenderTarget` · `GetMipChainRenderTargetData`), 굽기 큐(`RequestIBLBake` · `ConsumePendingIBLBakeRequests`), 장치 자원 복구용 기록(`AddLoadedBRDFLUT` 등) |
| `RenderingDevice` | `CreateMipChainRTTex`(Mip을 직접 렌더링하는 텍스처), `CreateRTView(..., MipSlice = 0)` |
| `Renderer` | `BakeBRDFLUT()` · `IBLBakeRenderPass()`(public), `BakeIrradianceMap` · `BakePrefilteredMap`, `IBLPrefilterConstBuffer` |
| `FPRenderTargetFormat` | `RG16F` 추가 |

> [!NOTE]
> 코드를 읽어 확인한 점입니다(실행 · 측정하지 않음).
> - **Tri_World는 시작할 때 같은 SphereMap을 두 번 구울 것으로 보입니다.** `FPSkyLightComponent` 생성자가 `DefaultSphereMap` 굽기를 요청하고, Tri_World의 `ASkyLight` 생성자가 첫 프레임 전에 `SetSphereMap("DefaultSphereMap")`을 다시 부릅니다. `RequestIBLBake`는 **완성된 결과만** 검사하고 대기 큐의 중복은 거르지 않습니다. DEMO_WATER_SHIP · DEMO_WATER는 이 호출이 없어 한 번만 요청합니다.
> - **실행 중 처음 쓰는 SphereMap으로 바꾸면 그 프레임에 굽습니다.** Irradiance 약 840만, Prefiltered 약 1.8억 번의 텍스처 샘플(계산값)이라 순간 끊길 수 있습니다. 한 번 구운 이름은 다시 굽지 않습니다.
> - 굽는 시점에 SphereMap 텍스처가 없으면 `[IBL] SphereMap 텍스처를 찾을 수 없습니다`를 출력하고 **다시 시도하지 않습니다.** 결과가 없으면 `t125` · `t126`에는 null이 바인딩됩니다.
> - `AddLoadedBRDFLUT` · `AddLoadedIrradianceMap` · `AddLoadedPrefilteredMap`의 기록은 **아직 읽는 코드가 없습니다**(자원 복구는 미구현).
> - 굽기 셰이더는 원본의 **Mip 0만** 샘플합니다. 8192×4096 원본에서는 거친 단계에 얼룩이 생길 수 있습니다(추정).
> - PS `t123 ~ t127` · `s13 ~ s15`를 쓰던 커스텀 셰이더는 슬롯을 옮겨야 합니다([슬롯 규약](#슬롯-규약)).

#### Ocean (Gerstner Wave)

바다 표면을 그리는 컴포넌트 **`FPOceanComponent`** 입니다. CPU는 평평한 격자 Mesh만 만들고, **VS가 Gerstner Wave로 정점을 움직이며 노멀 · 탄젠트를 계산**합니다. PS는 [PBR](#pbr-metallic--roughness)(직접광 + [IBL](#ibl-image-based-lighting) · [Planar Reflection](#pbr-연동--planarreflectionhlsli--reflectionweight) + CSM 그림자)로 셰이딩합니다.

```mermaid
flowchart TD
    C["FPOceanComponent<br/>격자 Mesh 생성 · 렌더링<br/>Tick에서 FPOceanMaterial의 Wave를 복사 · ElapsedTime 갱신"] --> P["FPOceanRenderProxyList<br/>OceanRenderProxy (포인터 묶음)"]
    P --> L["Renderer::CreateOceanRenderList<br/>값 복사 + Light(b2) · SkyLight(b1) 추가"]
    L --> R["Renderer::OceanRenderPass<br/>Mesh · SceneCapture 서브 패스가 끝난 뒤"]
    R --> VS["DefaultOceanVertexShader<br/>OceanWave.hlsli (b4): 변위 + 접선 편미분"]
    VS --> PS["DefaultOceanPixelShader 등<br/>CalculatePBR() + CalculatePBRIBL()/CalculatePBRPlanarReflection()"]
```

> [!NOTE]
> 격자 Index는 **D3D의 좌손 좌표계 기준 화면 공간 Winding**(월드 공간 외적이 아니라)으로 앞면이 결정되므로, `FrontCounterClockwise = true`(`RS_SOLID`/`RS_CULLBACK`)에서 **수면 위(+Y)를 바라보는 면이 앞면**이 되도록 `MakeOceanGrid`의 삼각형 Index 순서가 뒤집혀 있습니다. 와인딩을 다시 바꿔야 할 일이 있다면 이 가정을 함께 확인하세요.

| 추가된 코드 | 내용 |
|---|---|
| `FPOceanComponent` (`FPPrimitiveComponent` 상속) | **Geometry(격자 Mesh)와 렌더링 담당.** `SetOceanMaterial()`로 `FPOceanMaterial`의 소유권을 넘겨받으면 Render List에 등록하고(받기 전에는 그리지 않음), `Tick()`이 그 Material을 갱신한 뒤 Wave · WaterBump를 `OceanConstructBuffer`로 복사하고 `DeltaTime` · `ElapsedTime`(`FPGameTimer::TotalTime()`)을 갱신. Wave 값은 Material이 가지며 `GetOceanMaterial()`로 꺼내 쓸 수 있음 |
| `FPOceanMaterial` (`FPMaterial` 상속) | **수면 데이터의 단일 원천.** Wave · WaterBump · 진폭 변화(`WaveVariation`)의 실행 중 값과 수면 기준(`FPOceanSurfaceReference`: `SurfaceLevel` · `WaveOrigin`)을 가짐. `FPOceanComponent`가 이 Instance를 **소유**하고 `Tick`에서 `UpdateMaterial`로 진폭 변화를 갱신하며, `FPBuoyancyComponent`는 `FPOceanComponent::GetOceanMaterial()`로 받은 **같은 Instance**를 참조함(갱신 시점과 약간 어긋날 수 있음) |
| `FPOceanMath` | CPU 수면 샘플링(`SampleOceanHeight` · `SampleWaveHeight` · `SampleSurfaceHeight`). `OceanWave.hlsli`의 높이 계산과 같은 수식이므로 한쪽을 바꾸면 다른 쪽도 바꿈 |
| `FPOceanRenderProxyList` | 새 SubSystem (`FPGameInstance::GetOceanRenderList()`) |
| `FPAssetManager` | `MakeOceanMeshBuffer` · `Add` / `Get` / `Has` / `RemoveOceanMeshData`. Mesh 이름은 `OceanGrid_<번호>`. `Add` / `Get` / `HasOceanMaterialData` · `MakeOceanMaterial`은 Material JSON의 `OceanMaterial` 항목(아래)을 관리하고 실행 중 `FPOceanMaterial`을 만듦 |
| `FPRenderingCommon.h` | `WaveParameter` · `WaterBumpParameter` · `OceanConstructBuffer` · `FPOceanMaterialData` · `FPOceanWaveVariationData` · `OceanRenderProxy` · `RenderingData::OceanRenderItem` |
| `Renderer` | `CreateOceanRenderList` · `OceanRenderPass` · `DrawOceanRenderItem` |
| 엔진 에셋 | `DefaultOceanVertexShader` · `DefaultOceanPixelShader` · `OceanWave.hlsli`. 엔진 기본 Ocean Material은 없음 — 게임이 `OceanMaterial` JSON을 만들어야 함 |

**OceanMaterial JSON** — Wave · WaterBump · 진폭 변화는 일반 Material JSON에 **`OceanMaterial` 항목을 추가**해 적습니다. `OceanMaterial` 항목이 있는 JSON은 Ocean 전용 Asset으로만 등록되어(`MakeMaterial`로는 만들 수 없음) `FPAssetManager::MakeOceanMaterial(이름)`으로 실행 중 Instance를 만듭니다. 값이 잘못되면(개수 초과 · `Direction (0, 0)` · 음수 `Amplitude` · 범위를 벗어난 `WaveVariation` 등) 이유를 출력하고 등록하지 않습니다.

```json
{
    "Material": { "Name": "BumpWaterMaterial", "VertexShader": "DefaultOceanVertexShader", "PixelShader": "BumpWaterPixelShader", "...": "일반 Material 항목과 같음" },
    "OceanMaterial": {
        "Waves": [
            { "Direction": [0.958, 0.287], "Amplitude": 0.6, "Wavelength": 25.0, "Steepness": 0.6, "Phase": 0.0 }
        ],
        "WaterBumpParameters": [ { "RepeatCount": 6.0, "ScrollSpeedU": 0.03, "ScrollSpeedV": 0.02 } ],
        "WaveVariation": { "Enabled": false }
    }
}
```

`Waves`는 1~8개(`MaxOceanWaves`), `WaterBumpParameters`는 1~4개(`MaxBumpTexSize`)입니다. `WaveVariation`은 선택 항목이며 `Enabled: true`일 때 `WaveIndices` · `MinAmplitudeScale` · `MaxAmplitudeScale` · `MinChangeInterval` · `MaxChangeInterval` · `TransitionTime` · `InitialIntervalStep` · `RandomSeed`가 필요합니다.

**사용 방법** — `Cells`(한 변의 칸 수)와 `OceanPlaneSize`(한 변의 길이)는 **기본값이 `0`이라 둘 다 설정해야 Mesh가 만들어집니다.**

```cpp
// 게임 Actor의 Initialize() — DEMO_WATER의 AOcean을 줄인 예
OceanComponent = new FPOceanComponent(this);
OceanComponent->SetupAttachment(RootComponent);

OceanComponent->SetCells(100);                 // 101 × 101 정점, 삼각형 20,000개
OceanComponent->SetOceanPlaneSize(1000.0f);    // 원점 중심의 1000 × 1000 평면

// 수면 Material : 소유권이 Component로 넘어감 (Mesh를 만든 뒤 연결). 부력 등은 OceanComponent->GetOceanMaterial()로 같은 Instance를 받음
OceanComponent->SetOceanMaterial(AssetManager->MakeOceanMaterial("BumpWaterMaterial"));
```

| 설정 | 함수 | 기본값 | 설명 |
|---|---|---|---|
| 격자 | `SetCells` · `SetOceanPlaneSize` | `0` · `0` | 값이 바뀌면 Mesh를 다시 만듦. `Cells`가 `0`이거나 `16384`를 넘거나, 크기가 유한한 양수가 아니면 만들지 않음 |
| 수면 Material | `SetOceanMaterial(FPOceanMaterial*)` · `GetOceanMaterial()` | 없음 | Wave · WaterBump · Shader · Texture를 모두 이 Material이 가지며 Component가 소유. 다시 설정하면 이전 Material은 해제됨. 없으면 그리지 않음(Mesh는 다시 만들지 않음) |
| 수면 기준 | `FPOceanMaterial::SetSurfaceReference` | `SurfaceLevel 0` · `WaveOrigin (0, 0)` | 부력이 읽는 수면 높이 · 좌표 기준. Ocean의 월드 위치로 맞춰 두면 Mesh 로컬 XZ(= 월드 XZ − Ocean 위치 XZ)와 같은 좌표로 Wave를 계산함 |
| 파도 바꾸기 | `FPOceanMaterial::ApplyOceanMaterialData(원본 Data)` | — | 다른 `OceanMaterial` JSON의 Wave · WaterBump · 진폭 변화를 실행 중 Instance에 적용. Instance는 그대로라 참조하는 곳이 유지됨 |
| 표시 · 그림자 | `SetIsActive` · `SetCastShadow` | `true` · `true` | `CastShadow`는 아래 참고. `SetIsActive(false)`는 **렌더링만** 끄고 부력 계산에는 영향 없음 |

```text
파도 하나 (k = 2π / Wavelength,  ω = √(9.81·k),  D = normalize(dx, dz))
  phase = k·dot(D, p.xz) − ω·ElapsedTime + Phase
  변위  = ( Steepness·Amplitude·D.x·cos(phase),  Amplitude·sin(phase),  Steepness·Amplitude·D.z·cos(phase) )
  접선  = 변위를 x, z로 편미분해 (1,0,0) · (0,0,1)에 누적 → 노멀 = cross(접선Z, 접선X)
```

**Mesh Pass와 다른 점**

| 항목 | 동작 |
|---|---|
| 그리는 시점 | `MeshRenderPass`와 `SceneCaptureRenderPass`에서 Sky · Opaque · Masked · Translucent가 모두 끝난 뒤. `PreDepthStencilRenderPass` · 평면 반사 캡처 · Normal Pass에는 없음 |
| 그림자 | **받기만 합니다.** `MeshRenderPass`에서는 첫 번째 CSM을 쓰고, SceneCapture에서는 그림자 없음. 그림자를 드리우는 Pass에는 Ocean이 없어 `SetCastShadow`는 저장만 됨 |
| Material 설정 | `TwoSided` · `BlendState`는 적용. `Details`는 무시하고, 깊이 State는 항상 `DS_DEPTH_ON`(`ZEnable`이 꺼지면 `DS_DEPTH_OFF`) |
| 정렬 · 제외 | 정렬 · 컬링 없이 등록 순서로 그림. SceneCapture의 `HiddenActors`도 적용하지 않음 |
| 상수 버퍼 | `OceanConstructBuffer`를 VS · PS **`b4`** 에 올림 ([슬롯 규약](#슬롯-규약)). IBL · SphereMap · CSM의 텍스처 슬롯은 Mesh와 같음 |

> [!WARNING]
> 코드를 읽어 확인한 현재 한계입니다(실행해서 확인하지 않음).
> - **수면 앞의 반투명 메시가 가려질 수 있습니다.** Translucent는 깊이를 쓰지 않는데 Ocean이 그 뒤에 그려지기 때문입니다.
> - **`SetCells` · `SetOceanPlaneSize`를 실행 중에 바꿀 때마다 GPU 버퍼가 남습니다.** `RemoveOceanMeshData`는 CPU 쪽 Mesh 데이터만 지웁니다. 컴포넌트가 사라질 때도 Mesh와 Material은 해제하지 않습니다.
> - **격자보다 짧은 파장은 제대로 표현되지 않습니다.** 정점 간격은 `OceanPlaneSize / Cells`이고, 파장이 그 두 배보다 짧으면 모양이 깨집니다(계산상 DEMO_WATER는 간격 10인데 파장 14 · 7인 파도를 씀).
> - `DeltaTime`을 읽는 셰이더는 아직 없습니다. Material 텍스처는 Material JSON의 `Textures`로 지정합니다.
> - 수면 기준은 **수평한 단일 해수면**을 가정합니다. Ocean을 회전 · 비균등 스케일하면 부력 계산(`FPOceanMath`)과 렌더링의 수면이 어긋납니다. Mesh 로컬 좌표를 쓰는 현재 셰이더는 월드 좌표 기준 Wave(타일 여러 장)에는 아직 대응하지 않습니다.

#### Effect System (FPEffectSystem)

Actor / Component에 **종속되지 않는** Effect(총구 섬광 · 연기 같은 빌보드 파티클) 전용 시스템입니다. 예전에는 파티클 한 장마다 `FPStaticMeshComponent`와 Material을 만들어야 했지만, 이제는 게임이 `FPEffectSystem`을 상속해 **자기만의 Pool과 수명 · 시뮬레이션**을 구현하고, 그릴 값만 `FPEffectRenderList`에 제출합니다. Effect를 일으킨 Actor가 사라져도 이미 발생한 Effect는 자기 수명이 끝날 때까지 System 안에서 계속 시뮬레이션됩니다.

```mermaid
flowchart TD
    G["게임 코드<br/>EffectSystemManager->GetOrCreate&lt;T&gt;()->Fire(...)"] --> M["FPEffectSystemManager<br/>타입당 1개 소유 · 최초 참조 시 생성 + Initialize"]
    M --> U["FPGameInstance::Tick<br/>World::Tick 뒤 Update(DeltaTime)<br/>위치 · 속도 · 수명만 갱신"]
    U --> C["GameLoop: CollectRenderData(RenderList)<br/>살아 있는 Effect를 FPEffectRenderData로 Submit"]
    C --> L["FPEffectRenderList<br/>값 복사본 (시뮬레이션과 독립)"]
    L --> R["Renderer::EffectRenderPass<br/>MeshRenderPass 안, Ocean 뒤 · 카메라당 1회"]
    R --> X["Clear()<br/>모든 Pass 종료 후"]
```

| 클래스 | 역할 |
|---|---|
| `FPEffectSystem` (`FPGameInstanceSubSystem` 상속, 추상) | `Initialize()`(최초 생성 시 1회, Material 등 리소스 준비) · `Update(DeltaTime)` = 0 · `CollectRenderData(FPEffectRenderList&)` = 0 · `Reset()` = 0(World 전환) · `Finalize()`(엔진 종료). **`Emit()`은 공용 가상 함수가 아닙니다** — 각 System이 자기 파라미터로 `Fire(...)` 같은 함수를 독립 구현 |
| `FPEffectSystemManager` | `GetOrCreate<T>()`(권장, 반환 타입을 바로 사용) · `GetOrCreate(const std::string& ClassName)`(미등록이거나 생성 실패면 `nullptr`). 내부는 `unordered_map<type_index, unique_ptr<FPEffectSystem>>`라 같은 타입은 항상 하나. `Update` · `CollectRenderData` · `Reset` · `Finalize`는 전체 System에 순서대로 전달 |
| `FPEffectRenderList` | `Submit(const FPEffectRenderData&)` · `Acquire()`(슬롯을 직접 채울 때) · `GetRenderList()` · `Reset()`(유효 개수만 초기화, 메모리는 재사용) · `Invalidate()`(Material 참조까지 끊음). 내부는 `FPReusableRenderList<FPEffectRenderData>`([RenderList 재사용](#renderlist-재사용-zero-allocation-패턴)). 기존 `*RenderProxyList`(컴포넌트가 영구 등록)와 달리 **매 프레임 채우고 비우는** 목록 |
| `FPGameProjectClassRegistry` | `RegisterEffectSystem<T>("이름")`(Instance는 만들지 않고 Factory만 등록, 중복 이름 · 중복 타입은 `assert` — **Debug 빌드에서만** 멈추고 Release에서는 나중 등록이 덮어씀) · `CreateEffectSystem(이름)` · `CreateEffectSystem<T>()`(타입 → 이름 역조회) · `HasEffectSystemFactory` · `GetEffectSystemClassType` |
| `FPEffectRenderData` (`FPRenderingCommon.h`) | `Position`(`FPVector3`) · `Axis` · `Size` · `Color`(`FPVector4`) · `Material`(`FPMaterialInterface*`) — 아래 표 |
| `RenderingData::MeshBatchingKey` / `MeshBatchingKeyHash` (`FPRenderingCommon.h`) | 한 Draw Call로 묶을 수 있는지 판정하는 Key. Material **포인터가 아니라 내용**을 비교합니다: `NodeName` · VS/PS 이름 · `BlendState` · `Detail` · `TwoSided` · `bIsSky` · `bUsePlanarForwardReflections` · 텍스처 목록(`Resources`) · `Samplers`. Hash는 앞의 문자열 4개만 섞고 나머지는 `operator==`로 가립니다 |
| `RenderingData::FXInstanceItem` (`FPRenderingCommon.h`) | `Axis` · `Size` · `Color`(`float4`) — Effect 1개 = 원소 1개. 위치는 여기에 없고, `Position`으로 계산한 **Instance별 `MVPConstBuffer`**(별도 StructuredBuffer)에 담깁니다. `FXParticleVertexShader` / `FXParticlePixelShader`의 같은 이름 struct와 레이아웃이 맞아야 함 |
| 엔진 에셋 (`LoadEngineAssets()`가 `AssetOwner::Engine`으로 로드) | `FXParticleVertexShader` · `FXParticlePixelShader` · `DefaultFXMaterial`(`TwoSided`, `Details: "Translucent"`, `BS_FX_ALPHA`) · `BS_FX_ALPHA`(표준 알파 블렌드 `SRC_ALPHA / INV_SRC_ALPHA`). 이전에는 DEMO_WATER_SHIP의 `KM/` 폴더에 있던 셰이더를 **엔진 공용으로 옮긴 것**입니다(데모의 `KM/FXParticle*` 4개 파일 — Shader JSON 2 · `.vsh` · `.psh` — 은 삭제되고 `GameProjectLoader`의 로드 호출도 제거됨. 데모 Material은 같은 이름의 엔진 셰이더를 그대로 참조) |

**`FPEffectRenderData` 필드 규약** (`Axis`/`Size`/`Color`는 Material Parameter로 **리플렉션하지 않고** `RenderingData::FXInstanceItem`에 복사되며, `Position`은 Instance별 `MVPConstBuffer`의 World 행렬이 되어 둘 다 StructuredBuffer로 GPU에 올라감)

| 필드 | 의미 |
|---|---|
| `Position` | 판 **가운데**의 월드 위치 |
| `Axis` | `xyz` = 늘인 축(월드, 정규화), `w` = `0` 보통 빌보드 / `1` 늘인 빌보드 |
| `Size` | `xy` = 가로 · 세로(늘인 빌보드는 길이 · 폭), `z` = 화면 안 회전(라디안), `w` = 예비 |
| `Color` | RGB × 텍스처 + Alpha. 알파 블렌드는 `a`가 투명도, 더하기(Additive) 블렌드는 알파를 쓰지 않으므로 세기를 RGB에 곱해 넘김 |
| `Material` | 공유 Material. 이 포인터는 **그 프레임의 모든 RenderPass가 끝날 때까지 유효**해야 함 |

**빌보드 셰이더** — `Plane_StaticMesh`의 정점 위치는 쓰지 않고 **UV로 네 모서리를 다시 만듭니다**(메쉬 방향과 무관). VS는 `SV_InstanceID`로 `StructuredBuffer<MVPConstBuffer> MVPCBBuffer : register(t0)`와 `StructuredBuffer<FXInstanceItem> InstanceBuffer : register(t10)`를 짝지어 읽으며, 공용 Object 상수 버퍼(`b0`)는 쓰지 않습니다. `Axis.w = 0`이면 뷰 공간에서 `Size.xy` 크기의 판을 `Size.z`만큼 돌려 늘 카메라를 보게 하고, `Axis.w = 1`이면 판의 u축을 `Axis.xyz`에 고정한 채 v축만 카메라 쪽으로 돌립니다(카메라가 축 방향을 그대로 보면 `float3(0,1,0)`으로 대체). PS는 같은 `InstanceBuffer`(`t10`)에서 (VS가 넘겨준 `InstanceID`로) `Color`를 읽어 `텍스처(t1) × Color`를 그대로 출력하며 **조명을 받지 않습니다**.

**`Renderer::EffectRenderPass` 동작 (GPU Instancing)**

| 항목 | 동작 |
|---|---|
| 그리는 시점 | `MeshRenderPass`에서 카메라마다 Sky · Opaque · Masked · Translucent · Ocean이 끝난 뒤 1회, `Resolve` 직전. SceneCapture · 평면 반사 · Cascade Shadow · PostProcess · Gizmo에는 그리지 않음 |
| 정렬 | 모든 Effect를 카메라 위치와의 **거리 제곱 내림차순**(뒤→앞)으로 정렬. 서로 다른 EffectSystem의 Effect도 한 목록에서 섞여 정렬됨 |
| Instance Batching | 정렬된 순서를 그대로 둔 채, 같은 `MeshBatchingKey`가 **연속으로** 나오는 동안만 Batch에 쌓습니다. 다른 Key가 나오거나 Batch가 **100개**(`MaxEffectInstanceCount`)에 차면 바로 그리고 새 Batch를 시작합니다. 떨어져 있는 같은 Key 구간은 합치지 않습니다(뒤→앞 순서 보존) |
| 그리는 방식 | Batch마다 `FPAssetManager::MakeStructuredBuffer`로 StructuredBuffer 2개(`StructuredBuffer_FXEffectMVPCB` · `StructuredBuffer_FXEffectInstance`, 같은 이름의 이전 버퍼와 SRV는 해제 후 재생성)를 만든 뒤 `DrawIndexedInstancedMeshRenderItem(…, InstanceCount, DS_DEPTH_WRITE_OFF)`로 **Draw Call 한 번**에 그립니다. CPU에서 Material에 값을 쓰는 과정(`SetParameter`)은 없습니다 |
| Material 설정 | `TwoSided` · `BlendState` · `Detail` · `bIsSky` · `bUsePlanarForwardReflections`와 셰이더 · 리소스 · 샘플러를 Batch의 대표 Material에서 읽음(Batch 안에서는 모두 같은 Material). `Material == nullptr`인 항목은 건너뜀. 그림자는 드리우지 않음(`bCastShadow = false`) |
| Quad Mesh | 엔진 에셋 `Plane_StaticMesh` 하나를 모든 Effect가 공유 (대표 `MeshRenderItem`의 `Location/Rotation/Scale`은 Identity — Instance별 위치는 `MVPConstBuffer`로 전달) |

**수명 주기**

| 시점 | 호출 |
|---|---|
| 처음 `GetOrCreate` | Factory로 생성 → `Initialize()` (Material은 여기서 `MakeMaterial`로 System당 1회 생성) |
| 매 프레임 | `FPGameInstance::Tick`: `World::Tick` → `Update(DeltaTime)` / 게임 루프: Render List 생성 뒤 `CollectRenderData` → Render Pass → `FPEffectRenderList::Reset()` |
| `OpenLevel`(이미 World가 있을 때) | World를 해제하기 **전에** `FPEffectRenderList::Invalidate()`(Material 참조를 끊고 유효 개수 초기화) + `EffectSystemManager->Reset()` (남은 Effect가 해제된 리소스를 참조하지 않게) |
| 엔진 종료 | `FPGameInstance::Finalize`가 `Finalize()` 후 Instance 해제 |

**사용 방법**

```cpp
// 1) GameProjectLoader.cpp — 등록 (이름은 클래스 이름과 같게)
ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");

// 2) EffectSystem 구현
class CannonFireEffectSystem : public FPEffectSystem
{
public:
    virtual void Initialize() override;                                   // Material 만들기
    virtual void Update(float DeltaTime) override;                        // 위치 · 속도 · 수명만
    virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
    virtual void Reset() override;                                        // World 전환 시 전부 끔
    void Fire(const FPVector3& Pos, const FPVector3& Dir);                // 이 System만의 발생 함수
};

void CannonFireEffectSystem::CollectRenderData(FPEffectRenderList& RenderList)
{
    FPEffectRenderData Data;
    Data.Position = p.Pos;
    Data.Axis     = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);             // 보통 빌보드
    Data.Size     = FPVector4(size, size, p.Rot, 0.0f);
    Data.Color    = FPVector4(r, g, b, a);
    Data.Material = SmokeMaterial;                                  // System 수명 동안 유지되는 공유 Material
    RenderList.Submit(Data);
}

// 3) 어디서든 사용
auto* Manager = static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager());
Manager->GetOrCreate<CannonFireEffectSystem>()->Fire(MuzzlePos, MuzzleDir);
```

> [!NOTE]
> **Update(시뮬레이션)와 CollectRenderData(렌더 데이터 제출)는 일부러 분리**돼 있습니다. `Update`는 위치 · 속도 · 수명만 갱신하고, 크기 · 색처럼 그리기 위한 값은 `CollectRenderData`에서 계산합니다.

> [!WARNING]
> 코드를 읽어 확인한 현재 한계입니다(실행해서 확인하지 않음).
> - **Batching Key에는 Material의 상수 버퍼 값이 없습니다.** Batch의 상수 버퍼는 **첫 항목의 Material**에서 가져오므로, 셰이더 · 텍스처 · 상태가 같고 상수 값만 다른 두 Material이 연속으로 정렬되면 뒤의 값이 무시됩니다.
> - **StructuredBuffer를 카메라마다, Batch마다 새로 만듭니다.** Effect 종류가 거리 순으로 잘게 섞이면 Batch가 짧아져 Instancing 효과가 줄고 버퍼 생성 횟수가 늘어납니다.
> - **`GetOrCreate<T>()`는 `RegisterEffectSystem<T>`가 안 된 타입이면 `nullptr`을 돌려줍니다.** 호출하는 쪽에서 `nullptr`을 검사하세요(`CannonFireFX::Fire`는 검사함).
> - **`Update`는 `World::Tick` 뒤, 모든 Actor의 `Tick`이 끝난 다음에 불립니다.** 같은 프레임에 `Fire()`를 부른 Effect는 다음 프레임이 아니라 **그 프레임의 `Update`부터** 진행됩니다.
> - **엔진과 DEMO_WATER_SHIP이 같은 이름 `BS_FX_ALPHA`의 BlendState를 각각 로드합니다**(엔진 `BS_FX_ALPHA.json`, 데모 `KM/BS_FX_ALPHA.json`). `AddBlendStateData`가 이름 키로 덮어쓰며, 두 파일의 내용은 현재 **동일**해서 동작에는 문제가 없습니다. 다만 한쪽만 고치면 나중에 로드된 쪽(데모)이 엔진 값을 덮어쓰므로, 데모의 중복 파일을 지우는 편이 안전합니다.
> - **더하기 블렌드(`KM/BS_FX_ADD`)는 엔진 에셋으로 옮겨지지 않았습니다.** 엔진에는 `BS_FX_ALPHA`만 있어, Additive Effect는 게임 쪽에서 BlendState를 직접 로드해야 합니다.
> - **판 정렬은 Effect 단위(카메라 중심 거리)입니다.** 크기가 큰 판끼리는 정렬이 어긋날 수 있고, Opaque 깊이는 읽지만 쓰지는 않습니다(`DS_DEPTH_WRITE_OFF`).

#### Normal Line

| 항목 | 내용 |
|---|---|
| 컴포넌트 | `FPGizmoNormalLineComponent`. **`FPStaticMeshComponent`가 생성자에서 자동으로 만들어** 같은 메시 · 같은 Transform으로 `FPMeshNormalRenderProxyList`에 등록합니다. `SetActive`, `SetNormalLength(float)` |
| 토글 | `ForestPearlEngine::SetbNormal(bool)` → `Renderer::bNormal`. `false`이면 `NormalRenderPass`가 바로 반환합니다 (Tri_World: <kbd>F6</kbd>) |
| Render Pass | `NormalRenderPass` — `MeshRenderPass` 다음, `GizmoRenderPass` 다음에 호출. Topology `LINELIST` |
| 그리는 방식 | 메시의 **정점 1개 = 인스턴스 1개**. Input Layout의 `POSITION`(슬롯 0) · `NORMAL`(슬롯 1)을 `PER_INSTANCE_DATA`로 읽고 `DrawInstanced(2, 정점 수, 0, 0)`으로 선 1개(정점 2개)를 그립니다. 정점 수는 병합된 **고유 정점 수**(`VB_Cnt`)이며 Index Buffer는 사용하지 않습니다 |
| 선의 양끝 | `SV_VertexID`가 0이면 시작점(정점 위치), 1이면 끝점(`시작점 + WorldNormal * NormalLength`) |
| Normal Matrix | CPU(`CreateNormalRenderList`)에서 `transpose(inverse(World))`를 계산해 VS `b2`로 전달(`mNormal`, `NormalLength`, `NormalSign`). 셰이더의 `TransformWorldNormal()`이 이 행렬로 노멀을 월드로 변환하고 정규화합니다. World 행렬식이 0이면 그 항목은 그리지 않습니다 |
| 색 | 앞면 노멀은 초록 `(0, 1, 0, 1)`, **뒷면 노멀은 주황 `(1, 0.5, 0, 1)`** — `NormalDebugVertexShader`가 `NormalSign`으로 결정 |
| 뒷면 노멀 | `CreateNormalRenderList`가 메시 항목 하나당 `NormalRenderItem`을 **두 번** 등록합니다. 첫 번째는 `NormalSign = +1`(앞면, 초록), 두 번째는 `NormalSign = -1`(노멀 반대 방향, 주황)이며 선 끝점은 `WorldNormal * NormalLength * NormalSign`입니다. 따라서 Normal Line 항목 수와 Draw 수가 두 배가 됩니다 |
| 기본 길이 | `NormalLength = 1.0` |

```hlsl
// NormalDebugVertexShader.vsh
cbuffer NormalDebugConstBuffer : register(b2) { matrix mNormal; float NormalLength; };

float3 WorldPosition = mul(mWorld, float4(input.Position, 1.0f)).xyz;
float3 WorldNormal   = TransformWorldNormal(input.Normal, mNormal);
if (input.VertexID == 1) WorldPosition += WorldNormal * NormalLength;
```

> [!NOTE]
> 셰이더 에셋 로드는 `EngineLoader.h`의 `LoadEngineAssets()`가 처리합니다 (`DefaultGizmo*`, `NormalDebug*` 포함). Normal Line 전용 VS는 Input Layout이 다르므로 `LoadVertexShader` 대신 `LoadNormalDebugVertexShader`로 로드합니다.

### SceneCapture · RenderTarget (Mirror 데모)

`RenderTarget` · `DepthStencil` · `DepthStencilState`가 Material처럼 **JSON으로 등록하는 에셋**이 됐습니다. 이를 바탕으로 `FPSceneCaptureComponent2D`가 씬을 자신의 `RenderTarget`에 미리 그려 두면, 같은 프레임의 `MeshRenderPass`가 그 결과를 **보통의 `Texture2D`처럼** Material에서 샘플링할 수 있습니다 — Tri_World의 거울 데모 `AMirror`가 이 전체 경로를 보여 줍니다.

```mermaid
flowchart TD
    A["FPSceneCaptureComponent2D::Tick<br/>자신만의 View/Projection 계산"] --> B["Renderer::CreateSceneCaptureList<br/>Active & CaptureThisFrame인 항목만 스냅샷"]
    B --> C["SceneCaptureRenderPass<br/>캡처마다 자신의 RenderTarget/DepthStencil로 OMSetRenderTargets"]
    C --> D["MeshRenderList 전체를 그 View/Projection으로 다시 그림<br/>(HiddenActors는 건너뜀)"]
    D --> E["ResolveRenderTarget<br/>MSAA > 1: ResolveSubresource, MSAA == 1: CopyResource → SRV용 Resolve Texture"]
    E --> F["같은 프레임의 MeshRenderPass<br/>Material Textures[]에 TextureType: RenderTargetTexture2D로 그대로 샘플링"]
```

#### RenderTarget 에셋

```json
// Assets/RenderTarget/Mirror_RenderTarget.json (Tri_World)
{
  "Name": "Mirror_RenderTarget",
  "Type": "Texture2D",
  "SizeX": 512, "SizeY": 512,
  "RenderTargetFormat": "RGBA8",
  "ClearColor": [ 1.0, 0.0, 1.0, 1.0 ],
  "MSAA": 1,
  "MipMap": false
}
```

| 키 | 설명 |
|---|---|
| `Type` | 현재 `"Texture2D"`만 실제로 지원. 엔진 쪽 `EX)...(추후 지원).json` 예시 파일들(`Canvas2D` · `Cube` · `Texture2DArray` · `Volume`)은 이름 그대로 아직 미구현 |
| `RenderTargetFormat` | `FPRenderTargetFormat`: `R8` · `RG8` · `RGBA8` · `RGBA8_SRGB` · `R16F` · `RGBA16F` · `RG16F`(IBL용으로 열거형에만 추가. **JSON 문자열 변환 표에는 없어** JSON에 적으면 `RGBA8`이 됨) · `R32F` · `RGBA32F` · `RGBA10A2` |
| `ClearColor` | `SceneCaptureRenderPass`가 그 캡처를 그리기 **직전**(`Device.ClearRenderTargetView`)에 이 값으로 지움 |
| `MSAA` | `1`보다 크면 멀티샘플 텍스처로 생성 |
| `MipMap` | `true`면 Resolve Texture에 `D3D11_BIND_RENDER_TARGET\|SHADER_RESOURCE` + `D3D11_RESOURCE_MISC_GENERATE_MIPS`를 추가해 전체 밉맵을 만들 수 있게 함(자동 생성 호출은 현재 코드에 없음 — 바인드 플래그만 준비됨) |

로더: `FPAssetLoader::LoadRenderTargetTexture2D(Path, Owner)` → `FPAssetManager::AddRenderTargetTexture2DData`(설명만). `AllAssetDataCreate()`가 모든 항목에 대해 `MakeRenderTarget(FPRenderTargetTexture2DInfo&)`를 호출해 실제 GPU 리소스(`FPRenderTargetData{Texture, ResolveTexture, RenderTargetView, ShaderResourceView}`)를 만듭니다.

> [!IMPORTANT]
> `MakeRenderTarget`은 **항상 텍스처 두 장**을 만듭니다 — `CreateRTTex`가 `BIND_RENDER_TARGET`(실제로 그려지는, `MSAA`만큼 샘플될 수 있는) 텍스처와 `BIND_SHADER_RESOURCE`(항상 싱글 샘플) 텍스처를 따로 생성하고, `RenderTargetView`는 첫 번째에, `ShaderResourceView`는 두 번째("Resolve Texture")에 만듭니다. `ResolveRenderTarget`으로 첫 번째를 두 번째에 복사해야 비로소 Material에서 샘플링할 수 있는데, **`MSAA == 1`이어도 둘은 별개의 GPU 리소스라 이 복사가 항상 필요합니다.** `SceneCaptureRenderPass`는 캡처 항목 하나를 다 그린 직후 바로 이 복사를 호출합니다.
> `RenderingDevice::ResolveRenderTarget`은 실제 텍스처의 `SampleDesc.Count`를 조회해서, **`MSAA > 1`일 때만 `ResolveSubresource`를 쓰고 `MSAA == 1`이면 `CopyResource`를 씁니다**(예전에는 `MSAA == 1`에도 항상 `ResolveSubresource`를 호출했는데, D3D11 문서상 `ResolveSubresource`의 소스는 멀티샘플 텍스처여야 하므로 이는 사양을 벗어난 호출이었습니다 — 지금 고쳐졌습니다).

#### DepthStencil · DepthStencilState 에셋

```json
// Assets/DepthStencil/Mirror_DepthStencil.json (Tri_World)
{ "Name": "Mirror_DepthStencil", "SizeX": 512, "SizeY": 512,
  "DepthStencilFormat": "D24_S8_UINT", "ClearDepth": 1.0, "ClearStencil": 0,
  "MSAA": 1, "ShaderResource": false }
```
```json
// Assets/DepthStencilState/DS_DEPTH_ON.json (Engine)
{ "Name": "DS_DEPTH_ON", "DepthEnable": true, "DepthWriteMask": "ALL", "DepthFunc": "LESS_EQUAL",   // Pre-Pass가 쓴 깊이와 같은 값도 통과시키기 위해 LESS → LESS_EQUAL로 바뀜
  "StencilEnable": false, "StencilReadMask": 255, "StencilWriteMask": 255,
  "FrontFace": { "StencilFailOp": "KEEP", "StencilDepthFailOp": "KEEP", "StencilPassOp": "KEEP", "StencilFunc": "ALWAYS" },
  "BackFace":  { "StencilFailOp": "KEEP", "StencilDepthFailOp": "KEEP", "StencilPassOp": "KEEP", "StencilFunc": "ALWAYS" } }
```

`DepthStencilFormat`: `D16` · `D24_S8_UINT` · `D32F` · `D32F_S8X24_UINT`. `DepthStencilState` 필드는 `D3D11_DEPTH_STENCIL_DESC`에 거의 1:1로 매핑됩니다(`RenderingDevice::CreateDepthStencilState`).

| 단계 | 내용 |
|---|---|
| 로더 | `FPAssetLoader::LoadDepthStencil` / `LoadDepthStencilState` |
| Info/Data | DepthStencil: `Get/AddDepthStencilInfoData`, `Get/Add/Hast`<sup>**오타, 실제 이름**</sup>`DepthStencilData`, `MakeDepthStencil`<sup>(이전 오타 `MaketDepthStencil`은 수정됨)</sup>, `GetDepthStencilDataMap()`(주석조차 "살짝 아쉬움"). DepthStencilState: `Get/AddDepthStencilStateInfoData`, `Get/Add/HasDepthStencilStateData`, `MakeDepthStencilState` |
| GPU 리소스 | `FPDepthStencilData{Texture, DepthStencilView, ShaderResourceView, StencilShaderResourceView}`. `ShaderResource:false`면 `CreateDepthStencilSRView`/`CreateDepthStencilStencilSRView`가 그냥 `S_OK`만 반환(SRV 안 만듦) — `true`면 깊이 포맷을 `DSVFormatToSRVFormat`으로 바꿔 깊이값을, 스텐실 채널이 있는 포맷이면 `DSVFormatToStencilSRVFormat`으로 스텐실 값을 텍스처로 읽을 수 있게 함([StencilTexture2D](#texturetype-확장과-material-연동)) |
| Resize 대응 | `MakeDepthStencil`은 같은 이름이 이미 있으면 기존 SRV/DSV/Texture를 `Release()`한 뒤 다시 만듭니다(재해상도용) |

**백버퍼 깊이 버퍼도 이제 `DepthStencil` 에셋 하나**입니다(`"BackBufferDepthStencil"`): 이전에는 `Renderer::InitializeRenderer()`가 C++로 `FPDepthStencilInfo`를 채워 등록했지만, 지금은 **Built-In 에셋 JSON**(`Assets/BuiltIn/DepthStencil/BackBufferDepthStencil.json`)으로 정의하고 `LoadBuiltInDepthStencil`이 로드합니다. 크기 · MSAA는 `MakeBuiltInDepthStencil`이 GameSetting 해상도 × `ScaleX/Y`와 현재 MSAA로 정하며, 리사이즈 때는 `ResizeBuiltInRenderTargetAndDepthStencil()`이 다시 만듭니다 ([Built-In 에셋](#built-in-에셋)). `ClearDepthStencil()`은 이 정보(`GetBuiltInDepthStencilInfoData`)로 백버퍼 깊이를 Clear합니다.

> [!IMPORTANT]
> 예전에 하드코딩돼 있던 `enum {DS_DEPTH_ON, DS_DEPTH_OFF, DS_DEPTH_WRITE_OFF}` + `ID3D11DepthStencilState* DSState[3]` 배열과 `OMSetDepthStencilState(bool)`이 전부 사라졌습니다. 지금은 `EngineLoader.h`가 그 세 가지를 **엔진 소유의 `DepthStencilState` JSON 3개**(`DS_DEPTH_ON` / `DS_DEPTH_OFF` / `DS_DEPTH_WRITE_OFF`)로 로드하고, `OMSetDepthStencilState(void* InDepthStencilState)`가 만들어진 **State 객체**를 직접 받습니다. `GizmoRenderPass`/`NormalRenderPass`는 여전히 `ZEnable ? "DS_DEPTH_ON" : "DS_DEPTH_OFF"` 이름으로 `GetDepthStencilStateData`를 조회해 쓰지만, **`MeshRenderPass`/`SceneCaptureRenderPass`는 서브 패스가 넘기는 이름(Sky · Translucent `"DS_DEPTH_WRITE_OFF"`, Opaque · Masked `"DS_DEPTH_ON"`)을 조회**하고 `ZEnable`이 꺼졌을 때만 `"DS_DEPTH_OFF"`로 덮어씁니다 ([Mesh 서브 패스](#mesh-서브-패스)). Material JSON에는 더 이상 `"DepthStencilState"` 키가 없습니다.

**스텐실 State 6종 (엔진 기본, `LoadEngineAssets()`가 로드)** — 이름 규칙은 `DS_<깊이>_STENCIL_<동작>`입니다. 모두 `StencilEnable: true`, `StencilReadMask` / `StencilWriteMask` = `255`, `StencilFailOp` · `StencilDepthFailOp` = `KEEP`이고 앞면(`FrontFace`)과 뒷면(`BackFace`)이 같은 값입니다.

| 이름 | 깊이 | `StencilFunc` | `StencilPassOp` |
|---|---|---|---|
| `DS_DEPTH_ON_STENCIL_ON` | 테스트 On · 쓰기 `ALL` | `ALWAYS` | `REPLACE` |
| `DS_DEPTH_OFF_STENCIL_ON` | 테스트 Off | `ALWAYS` | `REPLACE` |
| `DS_DEPTH_WRITE_OFF_STENCIL_ON` | 테스트 On · 쓰기 `ZERO` | `ALWAYS` | `REPLACE` |
| `DS_DEPTH_ON_STENCIL_EQUAL_KEEP` | 테스트 On · 쓰기 `ALL` | `EQUAL` | `KEEP` |
| `DS_DEPTH_ON_STENCIL_EQUAL_INCR` | 테스트 On · 쓰기 `ALL` | `EQUAL` | `INCR` |
| `DS_DEPTH_ON_STENCIL_NOTEQUAL_KEEP` | 테스트 On · 쓰기 `ALL` | `NOT_EQUAL` | `KEEP` |

> [!WARNING]
> 이 6개 중 **`DS_DEPTH_ON_STENCIL_ON`만** 실제로 쓰입니다 — `CustomDepthStencilPass`(`StencilRefValue != 1`인 메시)와 `OpaqueRenderPass`(`bCustomDepthStencil`인 메시 전체, BackBuffer 쪽)가 둘 다 이 State로 그립니다([Depth Pre-Pass](#depth-pre-pass)). 나머지 5개는 코드에서 이름으로 조회하는 곳이 없습니다(`EngineLoader.h`에만 등장). Material에서 DepthStencilState를 고르는 방법도 없어졌습니다. `RenderingDevice::OMSetDepthStencilState(void*, UINT StencilRef = 0)`로 StencilRef를 넘길 수 있게 됐지만, 사용하는 곳은 위 두 Pass뿐이고 나머지 Pass는 기본값 `0`입니다 (코드를 읽어 정리한 내용이며 실행으로 확인하지는 않았습니다).

> [!NOTE]
> `ClearDepthStencilView(void* InDepthStencilView, float ClearDepth, UINT8 ClearStencil)`(`RenderingDevice.cpp`)가 `DeviceContext->ClearDepthStencilView(DepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, ClearDepth, ClearStencil)`로 수정되어, `DepthStencil` JSON의 `ClearDepth`/`ClearStencil` 값을 실제로 사용합니다(예전엔 `D3D11_CLEAR_DEPTH`에 `1.0f, 0`을 항상 그대로 넘겨 JSON 값이 무시됐음). `Renderer::ClearDepthStencil()`이 `GetDepthStencilInfoData(이름)`으로 각 `DepthStencil`의 `ClearDepth`/`ClearStencil`을 가져와 넘깁니다(백버퍼 포함). `ClearBackBuffer`도 같은 방식으로 매개변수를 받습니다.

#### TextureType 확장과 Material 연동

```cpp
// Renderers/FPRenderingCommon.h
enum FPTextureType
{
    Texture2D, Texture2DArray, RenderTargetTexture2D, DepthStencilTexture2D, StencilTexture2D,
    CubeMap,
    Texture2DMS,   // MSAA Texture2DMS 리소스 — 리플렉션 전용, JSON으로 직접 지정하지 않음
    FPTextureType_MAX_
};
```

Material JSON의 `Textures[].TextureType`에 `"RenderTargetTexture2D"` / `"DepthStencilTexture2D"` / **`"StencilTexture2D"`**를 쓸 수 있습니다(`Mirror_Material.json` · `PostProcessMaterial.json`이 실제 예). `StencilTexture2D`는 `DepthStencilTexture2D`와 **같은 `DepthStencil` 에셋**을 가리키지만, 깊이 대신 **스텐실 채널만 보는 SRV**(`FPDepthStencilData::StencilShaderResourceView`, [Depth Pre-Pass](#depth-pre-pass))를 바인딩합니다. 문제는 HLSL `Texture2D` / `Texture2DMS` 변수는 셰이더 리플렉션에도 **항상 `Texture2D`(또는 MSAA면 `Texture2DMS`)로만 보인다는 점**인데, `FPMaterial::SetNamedTexture`가 이를 호환 처리합니다.

```cpp
// FPMaterial.cpp — SetNamedTexture
const bool IsRenderOrDepthAsset = (TextureType == RenderTargetTexture2D || TextureType == DepthStencilTexture2D || TextureType == StencilTexture2D);
const bool TypeCompatible = (Resource.TextureType == TextureType) || (IsRenderOrDepthAsset && (Resource.TextureType == Texture2D || Resource.TextureType == Texture2DMS));
if (!TypeCompatible || Resource.Slot >= 128) { /* 실패 처리 */ }
...
Resource.TextureType = TextureType;   // 리플렉션이 준 Texture2D/Texture2DMS를 요청한 실제 타입으로 덮어씀
```

리플렉션이 매겨 둔 `Texture2D`(또는 `Texture2DMS`)를 요청한 실제 타입(`RenderTargetTexture2D` · `StencilTexture2D` 등)으로 **덮어써 두기 때문에**, 그 뒤 렌더링 시점에는 타입을 보고 바로 알맞은 저장소에서 SRV를 찾을 수 있습니다. `Texture2DMS`는 `RenderingDevice::ReflectionShader`가 `D3D_SRV_DIMENSION_TEXTURE2DMS` 바인딩을 만나면 붙이는 타입이며, Material JSON `TextureType`으로 **직접 지정하는 값이 아닙니다**(지정해도 `GetReflectionData` 조회 시 해당 텍스처가 애초에 `Texture2DMS`로 리플렉션돼 있어야 호환됨).

```cpp
// Renderer::MeshRenderPass / SceneCaptureRenderPass / PostProcessRenderPass — 텍스처 바인딩, 세 Pass 모두 동일
if (TextureItem.TextureType == Texture2D)             TextureData = AssetManager->GetTextureData(AssetName).ShaderResourceView;
if (TextureItem.TextureType == Texture2DArray)        TextureData = AssetManager->GetTextureArrayData(AssetName).TextureArraySRV;
if (TextureItem.TextureType == RenderTargetTexture2D) TextureData = AssetManager->GetRenderTargetData(AssetName).ShaderResourceView;
if (TextureItem.TextureType == DepthStencilTexture2D) TextureData = AssetManager->GetDepthStencilData(AssetName).ShaderResourceView;
if (TextureItem.TextureType == StencilTexture2D)      TextureData = AssetManager->GetDepthStencilData(AssetName).StencilShaderResourceView;
Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
```

> [!NOTE]
> `FPTextureData`의 SRV 필드도 이름이 `TextureResource` → **`ShaderResourceView`로 바뀌었습니다**, `FPRenderTargetData`/`FPDepthStencilData`와 이름을 맞춘 것입니다.
> `DSVFormatToStencilSRVFormat`은 `D24_UNORM_S8_UINT → X24_TYPELESS_G8_UINT`, `D32_FLOAT_S8X24_UINT → X32_TYPELESS_G8X24_UINT`만 매핑하고, 그 밖의 포맷(`D16` · `D32F` 등 스텐실이 없는 포맷)은 `DXGI_FORMAT_UNKNOWN`을 돌려줘 `CreateDepthStencilStencilSRView`가 SRV 생성을 **건너뜁니다**(`ShaderResource: true`라도 스텐실 SRV는 비어 있음).

#### SceneCaptureComponent 계열

`FPSceneCaptureComponent`(추상, `FPSceneComponent` 상속) → `FPSceneCaptureComponent2D`(구현) / `FPSceneCaptureComponentCube`(빈 스텁, `{}`). `FPPlanarReflectionComponent`는 이제 **실제로 구현**됐습니다([Planar Reflection](#planar-reflection-평면-반사)). 반면 `FPSceneCaptureComponentCube`는 여전히 빈 스텁이라, 기존 `FPSpotLightComponent`/`FPRectLightComponent`처럼 아직 인스턴스화할 수 없습니다(부모의 순수 가상 함수를 하나도 구현하지 않음). `FPSkyLightComponent`는 한때 같은 처지였지만 [Environment Mapping](#environment-mapping-sky-light--sphere-map) 추가로 실제 구현체가 됐습니다.

> [!NOTE]
> `FPSceneCaptureComponent`(베이스)에 있던 `Fov` · `Aspect` · `Zn` · `Zf` · `ViewMatrix` · `ProjectionMatrix` · `SceneCaptureItem`과 순수 가상 함수 `SetFov` · `SetAspect` · `SetZn` · `SetZf`는 **`FPSceneCaptureComponent2D`로 옮겨졌습니다**(`SceneCaptureList` 해제도 `~FPSceneCaptureComponent2D()`가 맡음). 베이스는 `RenderTarget` · `DepthStencil` 이름 · `CaptureEveryFrame` · `HiddenActors`만 가져, 투영 파라미터가 필요 없는 `FPPlanarReflectionComponent`가 이를 상속합니다. 또 `FPSceneComponent`는 월드/로컬 Transform 계산 때마다 `Location/Rotation/Scale Matrix`를 갱신하는 `CalculateTransformMatrices()`를 갖게 되어, 행렬 갱신이 `Tick()`에서 분리됐습니다.

| 항목 | 내용 |
|---|---|
| 기본값 | `Fov = 45°`, `Aspect = 960/600`, `Zn = 1`, `Zf = 300`(`FPCameraComponent`의 기본값은 `1000`으로 바뀌어 서로 다름), `RenderTarget = "BackbufferRenderTarget"`(소문자 b — 실제로 이 이름의 에셋은 없어서, `SetRenderTarget`을 호출하지 않은 캡처는 매 프레임 "RenderTarget not loaded" 로그만 남김), `DepthStencil = "BackBufferDepthStencil"`, `CaptureEveryFrame = CaptureThisFrame = true` |
| 등록 | `RegistSceneCaptureComponent()`가 `FPGameInstance::GetSceneCaptureList()`(새 14번째 SubSystem)에 `RegistRenderList()`로 등록하고, 자기 멤버 변수들의 **포인터**를 `SceneCaptureProxy`(멤버 이름은 `SceneCaptureItem`)에 꽂아 둠(Light·Camera와 같은 "포인터 등록, 매 프레임 역참조" 패턴) |
| `Tick()` | `ViewMatrix = Translation(-Location) × Rotation.Transpose()`, `ProjectionMatrix`는 `RecalculateProjectionMatrix()`로 계산 — `ProjectionMode`가 `Perspective`면 `PerspectiveFovLH(Fov, Aspect, Zn, Zf)`, `Orthographic`이면 `OrthographicOffCenterLH`([투영 모드](#투영-모드-perspective--orthographic)). `FPCameraComponent::Tick()`과 같은 공식(공통 베이스로 추출되지는 않고 중복 구현) |
| `AddHiddenActor` / `RemoveHiddenAcotr`<sup>(오타, 실제 이름)</sup> / `EmptyHiddenActor` | `FPActor*` → `Actor->GetName()` 문자열을 `HiddenActors`에 추가/제거/전체 삭제 |
| 매 프레임 흐름 | `Renderer::CreateSceneCaptureList()`가 `Active && CaptureThisFrame`인 항목만 복사 → `SceneCaptureRenderPass()`가 캡처마다 **`MeshRenderList` 전체**를 그 캡처의 View/Projection으로 다시 그리고(`ActorName`이 `HiddenActors`에 있으면 `continue`) 끝나면 `ResolveRenderTarget` |

`HiddenActors` 비교가 `RenderItem::ActorName`(문자열)으로 이루어지므로, 이를 뒷받침하는 두 가지가 같은 범위에서 함께 바뀌었습니다: `FPStaticMeshComponent::SetRenderItemData()`가 새 `RenderItem::OwnActor`(소유 액터 포인터)를 채우고 `Renderer::CreateMeshRenderList()`가 `MeshRenderData.ActorName = OwnActor->GetName()`으로 옮기며(작성자 주석: *"살짝 맘에 들지는 않네..."*), `FPWorld::SpawnActor`/`OpenLevel`은 이름을 안 준 액터에 `FPWorld::GenerateUniqueActorName(ClassName)`(`ClassName + "_" + 카운터`)로 **고유 이름을 자동 생성**하도록 바뀌었습니다(이전엔 빈 이름이 그대로 남을 수 있었음).

> [!NOTE]
> **`FPCameraComponent`는 더 이상 `RenderTarget`/`DepthStencil` 필드와 `Set/GetRenderTarget` · `Set/GetDepthStencil`을 가지지 않습니다.** `RenderingData::CameraItem`의 두 필드와 `MeshRenderPass`의 카메라별 RenderTarget 분기도 삭제되어, `MeshRenderPass`는 항상 Built-In RenderTarget(`MeshRenderPass-RT-BuiltIn`)에 그립니다. 별도 RenderTarget에 장면을 비추려면 `FPSceneCaptureComponent`(`SceneCaptureRenderPass`)를 사용하세요.

#### 데모 — `AMirror` (거울)

```cpp
// Games/Release_Game/Tri_World/AMirror.cpp — Initialize()
MirrorPlane = new FPStaticMeshComponent(this, "Plane_StaticMesh");     // 거울 표면
MirrorPlane->SetRelativeRotation({-90.0f, 0.0f, 0.0f});
MirrorPlane->SetMaterial(AssetManager->MakeMaterial("Mirror_Material"));

SpringArm = new FPSpringArmComponent(this);                            // Player와 같은 오프셋/각도
SpringArm->TargetArmLength = 20.0f;
SpringArm->bUsePawnControlRotation = true;

ScreenCaptureComponent = new FPSceneCaptureComponent2D(this);          // "거울 뒤의 카메라"
ScreenCaptureComponent->SetupAttachment(SpringArm);
ScreenCaptureComponent->SetRenderTarget("Mirror_RenderTarget");
ScreenCaptureComponent->SetDepthStencil("Mirror_DepthStencil");
ScreenCaptureComponent->AddHiddenActor(this);                          // 거울 자신은 반사에서 제외(무한 재귀 방지)
ScreenCaptureComponent->SetAspect(1.0f);                               // 512×512 정사각 RenderTarget에 맞춤
```

| 항목 | 내용 |
|---|---|
| Material | `Mirror_Material.json` — `PixelShader: "MirrorPixelShader"`, `Parameters` 없음, `Textures: [{"Parameter":"MirrorTex","Asset":"Mirror_RenderTarget","TextureType":"RenderTargetTexture2D"}]` |
| 셰이더 | `MirrorPixelShader.psh` — 라이팅 없이 `MirrorTex.Sample(Smpler, uv)`를 그대로 반환하는 가장 단순한 PS |
| 입력 | 컨트롤러 0의 `IA_SetMoveCamera`/`IA_ZoomCamera`를 `CameraMove`/`CameraZoom`에 바인딩 — `AMirror`를 Possess하면 Player 카메라와 똑같은 조작으로 "거울 뒤 카메라"의 `SpringArm`을 움직이고 줌할 수 있음 |
| 등록 | `ClassRegistry->Register<AMirror>("AMirror")`. `LoadAssets()`가 `MirrorPixelShader.json` · `Mirror_RenderTarget.json`(`LoadRenderTargetTexture2D`) · `Mirror_DepthStencil.json`(`LoadDepthStencil`) · `Mirror/Mirror_Material.json`을 등록 |
| 배치 | `Assets/Level/TriWorld.json`에 `"class": "AMirror"`로 배치돼 있고, `GameController`의 `ControllPawn` 목록에도 추가되어 있어 다른 데모 Pawn들과 함께 Possess 전환으로 조종할 수 있음 |

> [!NOTE]
> 코드를 살피다 눈에 띈, 의도적인지 확실치 않은 변경 두 가지: `FPLightComponentBase`(추상 베이스)의 기본 `Ambient`가 `{0.2,0.2,0.2,1.0}` → `{0.2,0.2,0.2,0.2}`로 알파까지 `0.2`가 돼 버렸습니다(복사 실수처럼 보이지만 실제 사용되는 값은 아래 참고). 반면 `FPDirectionalLightComponent`의 생성자 자체 기본값은 `{0.2,...,1.0}` → `{0.35,0.35,0.35,1.0}`로 알파는 그대로 두고 밝기만 올렸는데, Directional Light를 만들 때 실제로 쓰이는 건 이쪽입니다.

### 투영 모드 (Perspective ↔ Orthographic)

`FPCameraComponent`(메인 카메라)와 `FPSceneCaptureComponent2D`(캡처 카메라)는 **원근(Perspective)** 과 **직교(Orthographic)** 투영을 모두 지원합니다. 모드를 나타내는 `enum FPProjectionMode { Perspective, Orthographic }`은 `Renderers/FPRenderingCommon.h`에 있습니다.

| 항목 | 내용 |
|---|---|
| 멤버 | `ProjectionMode`(기본 `Perspective`), `OrthoWidth`(기본 `100.0f`) — 두 컴포넌트 모두 `Fov` · `Aspect` · `Zn` · `Zf`와 나란히 가짐 |
| 계산 | 두 컴포넌트가 각각 `RecalculateProjectionMatrix()`(**같은 코드를 중복 구현**, 공통 베이스로 추출하지 않음)를 가집니다. `Perspective`면 `MatrixPerspectiveFovLH(Fov, Aspect, Zn, Zf)`, `Orthographic`이면 `HalfWidth = OrthoWidth × 0.5`, `HalfHeight = HalfWidth / Aspect`로 **`MatrixOrthographicOffCenterLH(-HalfWidth, HalfWidth, -HalfHeight, HalfHeight, Zn, Zf)`** |
| 호출 시점 | `SetProjectionMode(Mode)`가 모드를 바꾸고 **그 자리에서** 다시 계산하며, `Tick()`도 매 프레임 `RecalculateProjectionMatrix()`를 부릅니다. 그래서 `OrthoWidth` · `Fov` · `Aspect` 같은 멤버를 직접 바꿔도 **다음 Tick에 반영**됩니다 |
| `FPCameraComponent` API | `SetProjectionMode(FPProjectionMode)`. **`GetProjectionMode()` · `SetOrthoWidth()`는 없고**, 멤버 `ProjectionMode` · `OrthoWidth`가 `public`이라 직접 읽고 씁니다 |
| `FPSceneCaptureComponent2D` API | `SetProjectionMode(FPProjectionMode)` · `SetOrthoWidth(float)` · `GetProjectionMode()`(모두 `virtual`). 멤버 `ProjectionMode` · `OrthoWidth`는 `protected` |
| 직교 범위 | 가로 폭이 `OrthoWidth`(월드 단위)이고 세로는 `Aspect`로 결정됩니다. 깊이 범위는 `Zn ~ Zf`(기본값은 카메라 1 ~ 1000, SceneCapture 1 ~ 300)이고 **`Fov`는 쓰이지 않습니다** |

```cpp
// 메인 카메라: 모드 전환 (Player가 GetPlayerCamera()로 카메라를 내줌)
FPCameraComponent* Cam = Player->GetPlayerCamera();
Cam->SetProjectionMode(Cam->ProjectionMode == Perspective ? Orthographic : Perspective);
Cam->OrthoWidth = 60.0f;                       // 직교 가로 폭 (Tick에서 반영)

// 캡처 카메라(AMirror): GetScreenCaptureComponent()로 받아 같은 방식으로
FPSceneCaptureComponent2D* Capture = Mirror->GetScreenCaptureComponent();
Capture->SetProjectionMode(Orthographic);
Capture->SetOrthoWidth(40.0f);
```

**Tri_World 데모** — `GameController`가 두 입력을 묶습니다(`Down`, 모두 키보드 전용).

| Input Action | 키 | 핸들러 | 동작 |
|---|---|---|---|
| `IA_ToggleMainCameraProjection` | <kbd>]</kbd> (`VK_OEM_6`) | `GameController::ToggleMainCameraProjection` | `FPGameplayStatics::GetActorOfClass(GetWorld(), "Player")`로 `Player`를 찾아 `GetPlayerCamera()`의 모드를 뒤집음. `Player`가 없으면 아무 일도 안 함 |
| `IA_ToggleSceneCaptureProjection` | <kbd>[</kbd> (`VK_OEM_4`) | `GameController::ToggleSceneCaptureProjection` | `"AMirror"`를 찾아 `GetScreenCaptureComponent()`의 모드를 뒤집음. 거울이 없으면 아무 일도 안 함 |

> [!WARNING]
> **코드를 읽어 정리한 것이며 실행으로 확인하지는 않았습니다.** 엔진의 셰이더 일부는 투영이 원근이라고 가정하고 있어, 직교 모드에서는 아래 결과가 달라질 것으로 **예상**됩니다.
> - **SkyBox**: `DefaultSkyBoxQuadVertexShader`가 `mInverseProj`로 Clip 좌표를 View 방향으로 되돌려 환경맵 방향 `uvw`를 만듭니다. 직교에서는 이 값이 "방향"이 아니라 **View 공간 위치**라 배경이 달라 보일 것입니다.
> - **시선 벡터**: `PixelLight.hlsli`의 `DirLight`는 `V = normalize(-posv)`, `EnvLight`는 `reflect(normalize(posv), N)`로 시선을 **카메라 위치에서 점으로 향하는 방향**으로 계산합니다. 직교의 시선은 모든 점에서 같은 방향(+Z)이어야 하므로 Specular · 환경맵 반사가 원근 때와 다르게(어긋나게) 보일 수 있습니다.
> - **줌**: 마우스 휠은 SpringArm 길이(`TargetArmLength`)만 바꿉니다. 직교 투영은 거리와 무관하게 크기가 같으므로 **휠 줌으로는 화면 크기가 변하지 않고**, 크기를 바꾸려면 `OrthoWidth`를 바꿔야 합니다. 거리는 `Zn ~ Zf` 클리핑에만 영향을 줍니다.
> - **Planar Reflection**과 직교 투영의 조합도 확인하지 않았습니다.

### Cascade Shadow Map (CSM)

Directional Light가 **Cascade Shadow Map**으로 그림자를 만듭니다. 카메라 시야를 거리별 구간(Cascade)으로 나눠 구간마다 Shadow Map 한 장(DepthStencil Array의 슬라이스)을 만들되 **Geometry Shader Instancing으로 Light당 Draw 1번에 모든 Cascade를 그리고**, PS가 픽셀의 깊이에 맞는 Cascade를 골라 그림자를 판정합니다.

```mermaid
flowchart TD
    DL["FPDirectionalLightComponent 생성자<br/>CreateCascadeShadowMap(4, 2048) → CascadeShadowMap_N<br/>FPCascadeShadowRenderProxyList에 설정 포인터 등록"] --> CL["Renderer::CreateCascadeShadowRenderList<br/>CastShadow인 Light만 복사"]
    CL --> U["UpdateCascadeShadowMaps(CamItem)<br/>MeshRenderPass(카메라마다) · PlanarReflectionRenderPass(반사 항목마다) · SceneCaptureRenderPass(캡처마다)"]
    U --> NF["CalculateCascadeNearFar<br/>Log / Uniform Split을 CascadeSplitLambda로 보간"]
    NF --> FR["CalculateFrustumCascade<br/>Cascade별 절두체 8점 · 중심"]
    FR --> LVP["CalculateCascadeLightViewProj<br/>Bounding Sphere 직교 투영 + Texel Snapping"]
    LVP --> SM["CascadeShadowMapRenderPass (Light당 1번)<br/>배열 전체 DSV · VS → GS가 Cascade 수만큼 복제<br/>bCastShadow 메시 깊이만"]
    SM --> CB["CascadeShadowConstBuffer → PS b13<br/>CascadeShadowMap → t123, 비교 샘플러 → s13"]
    CB --> PS["PS: CalculateShadow(WorldPos, ViewDepth, N)<br/>Diffuse · Specular × Shadow"]
    PS --> CLR["그 시점의 그리기가 끝나면 ClearCascadeShadowMaps()"]
```

#### 설정 — `FPDirectionalLightComponent`

| 멤버 (`protected`) | 기본값 | Setter | 설명 |
|---|---|---|---|
| `CastShadow` | `true` | **없음** | 이 Light가 그림자를 만드는지. `false`면 `CreateCascadeShadowRenderList`가 건너뜀 (아래 WARNING 참고) |
| `CascadeCount` | `4` | `SetCascadeCount(n)` | Cascade 수. **8보다 크면 8로 잘림**(`MAX_CASCADE`), 0은 막지 않음. 바꾸면 `UpdateCascadeShadowMap`이 Shadow Map을 다시 만듦 |
| `ShadowResolution` | `2048` | `SetShadowResolution(n)` | Cascade 한 장의 해상도(정사각). 바꾸면 Shadow Map을 다시 만듦 |
| `DynamicShadowDistance` | `150.0` | `SetDynamicShadowDistance(f)` | 그림자를 그리는 최대 거리. Cascade 분할은 `min(카메라 Zf, 이 값)`까지 |
| `CascadeSplitLambda` | `0.75` | `SetCascadeSplitLambda(f)` | `0` = 균등 분할, `1` = 로그 분할. 그 사이는 보간 |
| `CascadeTransitionFraction` | `0.1` | `SetCascadeTransitionFraction(f)` | Cascade 끝부분에서 다음 Cascade와 섞는 구간의 비율 |
| `ShadowDistanceFadeoutFraction` | `0.1` | `SetShadowDistanceFadeoutFraction(f)` | `DynamicShadowDistance` 앞에서 그림자를 서서히 없애는 구간의 비율 |
| `ShadowBias` | `0.3` | `SetShadowBias(f)` | 고정 깊이 Bias(월드 단위 — 셰이더에서 Cascade의 Light 깊이 범위로 나눠 정규화) |
| `ShadowSlopeBias` | `0.15` | `SetShadowSlopeBias(f)` | Slope-Scaled Bias 가중치 |
| `DistanceMargin` | `200.0` | `SetDistanceMargin(f)` | Light 카메라를 Cascade 중심에서 빛의 반대 방향으로 `반지름 + 이 값`만큼 물려 둠. 화면 밖의 그림자 캐스터도 Shadow Map에 들어오게 함 |
| `CascadeShadowMapName` | `"CascadeShadowMap_<번호>"` | — | `FPAssetManager::CreateCascadeShadowMap`이 자동으로 붙인 DepthStencilArray 이름(번호는 생성 순서) |

메시 쪽은 `FPMeshComponent::SetCastShadow(bool)`(기본 `true`)로 Shadow Map에 그릴지 정합니다. Tri_World의 `Terrain`은 `SetCastShadow(false)`입니다.

#### 리소스 — DepthStencil Array

| 항목 | 내용 |
|---|---|
| 구조체 | `FPDepthStencilArrayInfo`(Name · SizeX/Y · Format · `ArraySize` · ClearDepth/Stencil · MSAA · ShaderResource) / `FPDepthStencilArrayData`(Texture · **`std::vector<void*> DepthStencilView`**(슬라이스마다 1개, 그대로 유지) · **`void* ArrayDepthStencilView`**(모든 슬라이스를 한 번에 묶는 DSV, `RenderingDevice::CreateDepthStencilArrayView`로 생성, Layered Rendering용) · SRV · Stencil SRV) |
| 생성 | `CreateCascadeShadowMap(CascadeCount, ShadowResolution)` → `D32F` · MSAA 1 · `ShaderResource: true` · `ArraySize = CascadeCount`로 Info를 등록하고 즉시 `MakeDepthStencilArray` → `RenderingDevice::CreateDepthStencilArrayTexture` / `…ArrayViews` / `…ArraySRView`(`Texture2DArray` SRV) / `…ArrayStencilSRView`(`D32F`는 스텐실이 없어 만들지 않음) |
| 갱신 | `UpdateCascadeShadowMap(이름, Count, Resolution)` — Info를 고치고 `MakeDepthStencilArray`가 기존 리소스를 `Release`한 뒤 다시 만듦 |
| Clear | `ClearDepthStencil()`(프레임 시작)이 모든 DepthStencilArray를 Clear하고, 각 시점의 그리기가 끝날 때 `ClearCascadeShadowMaps()`가 다시 Clear. `MakeDepthStencil` · `MakeDepthStencilArray`도 **리소스를 만든 직후** Info의 `ClearDepth/Stencil`로 한 번 Clear해, 처음 실제로 그려지는 프레임 전까지 초기 Depth 값이 보장되지 않던 문제를 없앴습니다 |
| `DefaultShadowMap`(신규, 엔진 리소스) | `4×4` · `D32F` · `ArraySize 1`의 아주 작은 더미 DepthStencilArray(`LoadEngineAssets()`가 로드). `ShadowIndex`가 `CascadeShadowList` 범위 밖이거나(`(unsigned int)-1` 기본값 등) 해당 Light의 Shadow Map이 아직 없을 때, `DrawMeshRenderItem` · `DrawSceneCaptureMeshItem` · `DrawOceanRenderItem`이 PS `t123`에 **Null SRV 대신 이 더미**를 바인딩합니다. 그림자를 지는 Light가 전혀 없는 레벨에서 Opaque/Masked/Translucent 메시가 아예 그려지지 않는 문제(아래 WARNING 참고)는 이 리소스와 무관하게 **여전히 남아 있습니다** — 이건 `ShadowList`가 비어 있으면 서브 패스 루프 자체가 0번 도는 별개의 구조적 문제입니다 |

#### 계산 — `Renderer`

| 단계 | 함수 | 내용 |
|---|---|---|
| ① 구간 | `CalculateCascadeNearFar(Zn, Zf, Count, Distance, Lambda)` | `EffectiveFar = min(Zf, DynamicShadowDistance)`. `i`번째 경계 = `Lambda × (Zn × (Far/Zn)^(i/N)) + (1 − Lambda) × (Zn + (Far − Zn) × i/N)` |
| ② 절두체 | `CalculateFrustumCascade(CamItem, NearFarList)` | 카메라의 `Fov` · `Aspect`(직교면 `OrthoWidth`)와 Cascade Near/Far로 투영을 다시 만들고, `View × CascadeProj`의 역행렬로 NDC 8점을 월드로 옮겨 중심을 구함. 그래서 `CameraItem` · `SceneCaptureItem`이 Projection 설정을 함께 들고 다니게 됐습니다 |
| ③ Light 행렬 | `CalculateCascadeLightViewProj(...)` | 중심에서 가장 먼 꼭짓점까지를 반지름 `R`로 삼아 **크기가 고정된** 직교 투영 `[-R, R]²`, Near `0` · Far `R + DistanceMargin + R`. Light 위치 = 중심 − 방향 × (`R + DistanceMargin`), `MatrixLookToLH`(방향이 거의 수직이면 Up을 `+Z`로). **Texel Snapping**: Light View 공간의 중심을 텍셀 크기(`2R / ShadowResolution`) 단위로 내림해 카메라가 움직여도 그림자 가장자리가 떨리지 않게 함 |
| ④ 그리기 | `CascadeShadowMapRenderPass(CascadeShadowItem, ShadowCascadeCB, RepresentativeLightPosition)` → `CascadeShadowMapMeshRenderPass` | **Light마다 1번**. PS `t123`을 먼저 비우고(같은 리소스 읽기/쓰기 충돌 방지) **전체 슬라이스 DSV**(`ArrayDepthStencilView`) 하나만 `OMSetRenderTargets(0, nullptr, DSV)`로 바인딩, 뷰포트 = `ShadowResolution`². `CascadeShadowMapMeshRenderPass`가 GS 이름 `DefaultShadowCascadeGS` + `CascadeCount`(1 ~ 8)로 Variant를 고르고, Opaque · Masked · Translucent 목록의 `bCastShadow` 메시를 `DrawShadowMeshRenderItem`으로 그림(아래 "Shadow 그리기"). 그리는 순서는 `SortMeshIndexForShadow`로 **Light 위치에서 가까운 것부터**([Mesh 정렬](#mesh-정렬-카메라-거리)) — Cascade별 View/Projection이 없으므로 `ShadowCamItem.Location`에는 **가장 가까운 Cascade의 Light 위치** 하나만 넘김 |
| ⑤ 상수 | `UpdateCascadeShadowMaps(CamItem)`의 반환값 | Light마다 `CascadeShadowConstBuffer` 1개: Cascade별 `mLightViewProj` · `CascadeNear/Far` · `CascadeDepthRange`(= Light 투영 `Far − Near`) + Light 설정 + `LightDirectionView`(빛 방향을 카메라 View 공간으로 변환) |

#### Shadow 그리기 — Geometry Shader Instancing (한 Draw로 모든 Cascade)

예전에는 Cascade마다 슬라이스 DSV를 바인딩하고 메시 전체를 다시 그렸습니다(`Cascade 수 × 캐스터`). 지금은 **캐스터를 한 번만 그리고**, Geometry Shader가 삼각형을 Cascade 수만큼 복제해 `SV_RenderTargetArrayIndex`로 슬라이스를 고릅니다.

```mermaid
flowchart LR
    IA["IA: Position VB만<br/>(Normal · UV · Color 입력 없음)"] --> VS["DefaultShadowVertexShader<br/>WorldPosition = mul(WorldMatrix, Position)"]
    VS --> GS["DefaultShadowCascadeGS<N><br/>[instance(N)] · SV_GSInstanceID = Cascade<br/>Position = mul(LightViewProj[ID], WorldPosition)"]
    GS --> RS["SV_RenderTargetArrayIndex = Cascade<br/>→ DepthStencilArray 슬라이스"]
    RS --> NP["PS 없음 · 깊이만 기록"]
```

| 항목 | 내용 |
|---|---|
| VS `DefaultShadowVertexShader` | 입력은 `POSITION`(float4) 하나(`InputLayout: "ShadowPosition"`). `b0`의 `WorldMatrix`로 월드 좌표만 만들어 `ShadowVSOutput`으로 넘김. View/Projection은 곱하지 않음 |
| GS 본체 `DefaultShadowGeometryShader.gsh` | `[instance(CASCADE_COUNT)]` · `[maxvertexcount(3)]`. `InstanceID >= CascadeCount`이면 아무것도 출력하지 않고, 아니면 3정점을 `LightViewProj[InstanceID]`로 변환해 `ShadowGSOutput{Position, CascadeIndex = InstanceID}`로 출력 |
| GS Variant `DefaultShadowCascadeGS1 ~ 8` | `#define CASCADE_COUNT N` 뒤 본체를 include한 파일 8개. 인스턴스 수는 컴파일 시점에 고정돼야 해서 **Cascade 수별로 미리 컴파일**해 두고, 런타임에는 `DefaultShadowCascadeGS` + `CascadeCount` 이름으로 고름(`GeometryShader_ShadowCascadePrefix`). `Shadow Cascade 수 ≤ 8`은 `ShadowRenderData.hlsli`의 `MAX_CASCADE`와 C++의 `Cascade_MAX`가 같아야 성립 |
| 상수 버퍼 | VS `b0` = `FPShadowObjectConstBuffer`(`WorldMatrix`, 64B, 메시마다), GS `b0` = `FPShadowCascadeConstBuffer`(`LightViewProj[8]` + `CascadeCount` + Padding, 528B, Light마다) |
| `DrawShadowMeshRenderItem` | Position Vertex Buffer만 바인딩, 컬링은 메시의 `TwoSided`에 따르고, **Material · PS 없이** `DrawIndexed`. 그린 뒤 `ResetGeometryShader()` |
| 효과 | Draw Call이 `Cascade 수 × 캐스터`에서 `캐스터`로 줄고, Pass별 카운터(`CascadeShadowMapMeshRenderPass`)로 확인할 수 있음. 대신 삼각형 수가 많은 씬에서는 GS 복제 비용이 듦 |

#### 셰이더 — `CascadeShadow.hlsli`

| 항목 | 내용 |
|---|---|
| 리소스 | `Texture2DArray<float> CascadeShadowMap : register(t123)`, `SamplerComparisonState ShadowSampler : register(s13)`, `cbuffer CascadeShadowConstBuffer : register(b13)` — 모두 **PS 쪽 엔진 예약**([상수 버퍼](#상수-버퍼)) |
| `CalculateShadow(WorldPos, ViewDepth, ViewNormal)` | `CastShadow == 0` · `CascadeCount == 0`이면 `1`(그림자 없음). `ViewDepth`로 `CascadeFar[i]`를 넘지 않는 첫 Cascade를 고르고, `NdotL`로 Slope-Scaled Bias를 더해(최대 3배, Peter-Panning 방지) 샘플합니다. Cascade 끝의 `CascadeTransitionFraction` 구간에서는 다음 Cascade와 `lerp`, `DynamicShadowDistance` 이후는 `1`, 그 앞의 `ShadowDistanceFadeoutFraction` 구간은 서서히 `1`로 |
| `SampleCascadeShadow` | `mLightViewProj[i]`로 UV · 깊이를 구해 범위 밖이면 `1`. Bias를 `CascadeDepthRange`로 나눠 깊이에서 빼고, **3×3 PCF**(`SampleCmpLevelZero` 9탭 평균, 텍셀 크기는 `GetDimensions`로 조회) |
| Shadow Position Distortion | `CalculateShadow`에 넘길 `WorldPos`를 **샘플하기 전에 미리 밀어 주는** 함수들(Terracing · Self-Shadowing 완화용). `ShadowDistortionStrength`는 상수 버퍼가 아니라 **호출하는 셰이더 코드가 직접 값을 넘김**. ① `CalculateNormalDistortedShadowPosition(WorldPos, WorldNormal, Strength)` — `WorldPos + normalize(N) × Strength` ② `CalculateHeightMapDistortedShadowPosition(WorldPos, Height, WorldNormal, Strength)` — `N × (Height × Strength)`(`Height`는 호출부가 높이맵을 샘플한 0~1 값) ③ `CalculateFullDistortedShadowPosition(WorldPos, WorldNormal, Height, NormalStrength, HeightStrength)` — ①과 ②를 연달아 적용 |
| `CalculateHeightMapSelfShadow` | 높이맵 레이마칭 Self-Shadow. `(HeightMap, HeightMapSampler, UV, SurfaceHeight, LightDirectionWorld, UVPerWorldUnit, HeightScale, MaxDistance, StepCount)`로 표면에서 빛 쪽으로 `StepCount`번 걸으며 높이맵이 광선보다 높으면 `0`(그림자), 아니면 `1`. 빛이 수평선 아래(`LightDir.y <= 0.001`)이거나 `StepCount == 0`이면 `1`. UV를 `[0,1]`로 자르지 않고 Sampler 설정(Wrap)을 따름. **PROTO2의 물 셰이더는 ①만 활성화**하고 ② · ③ · Self-Shadow 호출은 주석으로 남겨 둠 |
| 호출 방법 | `CalculateLight(...)` 다음에 `float Shadow = CalculateShadow(mul(mInverseView, posv), posv.z, N.xyz);` → `DiffuseLit *= Shadow; SpecularLit *= Shadow;`(Ambient · Emissive는 그대로) |
| 적용된 셰이더 | 엔진 `DefaultPixelShader` · `DefaultPlanarReflectionPixelShader`(반사 색에 곱함, 이를 위해 `b0` cbuffer 선언 추가), Tri_World `BoxPixelShader` · `DwarfPixelShader` · `TerrainPixelShader` · `ToonLinkPixelShader` · `TreePixelShader` · `WindmillWingBody`. Bump 셰이더(Dwarf · ToonLink)도 노멀 맵이 아니라 **정점 노멀 `N`**으로 Bias를 계산 |
| 커스텀 PS | 그림자를 받으려면 `#include "CascadeShadow.hlsli"`와 위 호출을 직접 넣어야 합니다. PS의 `b13` · `t123` · `s13`은 Material용으로 쓰지 마세요. 리플렉션이 `CascadeShadowMap` · `ShadowSampler`를 Material 리소스로 잡아 빈 이름으로 먼저 덮어쓰지만, 엔진이 그 뒤에 다시 바인딩합니다 |

`RenderingData::CascadeShadowConstBuffer`(C++)는 HLSL의 `float` 배열이 원소마다 16바이트를 차지하는 규칙에 맞춰 `CascadeNear/Far/DepthRange`를 `FPVector4[8]`(x만 사용)로 두고, HLSL 쪽에는 `CascadeCount`가 C++와 같은 오프셋(896)에 오도록 `float3 PaddingCascadeDepthRangeAlign`을 넣었습니다. 한쪽을 고치면 다른 쪽도 함께 고쳐야 합니다(`MAX_CASCADE` = `Cascade_MAX` = 8).

#### Pass에서의 사용

| Pass | 동작 |
|---|---|
| `MeshRenderPass` | 카메라마다 `PlanarReflectionRenderPass` → `UpdateCascadeShadowMaps(CamItem)` → RT · 뷰포트 복원 → Sky → **`ShadowList`(그림자를 지는 Light) 하나마다** PlanarReflection Opaque → Opaque → … → **Decal**(View당 1회만, Masked 이후 Translucent 이전) → Translucent를 그림 → **Ocean**(`ShadowList`의 첫 번째 그림자만 사용) → Resolve → `ClearCascadeShadowMaps()`. `ShadowList`가 **비어 있으면**(그림자를 지는 Light가 하나도 없으면) 기본값(그림자 없음) 항목 1개를 채워 넣어 Opaque/Masked/Translucent/Decal이 정상적으로 그려지도록 보장합니다(아래 WARNING 참고) |
| `PlanarReflectionRenderPass` | 반사 카메라(`ReflectedCamera`, 반사 RT의 Aspect)로 `UpdateCascadeShadowMaps` → Sky 다음 메시 목록을 `ShadowList`마다 그림(`ShadowList`가 비면 `MeshRenderPass`와 동일하게 기본값 1개로 채움) → **Decal**(이 반사 View당 1회) → Translucent → Resolve → Clear. 반사 화면에도 그림자가 생김 |
| `SceneCaptureRenderPass` | 캡처마다 `UpdateCascadeShadowMaps(CaptureCamItem)`으로 **Shadow Map은 그리지만 반환값을 버리고**, `DrawSceneCaptureMeshItem`은 기본값(빈 상수 → `CastShadow = 0`)으로 그립니다. 그래서 **거울(`AMirror`) 등 SceneCapture 화면에는 그림자가 없습니다**(코드로 확인) |

> [!WARNING]
> **코드를 읽어 정리한 것이며 실행으로 확인하지는 않았습니다.** 다음은 현재 구조에서 생기는 동작입니다.
> - ~~그림자를 지는 Directional Light가 하나도 없으면 Opaque · Masked · Translucent 메시가 전혀 그려지지 않습니다.~~ → **해결됨.** [Screen Space Decal](#screen-space-decal) 작업과 함께 `MeshRenderPass` · `PlanarReflectionRenderPass`가 `UpdateCascadeShadowMaps`의 결과(`ShadowList`)가 비어 있으면 기본값(그림자 없음) 항목을 하나 채워 넣도록 고쳐져서, `ADirectionalLight`가 없는 레벨이나 `CastShadow`가 꺼진 Light만 있는 레벨에서도 Sky 외의 메시가 정상적으로 그려집니다.
> - **Light가 2개 이상이면 메시를 Light 수만큼 다시 그립니다.** Opaque는 `LESS_EQUAL` 깊이로 덮어써 **마지막 Light의 그림자만** 남고, Translucent는 여러 번 블렌딩돼 진해집니다. Light 블록(`b2`)은 매번 모든 Light를 비추므로 조명 자체는 바뀌지 않습니다.
> - **Shadow Map을 한 프레임에 여러 번 그립니다**: 카메라 · 평면 반사 항목 · SceneCapture(+ 그 캡처의 평면 반사)마다 **그림자 캐스터 전체를 Draw로 다시 그립니다**(Cascade는 GS가 복제하므로 Cascade 수만큼 곱해지지는 않음). Tri_World처럼 카메라 1 · 호수 반사 1 · 거울 캡처 1이면 Light 1개에 4번입니다.
> - 그림자 캐스터는 PS 없이 깊이만 쓰므로 **Masked 메시의 알파 테스트가 반영되지 않습니다**(잎사귀 등이 사각형 그림자로 나옴). Translucent 메시도 그림자를 드리웁니다.
> - `FPDirectionalLightComponent`의 소멸자는 비어 있어 **`FPCascadeShadowRenderProxyList` 등록을 해제하지 않고 Shadow Map도 남깁니다**([알려진 문제](#-알려진-문제--소멸-처리)). 목록이 `std::vector`라 Light를 더 만들면 이전 항목의 주소가 바뀔 수 있는 것도 다른 Render List와 같습니다.
> - `Renderer.h`의 `CalculateCascadeNearFar` 주석에는 *"현재는 호출하지 않음"*이 남아 있지만 실제로는 `UpdateCascadeShadowMaps`가 호출합니다.

### Bounds (AABB · BoxSphereBounds)

메시 · 컴포넌트 · 액터 · 월드의 경계 상자를 구하는 API가 생겼습니다. **아직 엔진 안에서 이 값을 쓰는 곳(절두체 컬링, CSM 범위 등)은 없습니다** — 필요할 때 게임 코드에서 `GetBounds()`를 불러 쓰는 단계입니다.

| 대상 | 동작 |
|---|---|
| FBX | `FPAssetManager::ConvertUfbxMesh`가 `Position_Vertices`의 최소 · 최대로 **`FPMeshData::BoundingBox`(`FPAABB`, 메시 로컬 공간)**를 계산 |
| `FPStaticMesh` | `GetStaticMesh`가 같은 이름의 `FPMeshData` AABB를 `SetBoundingBox(AABB)`로 넣고, `BoundsFromAABB`로 `Bounds`도 함께 만듦. `GetBoundingBox()` · `GetBounds()` |
| `FPSceneComponent` | `GetBounds()` = `UpdateBounds()` 후 반환. `UpdateBounds()`는 `CalculateBounds()`(로컬, 가상 함수)를 `Scale × Rotation × Location` 행렬로 `TransformBounds`. 기본 `CalculateBounds()`는 **원점 · 반지름 1 상자** |
| `FPStaticMeshComponent` | `CalculateBounds()`를 재정의해 `StaticMesh->GetBounds()` 사용 |
| `FPActor` | `GetBounds()` = RootComponent의 Bounds에 **모든 하위 SceneComponent**(`GetChildComponents()`, 새로 추가된 공개 함수)를 재귀로 `CombineBounds` |
| `FPWorld` | `GetBounds()` = `GameActorList`의 모든 액터 Bounds를 합침 |

> [!NOTE]
> 메시가 없는 컴포넌트(SpringArm · Camera · Light 등)도 기본 Bounds(반지름 1 상자)를 가지므로 `FPActor::GetBounds()`에 **그 위치의 1×2 크기 상자가 함께 합쳐집니다.** RootComponent가 없는 액터는 `Bounds`를 갱신하지 않아 0으로 초기화된 값(원점)을 돌려주고, `FPWorld::GetBounds()`는 액터가 없으면 갱신하지 않습니다. 모든 `GetBounds()`는 호출할 때마다 다시 계산하므로 매 프레임 많이 부르면 비용이 듭니다.

### Planar Reflection (평면 반사)

`FPPlanarReflectionComponent`(이전에는 `FPSceneCaptureComponent`만 상속한 빈 스텁)가 구현되어, 호수 같은 **평평한 면에 비치는 반사**를 만들 수 있습니다. 거울(SceneCapture)이 "다른 카메라로 찍은 장면"을 붙이는 것과 달리, 평면 반사는 **보는 카메라를 반사 평면에 대해 뒤집은 카메라**로 장면을 다시 그린 뒤 그 결과를 반사면에 투영합니다.

```mermaid
flowchart TD
    COMP["FPPlanarReflectionComponent<br/>Plane = PlaneFromPointNormal(위치, Forward)<br/>ReflectionMatrix = MatrixReflect(Plane)<br/>(Transform이 바뀔 때마다 갱신)"] --> LIST["FPPlanarReflectionRenderProxyList에 PlanarReflectionProxy 등록<br/>(포인터 등록 · 매 프레임 역참조)"]
    LIST --> CRL["Renderer::CreatePlanarReflectionList<br/>Active && CaptureThisFrame인 항목만 복사"]
    CRL --> PASS["PlanarReflectionRenderPass(CamItem)<br/>MeshRenderPass의 카메라마다 · SceneCapture의 캡처마다"]
    PASS --> CAM["반사 카메라 View = ReflectionMatrix × CamItem.View<br/>Projection._11 = _22 / (RT 가로 / RT 세로)"]
    CAM --> DRAW["반사 RT / DepthStencil에 Sky → Opaque → Masked → Translucent<br/>VS b13: Clip Plane 활성, 뒤집힌 와인딩은 RS_*_FCCW"]
    DRAW --> CACHE["PlanarReflectionCache[RT 이름] = { ReflectionMatrix, Plane, ReflectionWeight, FresnelBias }"]
    CACHE --> SURF["bUsePlanarForwardReflections Material 메시<br/>ReflectionViewProj = ReflectionMatrix × View × Proj → VS b13 → ReflectionClip → PS가 RT 샘플"]
```

#### 컴포넌트 `FPPlanarReflectionComponent`

| 항목 | 내용 |
|---|---|
| 상속 | `FPSceneCaptureComponent`(추상) — `RenderTarget` · `DepthStencil` 이름, `CaptureEveryFrame`, `CaptureThisFrame`, `HiddenActors`를 그대로 씀. `FPSceneCaptureComponent2D`와 달리 **`Fov` · `Aspect` · `View` · `Projection`이 없습니다**(보는 카메라의 것을 씀) |
| 기본 대상 | `RenderTarget = "DefaultPlanarReflectionRenderTarget"`, `DepthStencil = "DefaultPlanarReflectionDepthStencil"` — 엔진이 로드하는 **Built-In** 에셋(`ScaleX/Y = 1`, RGBA8 · `D24_S8_UINT`). 데모는 `SetRenderTarget` / `SetDepthStencil`로 고정 크기 에셋(`Lake_RenderTarget` 1024×1024)으로 바꿉니다 |
| 평면 | `Plane = PlaneFromPointNormal(GetComponentLocation(), GetForwardVector())` — **컴포넌트 위치를 지나고 Forward(`+Z`) 방향이 법선**인 평면. 법선이 향한 쪽이 "앞면"이며, `CalculateTransformBranch()`를 재정의해 **Transform이 바뀔 때마다** `Plane` · `ReflectionMatrix = MatrixReflect(Plane)`을 다시 계산 |
| 함수 | `SetActive` · `SetRenderTarget` · `SetDepthStencil` · `SetCaptureEveryFrame` · `CaptureScene` · `AddHiddenActor` / `RemoveHiddenAcotr`<sup>(오타, 실제 이름)</sup> / `EmptyHiddenActor` — `FPSceneCaptureComponent2D`와 같은 API |
| 등록 | `FPGameInstance`에 새 SubSystem `PlanarReflectionList`(`GetPlanarReflectionList()`)가 추가됨. 소멸자가 `UnregistRenderList` |
| 캡처 시점 | `CreatePlanarReflectionList()`가 `Active`이고 `CaptureThisFrame`인 항목만 복사하고 `CaptureThisFrame = CaptureEveryFrame`으로 되돌림 — SceneCapture와 같은 규칙 |

#### 렌더링 — `PlanarReflectionRenderPass(CamItem)`

| 단계 | 내용 |
|---|---|
| 호출 | ① `MeshRenderPass`의 **카메라마다 맨 앞**, ② `SceneCaptureRenderPass`의 **캡처마다 맨 앞**(캡처의 View/Projection을 `CameraItem`으로 바꿔 넘김 — 거울에 비친 호수도 반사가 맺힘). 목록이 비었으면 바로 return |
| 반사 카메라 | `View = ReflectionMatrix × CamItem.View`. Projection은 보는 카메라 것을 쓰되 **`_11 = _22 / (RT.SizeX / RT.SizeY)`로 화면비를 반사 RT 비율에 맞춤** |
| 출력 | 컴포넌트가 지정한 RT / DepthStencil에 `OMSetRenderTargets` → `ClearRenderTargetView(ClearColor)` → 뷰포트 = RT 전체 |
| 그리는 대상 | **`SkyBoxRenderList` · `OpaqueRenderList` · `MaskedRenderList` · `TranslucentRenderList`**(= 반사면이 아닌 일반 메시)를 이 순서로. `HiddenActors`에 이름이 있는 액터는 건너뜀(호수 자신은 `AddHiddenActor(this)`로 제외). **`PlanarReflection*RenderList`(반사면 자신)는 그리지 않습니다** |
| 깊이 State | Sky `DS_DEPTH_WRITE_OFF`, Opaque · Masked `DS_DEPTH_ON`, Translucent `DS_DEPTH_WRITE_OFF` — 일반 서브 패스와 동일 |
| Clip Plane | `RenderingData::ClipPlanarReflectionConstBuffer`를 **VS `b13`**에 올립니다(`GlobalClipPlane = Plane`, `ClipPlaneEnabled = 1`). 엔진 VS는 `o.ClipDistance = dot(mul(mWorld, pos), GlobalClipPlane)`로 **평면 뒤쪽(`< 0`) 정점을 하드웨어 클립**(`SV_ClipDistance0`) — 수면 아래 지오메트리가 반사에 섞이지 않게 함 |
| 와인딩 | 반사 행렬은 좌우(손잡이)를 뒤집어 삼각형 와인딩이 반대가 되므로, 일반 메시(Opaque · Masked · Translucent)는 `bFlipCull = true`로 **`RS_*_FCCW`**를 씁니다. `SkyBoxRenderList`는 `bFlipCull = false` (코드 기준) — [Rasterizer State](#rasterizer-state-json-에셋) |
| 마무리 | `ResolveRenderTarget` → 사용한 DepthStencil을 `ClearDepthStencilView`로 비움(여러 카메라 · 캡처가 같은 DS를 재사용해도 이전 깊이가 남지 않도록 — 현재 **미커밋** 변경) → VS `b13`을 `ClipPlaneEnabled = 0`으로 되돌리고 `BS_DEFAULT` 복원 |
| 캐시 | 그린 RT 이름 → `{ ReflectionMatrix, Plane, ReflectionWeight, FresnelBias }`을 `Renderer::PlanarReflectionCache`에 저장. 반사면 메시가 **자신의 텍스처 이름으로** 이 값을 찾습니다(`ReflectionWeight` · `FresnelBias`는 PBR 경로에서만 쓰임 — [PBR 연동](#pbr-연동--planarreflectionhlsli--reflectionweight)) |

#### 반사면 Material — `bUsePlanarForwardReflections`

| 항목 | 내용 |
|---|---|
| 분류 | Material JSON의 `"bUsePlanarForwardReflections": true` → `CreateMeshRenderList`가 `Details`에 따라 `PlanarReflection{Opaque,Masked,mTranslucent}RenderList`에 넣음 ([Mesh 서브 패스 — Planar Reflection 목록](#mesh-서브-패스--planar-reflection-목록)) |
| `ReflectionViewProj` | `ComputePlanarReflectionViewProj(Resources, CamItem, AssetManager, OutReflectionWeight, OutFresnelBias)`가 메시의 `Resources` 중 **`RenderTargetTexture2D` 타입이고 `PlanarReflectionCache`에 있는 이름**을 찾아 `ReflectionMatrix × CamItem.View × (화면비 보정 Projection)`과 캐시된 `ReflectionWeight` · `FresnelBias`를 함께 돌려주고, `DrawMeshRenderItem`이 VS `b13`(+ PBR 경로는 PS `b12`도)의 `ReflectionViewProj` · `ReflectionWeight` · `FresnelBias`에 올립니다. 해당 텍스처가 없으면 단위 행렬 · `ReflectionWeight = 0` · `FresnelBias = 0` |
| 셰이더 | `DefaultPlanarReflectionVertexShader`가 `o.ReflectionClip = mul(ReflectionViewProj, WorldPos)`를 TEXCOORD4로 넘기고, `DefaultPlanarReflectionPixelShader`가 `NDC = ReflectionClip.xy / ReflectionClip.w` → `UV = (NDC.x·0.5+0.5, 0.5−NDC.y·0.5)`로 **`ReflectionTex`(t0)를 샘플**합니다. `w` 나누기를 **픽셀마다** 해서 원근에 맞게 투영됩니다. 둘 다 `LoadEngineAssets()`가 엔진 셰이더로 로드 |
| 제약 | 반사면은 **반사 RT 이름을 Material `Textures[]`에 직접 적어야** 합니다(`"TextureType": "RenderTargetTexture2D"`). 같은 RT를 쓰는 평면 반사 컴포넌트가 둘이면 캐시에 마지막 값이 남습니다 |

```json
// Tri_World/Assets/Material/Lake/Lake_Material.json
{ "Material": { "Name": "Lake_Material",
    "VertexShader": "DefaultPlanarReflectionVertexShader", "PixelShader": "DefaultPlanarReflectionPixelShader",
    "TwoSided": false, "BlendState": "BS_ADD", "Details": "Opaque", "bIsSky": false,
    "bUsePlanarForwardReflections": true, "Parameters": [],
    "Textures": [ { "Type": "PS", "Parameter": "ReflectionTex", "Asset": "Lake_RenderTarget", "TextureType": "RenderTargetTexture2D" } ],
    "Samplers": [ { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Bi_Linear_Sampler_CLAMP" } ] } }
```

#### Clip Plane과 커스텀 셰이더

| 항목 | 내용 |
|---|---|
| 상수 버퍼 | VS `b13` — `float4 GlobalClipPlane; uint ClipPlaneEnabled; float3 Padding; matrix ReflectionViewProj;`. 평면 반사 Pass가 아닐 때도 **엔진이 매 그리기마다 `ClipPlaneEnabled = 0`으로 올립니다**(Mesh · SceneCapture · Gizmo · Normal · Quad2D · PostProcess) |
| 엔진 VS | `DefaultVertexShader` · `DefaultGizmoVertexShader` · `NormalDebugVertexShader` · `DefaultSkyBoxQuadVertexShader`(항상 `1.0`, 클립 안 함) · `DefaultQuad2DVertexShader`가 `cbuffer ClipPlanarReflectionConstantBuffer : register(b13)`과 `float ClipDistance : SV_ClipDistance0` 출력을 가짐. Tri_World의 `TerrainVertexShader`도 같은 코드를 추가함 |
| 커스텀 VS | **직접 만든 VS가 이 cbuffer와 `SV_ClipDistance0`을 갖지 않으면 평면 반사 중에도 클립되지 않아**, 수면 아래 메시가 반사에 그대로 보입니다. VS `b13`은 엔진 예약이라 Material cbuffer로 쓰면 안 됩니다 |

#### PBR 연동 — `PlanarReflection.hlsli` · `ReflectionWeight`

위의 `DefaultPlanarReflectionVertexShader`/`PixelShader` 경로(Tri_World `ALake`)와 **별개로**, [PBR](#pbr-metallic--roughness) 셰이더가 쓰는 두 번째 Planar Reflection 경로가 추가됐습니다. IBL(Specular)과 평면 반사 중 **어느 쪽을 얼마나 쓸지 가중치로 섞을 수 있는** 경로이며, DEMO_WATER의 `AOcean`이 이 경로를 씁니다.

| 항목 | 내용 |
|---|---|
| 가중치 | `FPPlanarReflectionComponent::ReflectionWeight`(기본 `1.0`, `SetReflectionWeight` / `GetReflectionWeight`) — **Material이 아니라 반사 컴포넌트가 값을 공급**. `PlanarReflectionProxy::ReflectionWeight` → `RenderingData::PlanarReflectionCacheData::ReflectionWeight`(`Renderer::PlanarReflectionCache`에 RT 이름별로 캐시)까지 그대로 전달됨 |
| Fresnel 보정 | `FPPlanarReflectionComponent::FresnelBias`(기본 `0.0`, `SetFresnelBias` / `GetFresnelBias`) — `ReflectionWeight`와 **같은 경로**로 전달됨: `PlanarReflectionProxy::FresnelBias`(컴포넌트 값을 가리키는 포인터) → `RenderingData::PlanarReflectionCacheData::FresnelBias` → `PlanarReflectionCache` → `ClipPlanarReflectionConstBuffer::FresnelBias`(PS `b12`) |
| 조회 | `Renderer::ComputePlanarReflectionViewProj`가 이제 `RenderItem.Resources` 대신 **`const std::vector<FPReflectionResourceInfo>&`를 직접 받고**, `ReflectionViewProj`와 함께 `out float& OutReflectionWeight` · `out float& OutFresnelBias`도 캐시에서 찾아 돌려줌 |
| 전달 | `DrawMeshRenderItem` · `DrawSceneCaptureMeshItem`이 `ClipPlanarReflectionConstBuffer`(`ReflectionViewProj` + `ReflectionWeight` + `FresnelBias`)를 VS `b13`에 올린 **뒤, 같은 값을 PS `b12`에도 그대로 복사**(PS는 CSM이 이미 `b13`을 쓰므로 `b12`로 옮김). 평면 반사를 안 쓰는 메시는 호출부가 `ReflectionWeight = 0.0f` · `FresnelBias = 0.0f`를 그대로 넘김 |
| HLSL | `PlanarReflection.hlsli`(PBR의 F0 · 월드 노멀 계산을 공유하는 `PBRMaterialData.hlsli`를 include) — 고정 슬롯 `PlanarReflectionTex`(`t122`) · `PlanarReflectionSampler`(`s12`)로 반사 RT를 선언하고, `CalculatePlanarReflectionColor(ReflectionClip, WorldNormal, WorldViewDir, F0, FresnelBias)`가 `w`로 나눈 UV로 RT를 샘플한 뒤 `saturate(F0 + (F90 − F0) · pow(saturate(1 − NdotV), 5) + FresnelBias)`만큼 Fresnel을 곱해 돌려줌(`FresnelBias = 0`이면 기존과 동일). F0은 `CalculatePBRWorldData`가 계산한 값을 **인자로 받으며** `CalculatePlanarReflectionF0`는 삭제됨 |
| 합성 | `PlanarReflection.hlsli::CalculatePBRPlanarReflection`이(`CalculateMaterialSurfaceData` · `CalculatePBRWorldData`로 구한 F0 · 월드 노멀 · 뷰 방향을 넘겨) 위 함수를 호출하고, PBR 픽셀 셰이더가 `lerp(CalculatePBRIBL(...), CalculatePBRPlanarReflection(...), saturate(ReflectionWeight))`로 **직접** 섞음(엔진이 자동으로 섞지 않음) — `ReflectionWeight = 0`이면 IBL만, `1`이면 평면 반사로 완전히 대체 |
| Material 쪽 설정 | `PlanarReflectionTex`를 가리킬 RT도 **Material JSON의 `Textures[]`에 `"TextureType": "RenderTargetTexture2D"`로 직접 적어야** 함(위 Tri_World 경로의 `ReflectionTex`와 같은 방식, 슬롯 번호만 `t122`로 고정) — `bUsePlanarForwardReflections: true`로 같은 `PlanarReflection*RenderList` 분류를 그대로 공유 |
| 데모 | [DEMO_WATER](#-demo-프로젝트--demo_water)의 `AOcean` — `BumpWaterMaterial`에 `PlanarReflectionTex: "Ocean_RenderTarget"` 텍스처와 `bUsePlanarForwardReflections: true`를 추가하고, `AOcean`이 만든 `FPPlanarReflectionComponent`(기본 `ReflectionWeight = 1.0` · `FresnelBias = 0.0`, 코드에서 따로 바꾸지 않음. [PROTO2](#-demo-프로젝트--proto2)의 `AOcean`은 `SetReflectionWeight(0.8)` · `SetFresnelBias(0.0f)`로 값을 직접 지정)로 반사 RT를 캡처 |

> [!NOTE]
> 두 Planar Reflection 경로는 **완전히 분리**되어 있습니다 — `DefaultPlanarReflectionPixelShader`(Tri_World `ALake`)는 `ReflectionWeight`를 전혀 읽지 않고 반사 RT를 그대로 출력하며, PBR 경로(`PlanarReflection.hlsli`)는 Fresnel을 곱하고 IBL과 가중 평균합니다. 같은 씬에 두 방식의 반사면이 있어도 서로 영향을 주지 않습니다.

#### 데모 — Tri_World `ALake`

| 구성 | 내용 |
|---|---|
| 액터 | `ALake` — `Plane_StaticMesh` + `AssetManager->MakeMaterial("Lake_Material")`로 만든 Material을 `SetMaterial` 한 `FPStaticMeshComponent`, 그리고 `FPPlanarReflectionComponent`(`SetRelativeRotation({ -90, 0, 0 })`로 평면 법선을 수면 방향에 맞춤 — 코드 주석 기준). `SetRenderTarget("Lake_RenderTarget")` · `SetDepthStencil("Lake_DepthStencil")` · `AddHiddenActor(this)` |
| 레벨 | `TriWorld.json`에 `"class": "ALake"` (`Lake_1`, 위치 `(0, 0, 20)`, 크기 `20`) 1개 추가 → 액터 319개 |
| 에셋 | `Lake_RenderTarget.json`(1024×1024 RGBA8, `MSAA: 1`) · `Lake_DepthStencil.json`(1024×1024 `D24_S8_UINT`, `ShaderResource: true`, `MSAA: 1`) · `Material/Lake/Lake_Material.json`. `GameProjectLoader`가 `LoadRenderTargetTexture2D` · `LoadDepthStencil` · `LoadMaterial`로 로드하고 `ClassRegistry->Register<ALake>("ALake")` |
| 안 쓰는 셰이더 | `LakePixelShader`(`Shader/LakePixelShader.json`, `ShaderResource/LakePixelShader.psh`)도 로드되지만 **`Lake_Material`은 엔진의 `DefaultPlanarReflection*` 셰이더를 쓰므로 사용되지 않습니다.** 이 PS가 기대하는 PS `b5`의 `ReflectionViewProjection`은 엔진이 채우지 않습니다(엔진은 VS `b13`에만 올림) — 코드를 읽어 확인한 내용 |

> [!WARNING]
> - 이 절은 코드와 에셋을 읽어 정리한 것이며 **호수가 화면에 올바르게 반사되는지는 실행해서 확인하지 못했습니다.**
> - 평면 반사는 **카메라 · 캡처마다 씬을 한 번 더 그리므로** 비용이 큽니다. 반사면이 여러 개이거나 카메라 · SceneCapture가 여럿이면 곱으로 늘어납니다.
> - 반사 안에는 **다른 반사면이 나타나지 않습니다**(`PlanarReflection*RenderList`는 그리지 않음). Pre-Pass · PostProcess도 반사 RT에는 적용되지 않습니다.
> - `Plane`의 앞면(법선 쪽) 반대편이 클립되므로, 컴포넌트 회전으로 **Forward가 수면 위쪽을 향하도록** 맞춰야 합니다.

### Screen Space Decal

기존 Mesh의 정점 · UV를 전혀 건드리지 않고, **화면에 이미 그려진 Scene Depth를 역산**해서 표면 위에 텍스처를 "투영"하는 Decal(탄흔, 발자국, 균열 등) 기능입니다. 전용 공용 Cube 하나(`DecalCube_Mesh`, Local `-0.5 ~ 0.5`)의 Transform이 곧 투영 Box이고, 실제 표면 색은 Pixel Shader가 Depth Buffer에서 되살린 World Position으로 계산합니다.

```mermaid
flowchart TD
    C["FPDecalComponent<br/>DecalSize(Local X=Width,Y=Height,Z=투영 방향) · Material · LifeTime/Fade"] --> P["FPDecalRenderProxyList<br/>FPDecalRenderProxy (포인터 묶음)"]
    P --> L["Renderer::CreateDecalRenderList<br/>매 프레임 값 복사 + Light(b2)·SkyLight(b1) 상수까지 미리 구성"]
    L --> R["Renderer::DecalRenderPass<br/>MeshRenderPass/PlanarReflectionRenderPass: Masked 이후 Translucent 이전, 카메라(반사 View)당 1회"]
    R --> RS["(MSAA면) ResolveDecalSceneDepth<br/>Texture2DMS Sample 0 → 1-Sample R32F RT"]
    RS --> VS["DefaultDecalVertexShader<br/>공용 Cube Position만 WVP 투영 (Near Plane 밀어내기로 Clipping 방지)"]
    VS --> PS["DefaultDecalPixelShader<br/>Scene Depth → View/World Position → Decal Local Position 역산"]
    PS --> CLIP["clip(0.5 - abs(LocalPos))<br/>공용 Cube Volume 밖 Pixel 제거"]
    CLIP --> SHADE["PBR(CalculatePBR + CalculatePBRIBL)로 라이팅<br/>Opacity × DecalColor.a × AngleFade로 Alpha Blend"]
```

#### 컴포넌트 · 리스트

| 항목 | 내용 |
|---|---|
| `FPDecalComponent`(`FPSceneComponent` 상속) | `Material` · `DecalSize`(Local X=Width, Y=Height, Z=투영 Depth) · `DecalColor` · `LifeTime`(`< 0` 영구, `= 0` 즉시 만료, `> 0`초 뒤 제거) · `FadeInDuration` / `FadeOutDuration` · `Opacity` · `SetProjectionAngleFade(Min, Max)`(투영 방향과 거의 평행한 Grazing 면에서 Opacity를 서서히 0으로 — `Min >= Max`면 비활성). `FPPrimitiveComponent`가 아니라 **직접 Mesh Resource를 갖지 않음**(공용 Cube 재사용) |
| `Tick()` | `ElapsedTime` 누적 → `FinalOpacity = CalculateOpacity()`(FadeIn/FadeOut 중 더 작은 쪽) 갱신 → `LifeTime`을 넘기면 `RequestDestroy()` 자동 호출 |
| `RequestDestroy()` | **이 컴포넌트 전용 안전한 자기 소멸 패턴**: `SetActive(false)` → `FPDecalRenderProxyList::UnregistRenderList`로 즉시 렌더 등록 해제 → `DetachFromComponent()`(부모의 `ChildComponent`에서 먼저 제거) → `Owner->ClearRootComponent(this)`(자신이 Root였다면 Actor의 dangling 참조 정리) → `delete this`. 호출 뒤에는 이 컴포넌트의 어떤 멤버에도 접근하면 안 됨 |
| `FPDecalRenderProxyList` *(신규 SubSystem)* | `GetDecalRenderList()`. 다른 Render List와 같은 `std::vector<std::unique_ptr<FPDecalRenderProxy>>` 패턴 |
| `FPADecalActor`(`FPActor` 상속, 신규) | `SpawnDecalAtLocation` 전용의 빈 Actor. 생성된 `FPDecalComponent`를 자신의 RootComponent로 삼아 수명을 같이하며, `Tick()`에서 `GetRootComponent() == nullptr`(Decal이 `RequestDestroy()`로 스스로 소멸)이면 `World->DestroyActor(this)`로 자기 자신도 정리 |
| `FPGameplayStatics::SpawnDecalAtLocation(World, Material, DecalSize, Location, Rotation, LifeTime, FadeIn, FadeOut, Opacity)` *(신규)* | 한 번 쓰고 버리는 Decal(탄흔 등)을 만드는 헬퍼. `FPADecalActor` + `FPDecalComponent`를 만들어 `World`의 `GameActorList`에 등록하므로, 다른 Actor와 동일하게 `DestroyActor`로 관리됨 — 수명이 다하면 Decal도 Actor도 스스로 정리되는 **엔진에서 처음으로 완결된 런타임 생성·소멸 사이클**([알려진 문제](#-알려진-문제--소멸-처리) 참고) |

#### Pixel Shader — Depth에서 World Position 복원 (`Decal.hlsli`)

| 함수 | 내용 |
|---|---|
| `ReconstructViewPosition(ScreenPos, Depth, Viewport, mInverseProj)` | 화면 Pixel 좌표를 Viewport로 UV화 → NDC(`y` 반전) → `mInverseProj`로 View Position 복원, `w`로 나눔 |
| `ReconstructWorldPosition(ViewPosition, mInverseView)` | `mInverseView`를 곱해 World Position으로 변환 |
| `CalculateDecalLocalPosition(WorldPosition, mInverseWorld)` | World Position을 Decal의 Local Position(공용 Cube 기준 `-0.5~0.5`)으로 변환. `mInverseWorld`에 `DecalSize`와 컴포넌트 Scale이 모두 반영돼 있어야 함 |
| `CalculateDecalUV(LocalPosition)` | Local X/Y(`+0.5` 이동, V는 반전)를 Decal UV로 |
| `ReconstructGeometryNormal(ViewPosition)` | **`ddx`/`ddy`(Screen Space Derivative)**로 실제 표면의 View Space Normal을 구함 — 분기(`discard`/`clip`) **이전에** 호출해야 함(비균일 분기 뒤에서는 `ddx`/`ddy`가 정의되지 않음) |
| `CalculateDecalTangentBasis(GeometryNormalVS, mWV)` | Decal Local X축을 View Space로 투영해 `GeometryNormalVS`에 직교화(Gram-Schmidt)한 Tangent + Local -Y축 기준 Handedness를 구해, `PBR.hlsli`가 기대하는 `T`(Tangent+Handedness) 형식으로 반환 |
| `CalculateProjectionAngleFade(GeometryNormalVS, mWV, MinFacing, MaxFacing)` | 투영 방향(Local `+Z`)과 표면 Normal의 각도(`Facing`, 정면 `1` · Grazing `0`)를 `smoothstep(Min, Max)`으로 Fade. `Min >= Max`면 항상 `1` |

`DefaultDecalPixelShader`는 `Decal.hlsli` + `PBR.hlsli` + `IBL.hlsli` + `CascadeShadow.hlsli`를 그대로 재사용해(Decal 전용 BRDF를 새로 만들지 않음) `CalculatePBR`(직접광) · `CalculatePBRIBL`(간접광)을 호출하고, `BaseColorTexture`(`t0`) 샘플 결과만 `PBRSurfaceData.BaseColor`에 넣습니다(Metallic/Roughness/AO/Emissive는 중립값 고정, Normal Map 없음 — `CalculateDecalTangentBasis`가 만든 `T`와 `GeometryNormalVS`만 사용). **Planar Reflection은 계산하지 않습니다.**

#### MSAA 대응 — `ResolveDecalSceneDepth`

| 항목 | 내용 |
|---|---|
| 문제 | `DefaultDecalPixelShader`는 Scene Depth를 항상 `Texture2D`로 읽는데, MSAA가 켜진 프로젝트의 백버퍼 DepthStencil SRV는 `Texture2DMS`라 **Resource Dimension이 맞지 않아** Decal이 Mesh 삼각형 경계를 따라 잘리거나 카메라에 따라 흔들려 보임 |
| 해결 | Decal을 그리기 **직전**(MSAA > 1일 때만) `DecalSceneDepthResolvePixelShader`로 `Texture2DMS`의 Sample 0번만 뽑아 1-Sample `R32F` Built-In RenderTarget(`DecalSceneDepthResolve-RT-BuiltIn`, 최초 1회만 생성 후 재사용)에 옮겨 담고, Decal PS는 그 결과만 `Texture2D`로 읽음 |
| 호출 | `MeshRenderPass`가 `GetMSAA() > 1`일 때만 `DecalRenderPass` 직전에 `ResolveDecalSceneDepth()`를 호출. 이 과정에서 바뀐 RT/뷰포트는 `DecalRenderPass`가 시작하자마자 자신의 값으로 다시 Set하므로 별도 복원이 필요 없음 |

#### 엔진 리소스 (`LoadEngineAssets()`가 로드)

| 종류 | 이름 | 내용 |
|---|---|---|
| Built-In StaticMesh | `DecalCube_Mesh` | 정점 범위 `-0.5~0.5`인 공용 Cube (CCW-From-Outside Winding) |
| VS/PS | `DefaultDecalVertexShader` / `DefaultDecalPixelShader` | 위 참고 |
| PS | `DecalSceneDepthResolvePixelShader` | VS는 `DefaultQuad2DVertexShader` 재사용 |
| Material | `DefaultDecalMaterial` | `BaseColorTexture = Default_Texture512`(흰색), `TwoSided: false` |
| RasterizerState | `RS_DECAL_CULLFRONT`(+ `_FCCW`) | `CullMode: FRONT`, **`DepthClipEnable: false`**(카메라가 Box 안에 들어가도 Near Plane에 잘려 사라지지 않도록) |
| BlendState | `BS_DECAL_ALPHA` | Straight Alpha(`SRC_ALPHA`/`INV_SRC_ALPHA`), Material의 `BlendState` 설정과 무관하게 항상 이 값 사용 |

#### 사용 방법

```cpp
// 지속되는 Decal: 컴포넌트로 직접 부착 (TEST_DECAL의 ADecal 예)
DecalComponent = new FPDecalComponent(this);
DecalComponent->SetupAttachment(RootComponent);
DecalComponent->SetMaterial(AssetManager->MakeMaterial("TestDecalMaterial"));
DecalComponent->SetDecalSize({ 60.0f, 60.0f, 80.0f });   // Local X=Width, Y=Height, Z=투영 Depth
DecalComponent->SetOpacity(1.0f);
DecalComponent->SetProjectionAngleFade(0.5f, 0.9f);      // Grazing 면에서 Fade 아웃
DecalComponent->SetActive(true);

// 한 번 쓰고 버리는 Decal(탄흔 등): Actor 없이 바로 스폰
FPGameplayStatics::SpawnDecalAtLocation(World, Material, DecalSize, Location, Rotation,
                                        /*LifeTime*/5.0f, /*FadeIn*/0.1f, /*FadeOut*/1.0f, /*Opacity*/1.0f);
```

> [!NOTE]
> - Decal Local 좌표계는 **+X가 Width(U 증가), +Y가 Height(V는 반전되어 사용), +Z가 투영 진행 방향**입니다. 바닥에 투영하려면 컴포넌트를 Pitch 90°만큼 돌려 Local `+Z`가 월드 `-Y`(아래)를 향하게 해야 합니다.
> - **카메라가 Decal Box 가까이 가거나 내부로 들어가도 사라지지 않도록** 두 가지를 함께 씁니다 — VS가 View Space Z를 `0.01` 이상으로 밀어 Near Plane Clipping을 막고, Rasterizer는 `DepthClipEnable: false` + `CullMode: FRONT`로 Box 뒷면을 그려 카메라가 내부에 있어도 Pixel Shader가 실행되게 합니다. 실제로 보이는 범위는 Pixel Shader의 `clip()`이 결정하므로 화면 결과 자체는 바뀌지 않습니다.
> - Decal은 **View(카메라/반사 View)당 1회만** 그려지며 Shadow List를 반복하지 않습니다(Ocean과 같은 방식으로 Shadow List의 **첫 번째 항목만** 사용) — Directional Light가 여러 개여도 Decal의 그림자 계산은 그중 하나만 반영됩니다.
> - `SceneDepth`는 항상 `t122`에 바인딩되므로 커스텀 PS가 이 슬롯을 Material 리소스로 쓰면 안 됩니다. `FPDecalConstantBuffer`(PS `b11`)도 Decal 전용 예약 슬롯입니다.
> - Decal은 Scene Depth가 이미 기록된 뒤에 그려야 하므로(Opaque/Masked 다음, Translucent 이전) **Translucent 메시 위에는 투영되지 않습니다.**

### UI 렌더링 (`Renderer::UIRenderPass`)

> 이 절은 SpriteFont 텍스트용 기존 Pass입니다. Anchor 레이아웃을 가진 새 Widget UI는 [UI 시스템 (Widget)](#ui-시스템-widget)을 보세요.

`UIRenderPass`는 시작할 때 백버퍼 RTV/DSV와 **전체 화면 뷰포트**(백버퍼 DepthStencil 크기)를 지정하고, `UIRenderList`의 텍스트마다 `SpriteBatch::Begin()` → `SpriteFont::DrawString()` → `End()` 순으로 출력합니다. 상수 버퍼는 사용하지 않습니다.

### UI 시스템 (Widget)

기존 `UIRenderPass`(SpriteFont 텍스트)와 **별개로**, Anchor 레이아웃을 가진 Widget 트리 UI가 추가됐습니다. 계층은 `FPVisual` → `FPWidget` → `FPPanelWidget` → `FPCanvasPanel`이고, 말단 Widget은 `FPImage` · `FPTextBlock`입니다.

| 클래스 | 역할 |
|---|---|
| `FPWidget` | 모든 Widget의 베이스. `Parent`, `RenderTransform`(`FPWidgetTransform` — Pivot · Scale · Angle 등), `bVisible`, `RenderOpacity`, `Material`, 레이아웃 결과(`DesiredSize` · `LayoutPosition` · `LayoutSize`). `CreateRenderData()`는 순수 가상 |
| `FPPanelWidget` | 자식을 가지는 Widget의 베이스 |
| `FPCanvasPanel` | Anchor 기반 레이아웃 Canvas. 자식마다 **`FPCanvasPanelSlot`**(Anchor · Position · Size · Alignment · ZOrder)을 가짐. **Root**(`RegisterAsRootCanvas()`)이면 화면에, 아니면 부모 Canvas 안에 그려짐 |
| `FPImage` | 텍스처(`SetTextureName`) · `SetTintColor` · `SetOpacity`로 그리는 사각형. 텍스처를 지정하지 않으면 `Default_Texture512` |
| `FPTextBlock` | `SetText` · `SetColor` · `SetFontScale`. SpriteFont로 출력되며 같은 Canvas의 Image를 **모두 그린 뒤** 그려짐 |
| `FPWidgetComponent` | Widget 트리를 **World Space Quad**로 표시하는 컴포넌트(`FPMeshComponent` 상속). `SetWidget(Root Canvas)` · `SetDrawSize`(Canvas RT 해상도, 기본 512×512) · `SetWidgetSize`(월드 크기, 기본 1×1) · `SetPivot`(기본 0.5, 0.5) |

**Slot 레이아웃 규칙** (`FPCanvasPanel::ArrangeChildren`, 단위는 Canvas 픽셀)

| 조건 | 위치 | 크기 |
|---|---|---|
| `AnchorMin == AnchorMax` (고정) | `Anchor × CanvasSize + Position − Alignment × Size` | `Size` |
| `AnchorMin != AnchorMax` (Stretch) | `AnchorMin × CanvasSize + Position` | `(AnchorMax − AnchorMin) × CanvasSize − Position − Size` (즉 `Position`이 좌/상 여백, `Size`가 우/하 여백) |

같은 `ZOrder`는 등록 순서를 유지하는 Stable Sort로 정렬되고, 값이 클수록 위에 그려집니다. 하위 Canvas의 `CanvasSize`는 부모의 Layout 결과(`LayoutSize`)로 갱신됩니다.

```cpp
// Games/Release_Game/DEMO_UI/AUIHud.cpp 발췌
RootCanvas = new FPCanvasPanel();
RootCanvas->RegisterAsRootCanvas();   // CanvasSize를 안 정하면 화면 해상도로 채워짐

FPImage* Bg = new FPImage();
Bg->SetTintColor(FPVector4{ 0.05f, 0.08f, 0.15f, 0.75f });
Panel->AddChild(Bg);
if (FPCanvasPanelSlot* Slot = Panel->GetSlot(Bg))
{
    Slot->AnchorMin = { 0.0f, 0.0f };
    Slot->AnchorMax = { 1.0f, 1.0f };   // 전체 Stretch
    Slot->ZOrder = 0;
}
```

> Panel/Canvas는 **자식의 소유권을 갖지 않습니다.** `new`한 쪽(보통 Actor의 소멸자)에서 `delete`해야 하며, Root Canvas의 소멸자가 `UnregisterAsRootCanvas()`를 호출합니다.

**렌더링 흐름**

```mermaid
flowchart TD
    A["FPCanvasPanel::ArrangeChildren<br/>Slot 규칙으로 LayoutPosition · LayoutSize 계산"] --> B["CreateRenderData<br/>Canvas RT(Canvas_RT_&lt;this&gt;, RGBA8) 확보 + WidgetDrawItem · WidgetTextDrawItem 생성"]
    B --> C["RenderCanvasToRenderTarget<br/>중첩 Canvas의 RT를 먼저 그림 → Image(Quad2D, DrawWidgetItem) → TextBlock(SpriteFont) → ResolveRenderTarget"]
    C --> D{"Root 종류"}
    D -->|"Screen Space"| E["CompositeCanvasToBackBuffer<br/>BS_PREMULT_ALPHA · DS_DEPTH_OFF로 백버퍼에 합성"]
    D -->|"World Space"| F["DrawWidgetComponentItem<br/>Canvas RT를 TexDiff로 쓰는 Quad를 월드 행렬로 그림"]
```

| 항목 | 내용 |
|---|---|
| Canvas RenderTarget | `CanvasSize`가 **바뀔 때만** 다시 만듭니다(`LastCreatedRTSize`). 포맷은 항상 `RGBA8`, `ClearColor` 기본 `(0, 0, 0, 0)` |
| Resolve | RenderTarget에 그린 뒤 `ResolveRenderTarget`으로 ShaderResourceView가 읽는 텍스처에 복사합니다. 이 복사가 없으면 `MSAA == 1`인 Canvas RT도 합성 때 빈 텍스처를 샘플링합니다 |
| 알파 | Canvas RT에는 알파가 곱해진(**Premultiplied**) 색이 쌓이고, 합성은 `BS_PREMULT_ALPHA`(`Assets/BlendState/BS_PREMULT_ALPHA.json`)로 합니다. 투명 영역이 뒤쪽 화면을 가리지 않습니다 |
| 중첩 Canvas | 부모 Canvas 안에서 자기 RT를 샘플링하는 Quad(`DefaultUICanvasMaterial`)로 그려지므로, Canvas 전체에 `RenderOpacity`를 걸어 **한꺼번에 Fade**할 수 있습니다 |
| Material | `FPImage` → `DefaultUIImageMaterial`(`DefaultUIImagePixelShader`), `FPCanvasPanel`(중첩) → `DefaultUICanvasMaterial`, `FPWidgetComponent` → `DefaultWidgetComponentMaterial`. 모두 VS `DefaultQuad2DVertexShader`, 상수 버퍼 `UIConstantBuffer { TintColor, Opacity }`, `TexDiff` · `Smpler`(`Filter_Tri_Linear_Sampler_CLAMP`), TwoSided · Opaque · `BS_PREMULT_ALPHA`. `SetMaterial`로 직접 지정하면 그 Material이 우선하고, 없으면 지연 생성해 소멸 시 해제합니다 |
| World Space | `FPWidgetComponent`는 `FPWidgetComponentRenderProxyList`에만 등록됩니다. 카메라마다 `SceneRenderTarget` + 백버퍼 DepthStencil에 `DS_DEPTH_ON`으로 그리므로 월드의 메시와 깊이 테스트됩니다 |

> [!NOTE]
> 위 내용은 소스를 읽고 정리한 것이며 실행으로 확인하지는 못했습니다.
> - Root Canvas의 `CanvasSize`를 지정하지 않으면 등록 시점의 화면 해상도입니다. 창 크기가 바뀐 뒤의 갱신은 확인하지 못했습니다.
> - Screen Space UI는 `NormalRenderPass` **뒤**, 기존 `UIRenderPass`(텍스트) **앞**에 백버퍼로 직접 합성되므로 Letterbox를 거치지 않고 전체 화면 기준입니다.

### 리사이즈 (`Renderer::ResizeRenderTarget`)

`WM_SIZE` → `OMResetRenderTargets` → 백버퍼 RTV · DepthStencil 해제(`ResetRTVandDepthObj`) → `DisplayModeSize` → `ResizeSwapChainBuffer` → `GameProjectSetting->SyncGameSettingData()`(새 창 크기를 `GameSettingData`에 반영) → `CreateBackBufferRenderTarget` → **`AssetManager->ResizeBuiltInRenderTargetAndDepthStencil()`**(모든 Built-In RenderTarget · DepthStencil을 새 크기 × `Scale` · 현재 MSAA로 재생성, `BackBufferDepthStencil` 포함) → 백버퍼 RTV/DSV 재바인딩. 일반(비 Built-In) RenderTarget · DepthStencil은 크기가 고정이라 다시 만들지 않습니다

### 셰이더와 Material

| 항목 | 내용 |
|---|---|
| 입력 레이아웃 | 속성마다 **별도 슬롯, 오프셋 0** — `POSITION`(float3, 슬롯 0), `NORMAL`(float3, 슬롯 1), `COLOR`(float4, 슬롯 2), `TEXCOORD`(float2, 슬롯 3), `TANGENT`(float4, 슬롯 4 — [Tangent 생성](#tangent-생성-fpassetmanagergeneratetangents) 참고). Mesh · Gizmo VS가 이 Input Layout을 공유해 Gizmo VS도 `TANGENT` 입력을 받아야 함. Normal Line 셰이더는 별도 Input Layout(`POSITION`(0) · `NORMAL`(1)만, **Per-Instance**로 읽음)을 씀 |
| 기본 Mesh 셰이더 | `DefaultVertexShader.vso` — WVP 변환 + 노멀 · Tangent를 View 공간으로 옮겨 PS로 전달(`b0` Object). 라이팅 계산 자체는 **픽셀 단위**로 `DefaultPixelShader.pso`가 `PixelLight.hlsli::CalculateLight`로 수행(`b2` Light 블록, `b3` Material), 결과에 보간된 정점 색 · **텍스처(`t0` / `s0`)를 곱해** 출력 ([Per-Pixel Light](#per-pixel-light--normal-line) 참고) |
| 기본 Gizmo 셰이더 | `DefaultGizmoVertexShader.vso` / `DefaultGizmoPixelShader.pso` — WVP 변환 후 정점 색 출력 (`b0`만 사용, 라이트 없음). Position · Color 스트림만 바인딩. `FPGizmoGridComponent` · `FPGizmoAxisComponent`가 사용 |
| Normal Line 셰이더 | `NormalDebugVertexShader.vso` / `NormalDebugPixelShader.pso` — [Per-Pixel Light · Normal Line](#per-pixel-light--normal-line) 참고. 전용 Input Layout을 쓰므로 `LoadNormalDebugVertexShader()`로 로드 |
| 셰이더 로드 | 셰이더 JSON(`LoadVertexShader("X.json", owner)` / `LoadPixelShader`)로 등록 ([셰이더 JSON](#셰이더-json)). 컴파일된 `.vso` / `.pso`는 `AllAssetDataCreate()`가 로드 |
| `FPMaterialInterface` | `SetParameter / GetParameter`(`float` · `FPVector2/3/4` · `std::vector<float>`), `SetParameterElement / GetParameterElement`(배열 요소), `SetNamedTexture / SetNamedSampler`, `SetTwoSided / GetTwoSided`, `SetBlendState / GetBlendState`, `SetDetail / GetDetail`(`FPMaterialDetail`), `SetIsSky / GetIsSky`, `SetUsePlanarForwardReflections / GetUsePlanarForwardReflections`, `SetVertexShader / SetPixelShader`, 셰이더 이름 Getter, `Get{Vertex,Pixel}ConstantBufferRenderData()`, `GetReflectionData()`, `UpdateMaterial(DeltaTime)`. 이전의 `Set/Get BaseColor · Diffuse · Ambient · Emissive`와 `SetTexture` · `AddTexture` · `DeleteTexture` · `GetTextureList`는 제거됨 |
| `FPMaterial` | 보호 멤버 `VertexConstantBuffer` / `PixelConstantBuffer`(리플렉션이 크기를 정함)와 `ReflectionData`(`FPShaderReflectionData`: `Parameters` · `Resources` · `Samplers`)를 가짐. 생성자는 더 이상 텍스처 슬롯이나 색 상수 버퍼를 만들지 않으며, 모든 값은 `MakeMaterial`이 Material JSON에서 채움 |

Material은 셰이더를 **등록 이름**(`"DefaultVertexShader"`)으로 가리키고, 렌더러가 Pass 안에서 `FPAssetManager`에서 실제 셰이더를 찾습니다. 따라서 `LoadAssets()`에서 먼저 로드해 두어야 합니다.

Material 선택 우선순위: **컴포넌트 생성 뒤 `SetMaterial`로 직접 지정한 Material** → StaticMesh JSON의 `"Material.Name"`이 가리키는 [Material JSON](#material-json)(`MakeMaterial`이 자동 생성) → 그 이름이 없으면 엔진의 `DefaultPBRMaterial`

### 정점 스트림 분리와 Index Buffer

메시의 정점 데이터는 하나의 `VERTEX` 배열 대신 **속성별 스트림 5개 + Index Buffer 1개**로 나뉘어 GPU에 올라갑니다.

| 스트림 | 구조체 | 크기 | Input Slot | 시맨틱 |
|---|---|:-:|:-:|---|
| Position | `POSITION_VERTEX { x, y, z }` | 12 byte | 0 | `POSITION` |
| Normal | `NORMAL_VERTEX { nx, ny, nz }` | 12 byte | 1 | `NORMAL` |
| Color | `COLOR_VERTEX { r, g, b, a }` | 16 byte | 2 | `COLOR` |
| UV | `UV_VERTEX { u, v }` | 8 byte | 3 | `TEXCOORD` |
| Tangent *(신규)* | `TANGENT_VERTEX { x, y, z, w }` (`w` = Binormal 부호) | 16 byte | 4 | `TANGENT` |
| Index | `INDEX_32BIT { A, B, C }` (삼각형 1개) | 12 byte | — | `DXGI_FORMAT_R32_UINT` |

Input Layout은 시맨틱마다 **슬롯이 다르고 오프셋은 모두 0**입니다 (`ShaderFactory::CreateInputLayout`). HLSL의 시맨틱(`POSITION`, `NORMAL`, `COLOR0`, `TEXCOORD0`) 선언은 바뀌지 않았으므로 기존 셰이더는 그대로 사용할 수 있습니다.
`VERTEX`(`PositionVertex` · `NormalVertex` · `ColorVertex` · `UVVertex` · `Tangent` · `Index`)는 Gizmo 정점을 만들 때 쓰는 **조립용 구조체**이며, GPU에는 속성별로 분해되어 올라갑니다.

> [!IMPORTANT]
> `TANGENT`가 **이 Input Layout을 쓰는 모든 Vertex Shader의 필수 입력**이 됐습니다(`CreateInputLayout`은 Mesh VS뿐 아니라 Gizmo VS도 공유). 그래서 라이팅을 계산하지 않는 `DefaultGizmoVertexShader.vsh`도 `float4 T : TANGENT` 입력을 추가해야 했습니다. 반면 `NormalDebugVertexShader.vsh`는 별도의 `CreateNormalInputLayout`(Position · Normal만)을 쓰므로 영향이 없습니다.

#### Tangent 생성 (`FPAssetManager::GenerateTangents`)

이전에는 `SameTangentAttributes`가 항상 `false`를 반환해 Tangent가 실질적으로 만들어지지 않았습니다. 이제 FBX 로딩 중 Normal · UV가 모두 있으면 `GenerateTangents(FPMeshData&)`가 코너(삼각형의 정점 하나하나)마다 Tangent를 계산합니다.

```mermaid
flowchart TD
    A["삼각형별 Tangent/Binormal 원시값<br/>CalculateTriangleTangent(UV 기반 면 탄젠트)"] --> B["코너별 Gram-Schmidt 직교화<br/>T = Traw − N·(N·Traw), TangentSign = sign(Dot(Cross(N,T), Braw))"]
    B --> C["VertexAdjacency로 인접한(=합쳐질) 코너를 묶음<br/>SameTangentAttributes(Normal·UV 동일)로 그룹 분리, TangentSign도 그룹 분리"]
    C --> D["그룹 내 코너를 삼각형 꼭짓각 크기(CalculateCornerAngle)로 가중 평균"]
    D --> E["평균 Tangent를 다시 Normal에 직교화<br/>0벡터면 그룹의 첫 유효 Tangent로, 그래도 0이면 Normal에 수직인 임의 축으로 대체"]
    E --> F["그룹의 모든 코너에 같은 Tangent · w(=TangentSign) 기록"]
```

| 단계 | 내용 |
|---|---|
| 입력 검증 | 정점 수가 0이거나 3의 배수가 아니면, 또는 `Normal_Vertices`/`UV_Vertices` 크기가 안 맞으면 실패(`false`) |
| 면 탄젠트 | 기존 `CalculateTriangleTangent`(세 정점의 Position · UV로 면의 Tangent/Binormal 원시값 계산)를 그대로 사용. 퇴화 삼각형은 건너뜀 |
| 직교화 · 부호 | 코너마다 Tangent를 `Normal`에 대해 Gram-Schmidt 직교화하고, `TangentSign = sign(Dot(Cross(N, T), Braw))`로 Binormal 방향을 ±1로 기록(`TANGENT_VERTEX.w`) |
| 가중치 | `CalculateCornerAngle`이 `atan2(\|Cross(E1,E2)\|, Dot(E1,E2))`로 **그 코너의 삼각형 꼭짓각**을 구해 평균의 가중치로 사용(각이 클수록 그 삼각형의 기여가 큼) |
| 그룹 평균 | `VertexAdjacency[v]`(같은 위치로 합쳐질 코너 목록)를 돌면서 `SameTangentAttributes`(Normal · UV가 모두 같은지)로 그룹을 나누고, **TangentSign이 다르면 같은 그룹에 섞지 않음**. 그룹 안의 유효한 Tangent를 각도 가중 합산 후 다시 Normal에 직교화 |
| 예외 처리 | 평균이 0벡터면 그룹의 첫 유효 Tangent로 대체, 그래도 0이면 `Normal.x`가 작은 쪽 축(`(1,0,0)` 또는 `(0,1,0)`)과의 `Cross`로 임의의 수직 Tangent를 만듦(완전히 깨지지 않도록 하는 안전장치) |
| 실패 조건 | 그룹이 비거나, 코너 하나라도 끝까지 처리되지 않으면 `GenerateTangents`가 `false`를 반환 → `ConvertUfbxMesh`가 그 메시를 **빈 `FPMeshData`로 반환**(해당 메시 전체가 로드되지 않음) |

> [!NOTE]
> `VertexAdjacency` 구성도 함께 고쳐졌습니다. 퇴화 삼각형(`B == A` 또는 `C == A`/`C == B`)에서 같은 인덱스를 중복으로 넣지 않도록 조건을 추가했습니다(이전엔 무조건 세 인덱스를 모두 넣었음).

#### FBX 로딩과 Index 생성

```mermaid
flowchart LR
    A["ufbx 삼각형화<br/>코너마다 Position · Normal · UV · Color 생성"] --> T["GenerateTangents<br/>코너별 Tangent 생성(위 단계)"]
    T --> B["ufbx_generate_indices<br/>5개 스트림이 모두 같은 정점만 병합"]
    B --> C["고유 정점 배열 5개<br/>+ 인덱스 배열"]
    C --> D["INDEX_32BIT 삼각형 목록"]
    C --> E["스트림별 VertexBuffer 5개"]
    D --> F["IndexBuffer"]
    E --> G["FPAssetManager<br/>경로별 · 서브 메시별 보관"]
    F --> G
```

- 위치 · 노멀 · UV · 컬러 · **Tangent 다섯 값이 모두 같은 정점만** 하나로 합쳐집니다(이전엔 네 값). Tangent가 추가되면서 병합 기준이 더 엄격해져, 같은 위치·노멀·UV라도 그룹별 Tangent가 다르면 더 쪼개질 수 있습니다.
- 메시 노드 하나가 서브 메시 하나이며, 서브 메시마다 스트림 5개와 Index Buffer가 `FPAssetManager`에 같은 순서로 쌓입니다. 렌더 Pass는 같은 인덱스 `i`로 꺼내 씁니다.
- 변환할 정점이 없는 메시, 또는 Tangent 생성에 실패한 메시는 빈 데이터로 반환됩니다.

#### 데이터 구조체

```cpp
// Define/FPDataDefine.h, Renderers/FPRenderingCommon.h
struct FPVertexBufferData { void* VertexBuffer; unsigned long VB_Size /*byte*/, VB_Cnt /*정점 수*/; unsigned int Stride, Offset; };
struct FPIndexBufferData  { void* IndexBuffer;  unsigned long Index_Size /*byte*/, Index_Cnt /*인덱스 수 = FaceCnt*3*/, FaceCnt; unsigned int Stride, Offset; };
struct TANGENT_VERTEX { float x, y, z, w; };   // w = TangentSign(Binormal 방향, ±1)

struct FPMeshData { std::string Name;
    std::vector<POSITION_VERTEX> Position_Vertices;  std::vector<NORMAL_VERTEX> Normal_Vertices;
    std::vector<COLOR_VERTEX>    Color_Vertices;     std::vector<UV_VERTEX>     UV_Vertices;
    std::vector<TANGENT_VERTEX>  Tangent_Vertices;   std::vector<INDEX_32BIT>   Index; };
```

| `FPAssetManager` | 설명 |
|---|---|
| `AddPositionVertexBuffer` · `AddNormalVertexBuffer` · `AddColorVertexBuffer` · `AddUVVertexBuffer` · `AddTangentVertexBuffer` · `AddIndexBuffer` | 경로(FBX 경로 · Gizmo 이름)별로 서브 메시 순서대로 추가 |
| `GetPositionVertexBuffer` · `GetNormalVertexBuffer` · `GetColorVertexBuffer` · `GetUVVertexBuffer` · `GetTangentVertexBuffer` · `GetIndexBuffer` | 경로의 서브 메시 목록 반환 |
| `HasPositionBuffer` · `HasNormalBuffer` · `HasColorBuffer` · `HasUVBuffer` · `HasTangentBuffer` · `HasIndexBuffer` | 등록 여부 |

기존 `AddVertexBuffer` · `GetVertexBuffer` · `HasVertexBuffer`는 제거되었습니다. 로더는 `FPAssetLoader::MakePositionVertexBuffer` · `MakeNormalVertexBuffer` · `MakeColorVertexBuffer` · `MakeUVVertexBuffer` · `MakeTangentVertexBuffer` · `MakeIndex32BitBuffer`로 GPU 버퍼를 만들며, `RenderingDevice`에는 `CreateIndexBuffer`, `IASetIndexBuffers`, `DrawIndexed`가 추가되었습니다. `MakeIndex16BitBuffer`(`INDEX_16BIT`)도 정의되어 있지만 Index Buffer 포맷은 `R32_UINT`로 고정되어 있어 현재 쓰이지 않습니다.

#### Pass별 사용

| Pass | 바인딩하는 스트림 | 그리기 |
|---|---|---|
| `MeshRenderPass` | Position(0) · Normal(1) · Color(2) · UV(3) · **Tangent(4)** · Index | `DrawIndexed(Index_Cnt, 0, 0)` |
| `GizmoRenderPass` | Position(0) · Color(2) (Index 없음) | `Draw(VB_Cnt, 0)` — 선 목록을 인덱스 없이 그림 |
| `NormalRenderPass` | Position(0) · Normal(1) (Index는 바인딩만 하고 사용하지 않음) | `DrawInstanced(2, VB_Cnt, 0, 0)` — 정점마다 인스턴스 1개 |

> [!NOTE]
> - Gizmo Pass는 Normal(1) · UV(3) · Tangent(4) 슬롯을 바인딩하지 않지만 Mesh와 같은 Input Layout을 사용합니다. 셰이더가 읽지 않는 슬롯이므로 문제는 없습니다.
> - Draw 호출에는 바이트 수(`VB_Size`)가 아니라 **정점 수(`VB_Cnt`)** 를 넘겨야 합니다. 새 Pass를 만들 때 주의하세요.
> - Normal Pass가 `DrawInstanced`를 쓰는 이유는 정점마다 선을 하나 그리는 구조이기 때문입니다. 병합된 정점의 노멀은 모두 같으므로 정점 하나당 선 하나가 됩니다.

#### 콘텐츠 프로그래머가 알아둘 점

- 메시를 쓰는 코드(`FPStaticMeshComponent`, StaticMesh JSON, `LoadFbxData`)는 **바뀐 것이 없습니다.** 스트림 분리 · Tangent 생성 · Index 생성은 모두 로더가 처리합니다.
- 직접 만든 셰이더는 시맨틱(`POSITION` · `NORMAL` · `COLOR0` · `TEXCOORD0` · `TANGENT`) 이름만 맞추면 됩니다. 전용 Input Layout이 필요한 셰이더(예: Normal Line)는 `ShaderFactory`에서 슬롯 배치를 함께 맞춰야 합니다.
- 새 Gizmo를 만들 때는 `FPGizmoComponent::MakeVertexBuffer`가 만드는 `VERTEX` 중 **Position과 Color만** 사용됩니다.
- 인덱스는 삼각형 단위(3개씩)로 만들어지므로 FBX 메시는 `TRIANGLELIST`로 그려야 합니다.
> [!WARNING]
> FBX에 `vertex_normal` 또는 `vertex_uv`가 없는 메시는 `GenerateTangents`가 **호출되지 않습니다.** 이 경우 `Result.Tangent_Vertices`는 한 번도 채워지지 않아(크기 0인 채로) 남는데, 바로 아래 `ufbx_generate_indices`에 넘기는 `VertexStreams`는 Tangent 스트림도 **다른 스트림과 똑같이 `TotalVertexCount`개**가 있다고 가정하고 읽습니다. 즉 Normal·UV가 없는 FBX 메시를 로드하면 **범위를 벗어난 메모리를 읽을 수 있는 버그**가 남아 있습니다(README 작성 시점 기준, 아직 수정되지 않음). 현재 Tri_World 데모의 모든 메시는 Normal·UV를 갖고 있어 실제로는 발생하지 않습니다.

### Texture

텍스처는 **에셋 로드 → Material 슬롯 → Render List → `MeshRenderPass`의 PS 바인딩** 순서로 전달됩니다. 현재는 `MeshRenderPass`(메시)만 텍스처를 바인딩합니다. Gizmo · Normal Pass는 사용하지 않습니다.

```mermaid
flowchart LR
    J["Texture/*.json"] -->|"LoadTexture"| TI["FPAssetManager<br/>FPTextureInfo<br/>Name · Path · Type"]
    TI -->|"AllAssetDataCreate<br/>MakeTexture - WIC / DDS"| AM["FPAssetManager<br/>FPTextureData<br/>SRV + Texture2D Desc"]
    MAT["FPMaterial.ReflectionData<br/>Resources - t# · 변수 이름 · AssetName<br/>Samplers - s# · SamplerType"] -->|"RenderProxy.Resources / Samplers 포인터"| RI["RenderProxy"]
    RI -->|"CreateMeshRenderList<br/>값 복사"| RL["MeshRenderItem<br/>Resources · Samplers"]
    RL -->|"MeshRenderPass"| PS["PSSetShaderResources t#<br/>PSSetSamplers s#"]
    AM -->|"GetTextureData 이름"| PS
```

| 구성 요소 | 파일 | 설명 |
|---|---|---|
| `FPTexture` / `FPTexture2D` | `FPTexture.h`, `FPTexture2D.h/.cpp` | 이전에 Material 슬롯 1개를 표현하던 클래스. Shader Reflection 도입 후 `FPMaterial`은 슬롯 목록을 들지 않으며 `FPTexture2DArray`의 베이스로만 남아 있음 |
| `FPTextureInfo` | `FPAssetManager.h` | `LoadTexture`가 JSON에서 읽은 **설명 데이터**(`Name` / `Path` / `Type` / `Owner`). 이 시점에는 아직 GPU 리소스가 없음 |
| `FPTextureData` | `Define/FPDataDefine.h` | `MakeTexture`가 만든 실제 텍스처. `TextureResource`(`ID3D11ShaderResourceView*`), `TextureDESC`(`D3D11_TEXTURE2D_DESC*`) |
| `FPReflectionResourceInfo` | `Renderers/FPRenderingCommon.h` | 셰이더의 텍스처 변수 하나(배열이면 요소마다 하나). `{ Name, AssetName, TextureType, Slot(t#), BindCount }`. `AssetName`은 JSON `Textures[].Asset` 또는 `SetNamedTexture`가 채움 |
| `FPReflectionSamplerInfo` | `Renderers/FPRenderingCommon.h` | 셰이더의 `SamplerState` 하나. `{ Name, SamplerType, Slot(s#), BindCount }`. `SamplerType`(**`std::string`**, SamplerState 에셋 이름)은 `SetNamedSampler`가 채우며 기본값 `"Filter_Tri_Linear_Sampler_CLAMP"` |
| `FPAssetManager` | `FPAssetManager.h/.cpp` | `AddTextureInfoData` · `GetTextureInfoData` · `HasTextureInfoData`(설명 데이터), `MakeTexture`(GPU 리소스 생성), `AddTextureData` · `GetTextureData` · `HasTextureData`(생성된 텍스처) |
| `FPAssetLoader::LoadTexture` | `AssetLoader.cpp` | Texture JSON을 읽어 `FPTextureInfo`로 등록 (실제 `WIC` / `DDS` 로드는 `AllAssetDataCreate()`가 나중에 수행) |
| `RenderingDevice` | `RenderingDevice.h/.cpp` | `CreateWICTextureFromFile` · `CreateDDSTextureFromFile`(DirectXTK, **Mipmap 자동 생성**), `GetTextureDesc`, `PSSetShaderResources`, `CreateSamplerState`(SamplerState 에셋 1개), `PSSetSamplers(Slot, Num, void*)` |

#### Texture2DArray *(실험적)*

여러 장의 Texture2D를 **하나의 `Texture2DArray` SRV**로 합쳐 슬롯 하나에 바인딩하는 기능입니다. 아직 `Texture2DArrayTemplate.json` 템플릿만 있고, 어떤 게임의 `LoadAssets()`에서도 `LoadTexture2DArray`를 호출하지 않으며, 커밋 메시지(`Multi Texture로 테스트 필요`)대로 실제 멀티 텍스처 검증은 남아 있습니다.

```json
// Assets/Texture2DArray/Texture2DArrayTemplate.json
{
  "Name": "Terrain_Texture2DArray",
  "Width": 512,
  "Height": 512,
  "ArraySize": 4,
  "SourceTextures": [ "Grass_Texture", "Stone_Texture", "Sand_Texture", "Snow_Texture" ]
}
```

| 단계 | 함수 | 내용 |
|---|---|---|
| 1. 로드 | `FPAssetLoader::LoadTexture2DArray` | JSON을 읽어 `FPTextureArrayInfo`(`Name` / `Width` / `Height` / `ArraySize` / `SourceTextures[]`)로 등록. 이름이 중복되면 콘솔 경고만 출력하고 무시 |
| 2. 생성 | `FPAssetManager::MakeTextureArray` | `AllAssetDataCreate()`가 **Texture 생성 다음**에 호출. `ArraySize == 0`이거나 `SourceTextures.size()`와 다르거나 2048을 넘으면, 해상도가 0 이하거나 16384를 넘으면 중단 |
| 3. 검증 | `RenderingDevice::CheckTextureArrayData` | `SourceTextures[]`가 이미 `GetTextureData`로 만들어진 `ID3D11Texture2D`인지, MSAA가 아닌지, 지정한 `Width/Height`·서로 같은 포맷인지 확인하고 **가장 작은 MipLevels**를 계산 |
| 4. 병합 | `RenderingDevice::CreateTextureArray2D` | 검증을 통과하면 `ArraySize`장 짜리 `Texture2DArray`를 만들고, 각 소스 텍스처를 `CopySubresourceRegion`으로 슬라이스마다 복사한 뒤 `D3D11_SRV_DIMENSION_TEXTURE2DARRAY` SRV 생성 |
| 5. 사용 | Material JSON `Textures[]`의 `"TextureType": "Texture2DArray"` 또는 `FPMaterial::SetNamedTexture(..., Texture2DArray)` | 셰이더의 `Texture2DArray` 변수에 연결하면 `MeshRenderPass`가 `GetTextureData` 대신 `GetTextureArrayData`에서 SRV를 가져와 바인딩 |

> [!NOTE]
> `AllAssetDataCreate()`의 순서는 **Texture → Texture Array → FBX(StaticMesh) → Shader**입니다. `MakeTextureArray`가 `GetTextureData`로 원본 텍스처를 조회하므로, Texture2DArray의 `SourceTextures[]`는 반드시 먼저 로드된 Texture2D 이름이어야 합니다.

#### 바인딩 규칙

| 대상 | 규칙 |
|---|---|
| 텍스처 슬롯 | 셰이더의 **`register(t#)` 번호 그대로**(`0 ~ 127`). 리플렉션이 변수 이름으로 슬롯을 찾음 |
| 샘플러 슬롯 | 셰이더의 **`register(s#)` 번호 그대로**(`0 ~ 15`). 이전처럼 사용 중인 샘플러 종류를 모아 `s0, s1…`로 다시 배정하지 않음 |
| 텍스처 연결 | Material JSON `Textures[]`(`Parameter` = HLSL 변수 이름) 또는 `SetNamedTexture`. 배열 변수는 `ArrayIndex`로 요소를 지정 |
| 기본 텍스처 | `FPMaterial`은 슬롯을 자동으로 만들지 않습니다. 기본 PS의 `TexDiff`에 `Default_Texture512`가 연결되는 것은 `DefaultMaterial.json`의 `Textures[]` 때문입니다 |
| 갱신 시점 | `CreateMeshRenderList`가 `Resources` · `Samplers`를 복사하고, `MeshRenderPass`가 **메시마다** `PSSetShaderResources(Slot, 1, SRV)` / `PSSetSamplers(Slot, 1, GetSamplerStateData(SamplerType).SamplerStateData)`를 호출. `TextureType`에 따라 SRV는 `GetTextureData` 또는 `GetTextureArrayData`에서 가져옴 |

#### SamplerState JSON 에셋

샘플러는 이제 **JSON 에셋**입니다. 하드코딩이던 `enum FPSamplerType`(36종) · `StringToSamplerType` · `RenderingDevice::SamplerState[]` 배열 · `CreateSamplers()`가 **삭제**됐고, Rasterizer State · BlendState와 같은 방식으로 이름으로 고릅니다.

```mermaid
flowchart LR
    J["Assets/SamplerState/*.json<br/>(엔진 기본 38종)"] -->|"LoadEngineAssets → LoadSamplerState(file, Engine)"| I["FPSamplerStateInfo<br/>(AssetManager::LoadedSamplerStateData)"]
    I -->|"AllAssetDataCreate → MakeSamplerState"| D["RenderingDevice::CreateSamplerState<br/>→ FPSamplerStateData{ void* SamplerStateData }"]
    M["Material JSON Samplers[].SamplerType<br/>(= SamplerState 이름 문자열)"] --> R["FPReflectionSamplerInfo.SamplerType"]
    R -->|"그리기 때"| P["PSSetSamplers(Slot, 1,<br/>GetSamplerStateData(이름).SamplerStateData)"]
    D --> P
```

| 항목 | 내용 |
|---|---|
| 에셋 | 엔진 `Assets/SamplerState/` 38개. 예전 열거형 이름과 **같은 이름**의 36개(`Filter_<Point\|Bi_Linear\|Tri_Linear\|Anistropy_Linear>_Sampler_<CLAMP\|Wrap\|Mirror\|Mirror_Once\|Border\|BorderColor_RED\|BLUE\|GREEN\|MAGENTA>`) + 그림자용 `Filter_Shadow_Comparison_Sampler` + SphereMap 환경맵용 `Filter_Tri_Linear_Sampler_SphereMap`(U `WRAP` · V `CLAMP`, 커밋 `669a7bc`). `LoadEngineAssets()`가 모두 로드 |
| 로드 | `FPAssetLoader::LoadSamplerState(file, owner)` → `FPSamplerStateInfo`(Filter · AddressU/V/W · ComparisonFunc · BorderColor · MaxAnisotropy · MinLOD · MaxLOD · MipLODBias) 등록. 같은 이름이면 `Duplicate SamplerState name.` 출력 후 무시 |
| 생성 | `AllAssetDataCreate()`가 `MakeSamplerState` → `RenderingDevice::CreateSamplerState(Info, &Data)` |
| Material 연결 | `Samplers[].SamplerType`(JSON) · `FPSamplerParameterData::SamplerType` · `FPReflectionSamplerInfo::SamplerType` · `FPTexture::SamplerType`이 모두 **`std::string`**(SamplerState 에셋 이름)으로 바뀌었습니다. `SetNamedSampler(Type, HLSL이름, const std::string& SamplerType, ArrayIndex)`도 문자열을 받습니다 |
| 바인딩 | Mesh · SceneCapture · PostProcess Pass가 `PSSetSamplers(Slot, 1, AssetManager->GetSamplerStateData(이름).SamplerStateData)`. `RenderingDevice::PSSetSamplers`는 이제 `void*`(샘플러 객체)를 받습니다. Quad2D는 `"Filter_Tri_Linear_Sampler_CLAMP"`, 환경맵 `s15`는 `"Filter_Tri_Linear_Sampler_SphereMap"`(예전 `…_CLAMP`), BRDF LUT `s14`는 `"Filter_Tri_Linear_Sampler_CLAMP"`, 그림자 `s13`은 `"Filter_Shadow_Comparison_Sampler"`를 이름으로 꺼내 씁니다 |
| 커스텀 샘플러 | 게임 `Assets/SamplerState/`에 JSON을 만들고 `LoadAssets()`에서 `LoadSamplerState("내샘플러.json", AssetOwner::User)`를 부르면 Material에서 그 `Name`을 쓸 수 있습니다 ([10. SamplerState JSON](#10-samplerstate-json)) |

> [!WARNING]
> **이름 검사가 약해졌습니다.** `SetNamedSampler`는 이제 `SamplerType`이 **빈 문자열인지만** 확인하고, 그리기 때 `GetSamplerStateData(이름)`은 `unordered_map::operator[]`라 **없는 이름이면 빈 항목(`nullptr`)을 만들어** 그대로 `PSSetSamplers`에 넘깁니다. 예전처럼 `Filter_Tri_Linear_Sampler_CLAMP`로 대체한다는 메시지도 없습니다. D3D11은 `nullptr` 샘플러를 기본 샘플러 상태(Linear · Clamp)로 처리하므로 화면이 깨지지는 않겠지만, **오타를 알아차리기 어렵습니다**(코드로만 확인, 실행해 보지 않음). 필터 이름의 철자 `Anistropy`(Anisotropy 아님)도 그대로입니다.

> [!IMPORTANT]
> **`GameSetting.json`의 `AnisotropicFiltering`은 더 이상 샘플러에 반영되지 않습니다.** `RenderingDevice::SetAF()`가 `dwAF`에 값을 저장하는 코드는 남아 있지만, `dwAF`를 읽던 `CreateSamplers()`가 사라져 **아무도 읽지 않습니다**. 이방성 샘플러 9종의 `MaxAnisotropy`는 각 JSON에 적힌 **`8`** 고정입니다(나머지 29종은 `1`). 값을 바꾸려면 SamplerState JSON을 고치세요.

> [!NOTE]
> **Mipmap** — `CreateWICTextureFromFile` / `CreateDDSTextureFromFile`은 이제 `ID3D11DeviceContext`를 함께 넘겨 `D3D11_RESOURCE_MISC_GENERATE_MIPS`로 로드하므로, 텍스처를 로드할 때 Mip 체인이 자동 생성됩니다. `Filter_Tri_Linear_*` / `Filter_Anistropy_Linear_*` 샘플러가 실제로 Mip 보간 효과를 받습니다.

#### 기본 셰이더

`DefaultVertexShader`는 `TEXCOORD0`을 `o.uv`로, View 공간 Tangent · Normal을 `TEXCOORD2`(`T`) · `TEXCOORD3`(`N`)로 넘기고, `DefaultPixelShader`가 [Per-Pixel Light](#per-pixel-light--normal-line)로 구한 `Diffuse`/`Specular`/`Emissive`/`Ambient`(환경맵)를 정점 색 · 텍스처와 섞어 출력합니다. [Alpha Blend](#alpha-blend--blendstate) 추가 이후로는 텍스처의 알파 채널을 출력 알파로 그대로 내보냅니다.

```hlsl
Texture2D    TexDiff : register(t0);   // Material 텍스처 슬롯 0
SamplerState Smpler  : register(s0);   // 사용 중인 샘플러 중 가장 앞선 종류

float4 PS_Main(float4 pos : SV_POSITION, float4 col : COLOR0, float4 posv : TEXCOORD1, float2 uv : TEXCOORD0,
               float4 T : TEXCOORD2, float4 N : TEXCOORD3,                     // T는 받기만 하고 쓰지 않음(Bump Mapping용 셰이더만 사용)
               bool IsFrontFace : SV_IsFrontFace) : SV_TARGET   // Cull이 꺼진(TwoSided) 메시의 앞/뒷면 판별용
{
    if (!IsFrontFace) N = -N;                  // 뒷면이면 노멀을 뒤집어 라이팅

    float4 DiffuseLit, SpecularLit, EmissiveLit, AmbientLit;
    CalculateLight(posv, N, mView, mInverseView, DiffuseLit, SpecularLit, EmissiveLit, AmbientLit);   // 네 값을 out 매개변수로 받음 (mInverseView는 b0 ObejctConstBuffer 선언 필요)

    float4 tex = TexDiff.Sample(Smpler, uv);
    col = col * DiffuseLit * tex + SpecularLit + EmissiveLit + col * AmbientLit * DiffuseLit;   // AmbientLit = 환경맵(SkyLight) 항
    col.a = tex.a;          // 출력 알파 = 텍스처 알파 (Alpha Blend용)
    return col;
}
```

> [!NOTE]
> `DefaultPixelShader`는 Bump Mapping을 쓰지 않으므로 `T`(Tangent)를 입력으로만 받고 실제로는 쓰지 않습니다. 모든 Mesh PS가 같은 `VSOutput`(`DefaultVertexShader`/`TerrainVertexShader`가 출력하는 `pos·col·posv·uv·T·N`)을 받아야 해서, Bump Mapping을 쓰지 않는 `TerrainPixelShader` · `BoxPixelShader` · `TreePixelShader` · `WindmillWingBody.psh`도 모두 `T` 입력이 추가됐습니다(아래 "Bump Mapping" 참고).

`IsFrontFace`는 이제 실제로 쓰입니다 — 거짓이면(뒷면) PS가 `nrm`을 반전해 라이팅하므로, `TwoSided` 메시의 뒷면도 올바른 방향의 노멀로 라이팅됩니다(이전엔 입력만 받고 쓰지 않아 뒷면도 앞면과 같은 노멀로 계산됐습니다). 텍스처를 지정하지 않은 메시는 `Default_Texture512`가 곱해집니다. 기본 텍스처는 엔진이 `LoadEngineAssets()`에서 로드하며, `Checker_bmp`(WIC) · `Checker_dds`(DDS)도 함께 제공됩니다.

#### 텍스처 에셋

`FPAssetLoader::LoadTexture(name, file, owner)`는 `Texture/<file>`(JSON)을 읽어 `FPTextureInfo`로 등록합니다. 실제 이미지는 `TextureResource/`에서 `AllAssetDataCreate()`가 로드합니다.

```json
{
  "Name": "Hair_png",
  "Path": "hair.png",
  "Type": "WIC"
}
```

| 키 | 설명 |
|---|---|
| `Name` | 등록 이름. Material JSON의 `Texture[].Name`이 이 이름을 참조 |
| `Path` | `TextureResource/` 기준 이미지 파일 |
| `Type` | `"WIC"` — bmp · png · jpg 등 WIC가 읽는 형식 / `"DDS"` — DDS 파일 |
| `CubeMap` | (선택, 기본 `false`) `true`이면 큐브맵 텍스처(`D3D11_RESOURCE_MISC_TEXTURECUBE`)로 로드 — `CreateWICCubeTextureFromFile` / `CreateDDSCubeTextureFromFile`. HLSL에서는 `TextureCube`로 받음 |

- 이미 같은 이름이 등록되어 있으면 로드하지 않고 콘솔에 메시지를 출력합니다.
- 파일 열기 · 이미지 로드 실패는 콘솔에만 출력되고 계속 진행됩니다. 실패한 텍스처는 `nullptr` 리소스로 남습니다.
- `Tool/DXTexViewer/DxTex.exe`로 이미지를 DDS로 변환하고 확인할 수 있습니다 (`d3dx9_*.dll` 포함).
- [`Tool/FBXToStaticMeshJsonTranslator`](#fbx-변환-도구-fbxtostaticmeshjsontranslator)는 FBX에 연결된 텍스처마다 이 JSON을 **자동 생성**합니다 (같은 이미지 파일은 한 번만).

### 셰이더 JSON

> [!NOTE]
> **Geometry Shader**도 같은 JSON 형식(`Name` · `Path`, Vertex Shader와 달리 `InputLayout` 없음)으로 등록합니다. `FPAssetLoader::LoadGeometryShader(file, owner)` → `FPAssetManager::FPGeometryShaderInfo{Name, Path, Owner}`를 `LoadedGeometryShaderInfo`에 저장하고, `AllAssetDataCreate`가 `MakeGeometryShader`로 `GeometryShaderData`를 만듭니다(`Get/Has/Add GeometryShaderInfo`, `Has/Add/Get/ReleaseGeometryShader`). 엔진은 `EngineLoader.h`에서 `DefaultShadowVertexShader`(`InputLayout: "ShadowPosition"`)와 `DefaultShadowCascadeGS1 ~ 8`을 로드합니다. 렌더링 쪽은 `ShaderFactory::GeometryShaderLoad` · `ShadowVertexShaderLoad` · `CreateShadowInputLayout`, `RenderingDevice::CreateGeometryShader` · `GSSetShader` · `ResetGeometryShader` · `CreateGeometryShaderConstBuffer` · `UpdateGeometryShaderConstantBuffer` · `GSSetConstantBuffers` · `GSSetShaderResources` · `GSSetSamplers`가 추가됐습니다.
> 이 Geometry Shader는 **한 번 쓰면 `ResetGeometryShader()`로 꼭 해제**해야 다음 Draw(일반 메시)가 GS 없이 그려집니다.

셰이더도 JSON으로 **등록**합니다. `FPAssetLoader::LoadVertexShader(file, owner)` / `LoadPixelShader(file, owner)`가 `Shader/<file>`을 읽어 `FPVertexShaderData` / `FPPixelShaderData`로 `FPAssetManager`에 보관하고, Material JSON의 `VertexShader` / `PixelShader`가 이 `Name`으로 셰이더를 가리킵니다.

```json
// Shader/TerrainVertexShader.json
{ "Name": "TerrainVertexShader", "Path": "TerrainVertexShader.vso", "InputLayout": "Default" }

// Shader/TerrainPixelShader.json  (Pixel Shader는 InputLayout 없음)
{ "Name": "TerrainPixelShader", "Path": "TerrainPixelShader.pso" }
```

| 키 | 설명 |
|---|---|
| `Name` | 등록 이름. Material JSON의 `VertexShader` / `PixelShader` 값 |
| `Path` | 컴파일된 셰이더 파일. Debug는 `ShaderResource/bin/`, Release는 `ShaderResource/` 기준 |
| `InputLayout` | (Vertex Shader만) `"Default"` 등 사용할 Input Layout 이름 |

- HLSL 소스(`*.vsh` / `*.psh` / `*.hlsli`)는 `ShaderResource/`에 두고, 게임 프로젝트의 **FxCompile** 항목으로 `ShaderResource/bin/%(Filename).vso|pso`에 컴파일되도록 설정합니다 (`Debug|x64`와 `Release|x64` 모두 진입점 `VS_Main` / `PS_Main`, Shader Model 5.0).
- 새 셰이더는 `LoadAssets()`에서 **셰이더 → 텍스처 → Material → StaticMesh** 순서로 등록합니다.

### Material JSON

Material은 **셰이더 변수 이름**으로 값을 연결하는 JSON 에셋입니다. 엔진이 셰이더를 컴파일된 바이트코드에서 **Shader Reflection**(`D3DReflect`)으로 읽어, JSON에 적은 상수 버퍼 변수 · 텍스처 · 샘플러를 이름으로 찾아 채웁니다. 슬롯 번호(`b#` / `t#` / `s#`)를 코드나 JSON에 직접 적지 않습니다.

`FPAssetLoader::LoadMaterial(file, owner)`가 `Material/<file>`을 읽어 `FPMaterialData`(설명 데이터)로 등록해 두면, `AllAssetDataCreate()` 이후 **StaticMesh가 실제로 생성되는 시점**(`FPAssetManager::GetStaticMesh`)에 `MakeMaterial(이름)`이 실제 `FPMaterial`로 변환합니다. 등록된 이름이 없으면 엔진 에셋 `DefaultPBRMaterial`로 대체됩니다(예전에는 `DefaultMaterial`).

```mermaid
flowchart TD
    MJ["Material/*.json<br/>Name · VertexShader · PixelShader · TwoSided<br/>BlendState · Details · bIsSky<br/>Parameters[] · Textures[] · Samplers[]"] -->|"LoadMaterial"| MD["FPMaterialData<br/>Parameters · NamedTextures · NamedSamplers"]
    MD -->|"MakeMaterial(이름)"| S1["① VS · PS 바이트코드 조회"]
    S1 --> S2["② ManagedCBs = JSON Parameters에 적힌 (VS/PS, cbuffer 이름)"]
    S2 --> S3["③ RenderingDevice::ReflectionShader<br/>cbuffer 변수 오프셋 · 텍스처 · 샘플러 수집<br/>→ FPShaderReflectionData + VS/PS CPU 상수 버퍼"]
    S3 --> S4["④ Parameters → SetParameter<br/>⑤ Textures → SetNamedTexture<br/>⑥ Samplers → SetNamedSampler"]
    S4 --> FM["FPMaterial"]
    S4 -.->|"하나라도 실패"| NIL["delete Material → nullptr"]
```

```json
// Assets/Material/Terrain/Terrain_Material.json
{
  "Material": {
    "Name": "Terrain_Material",
    "VertexShader": "TerrainVertexShader",
    "PixelShader": "TerrainPixelShader",
    "TwoSided": true,
    "BlendState": "BS_ADD",
    "Details": "Opaque",
    "bIsSky": false,
    "Parameters": [
      {
        "Type": "PS",
        "ConstantBuffer": "MaterialConstBuffer",
        "Values": {
          "Material.BaseColor": [1.0, 1.0, 1.0, 1.0],
          "Material.Diffuse":   [1.0, 1.0, 1.0, 1.0],
          "Material.Ambient":   [1.0, 1.0, 1.0, 1.0],
          "Material.Emissive":  [0.0, 0.0, 0.0, 0.0]
        }
      }
    ],
    "Textures": [
      { "Type": "PS", "Parameter": "TexDiff", "Asset": "Field_micro02_dds", "TextureType": "Texture2D" }
    ],
    "Samplers": [
      { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Anistropy_Linear_Sampler_Wrap" }
    ]
  }
}
```

| 키 | 필수 | 설명 |
|---|:-:|---|
| `Material.Name` | ✔ | 등록 이름. StaticMesh JSON의 `Material.Name`이 이 이름을 참조 |
| `Material.VertexShader` / `PixelShader` | ✔ | `FPAssetManager`에 로드돼 있어야 하는 [셰이더 JSON](#셰이더-json)의 `Name` |
| `Material.TwoSided` | | 양면 렌더링 여부. 생략하면 `false` ([Two Sided Material](#two-sided-material)) |
| `Material.BlendState` | | 이 Material을 그릴 때 쓸 [BlendState 에셋](#alpha-blend--blendstate)의 `Name`. 생략하면 `"BS_ADD"` |
| `Material.Details` | | 그리는 서브 패스. `"Opaque"`(기본) · `"Masked"` · `"Translucent"` — [Mesh 서브 패스](#mesh-서브-패스). 다른 문자열은 오류 없이 `Opaque`. **이전의 `Material.DepthStencilState` 키는 삭제됨**(있어도 무시) |
| `Material.bIsSky` | | `true`이면 `Details`와 무관하게 Sky 서브 패스(가장 먼저)로 그림. 생략하면 `false`. [SkyBox](#skybox)가 사용 |
| `Material.bUsePlanarForwardReflections` | | `true`이면 이 메시는 [Planar Reflection](#planar-reflection-평면-반사) 전용 목록으로 분류되어 반사 RT를 `ReflectionViewProj`로 샘플링하는 **반사면 자신**으로 그려짐. 생략하면 `false`. `Textures[]`에 `"RenderTargetTexture2D"`로 반사 RT를 지정해야 함 |
| `Material.Parameters[]` | | 상수 버퍼 변수 값 묶음. 항목 하나 = `{ Type, ConstantBuffer, Values }`. **키 자체를 생략해도 됩니다** — `LoadMaterial` / `LoadBuiltInMaterial`이 `contains("Parameters")`로 먼저 확인하고 없으면 빈 배열로 취급합니다(예전엔 `Material.at("Parameters")`로 바로 읽어서, 키가 없으면 예외로 죽었습니다). 상수 버퍼 전부를 Material 상수 없이 셰이더 기본값으로만 쓰는 Material(`DebugBRDFLUTMaterial` 등)에 해당 |
| `Parameters[].Type` | ✔ | `"VS"` 또는 `"PS"` — 변수가 선언된 셰이더 단계 |
| `Parameters[].ConstantBuffer` | ✔ | HLSL `cbuffer`의 **이름** (예: `MaterialConstBuffer`). 이 이름들만 리플렉션 대상이 됨 |
| `Parameters[].Values` | ✔ | `{ "변수 이름": 값 }`. 값은 숫자(`float`) 또는 숫자 배열(`float2~4`, 또는 `float[]` · `float4[]`는 요소를 이어서 나열). 구조체 멤버는 `"Material.BaseColor"`처럼 **`구조체.멤버`** 로 적음 |
| `Material.Textures[]` | | 텍스처 바인딩. `{ Type, Parameter, Asset, TextureType, ArrayIndex? }` |
| `Textures[].Parameter` | ✔ | 셰이더의 **텍스처 변수 이름** (예: `TexDiff`). 슬롯 번호는 리플렉션이 찾음 |
| `Textures[].Asset` | ✔ | `LoadTexture` / `LoadTexture2DArray`로 등록한 이름 |
| `Textures[].TextureType` | ✔ | `"Texture2D"` · `"Texture2DArray"` · `"CubeMap"`(`TextureCube` 변수) · `"RenderTargetTexture2D"` · `"DepthStencilTexture2D"` · `"StencilTexture2D"`([TextureType 확장](#texturetype-확장과-material-연동)) — 셰이더 변수 타입과 같아야 함 |
| `ArrayIndex` | | HLSL 텍스처 **배열**(`Texture2D Tex[4]`)의 요소 번호. 생략하면 `0` |
| `Material.Samplers[]` | | 샘플러 바인딩. `{ Type, Parameter, SamplerType, ArrayIndex? }`. `Parameter`는 `SamplerState` 변수 이름, `SamplerType`은 **SamplerState 에셋 이름** ([SamplerState JSON 에셋](#samplerstate-json-에셋)) |

> [!IMPORTANT]
> 이전 버전의 `BaseColor` · `Diffuse` · `Ambient` · `Emissive` · `Texture[]`(`Slot` · `TextureFilter`) 키는 **더 이상 읽지 않습니다.** 색은 `Parameters`의 `MaterialConstBuffer` 값으로, 텍스처 슬롯은 `Textures[]`의 `Parameter` 이름으로 바뀌었습니다. 기존 JSON은 변환해야 하며, `Parameters` 키가 없으면 로드 중 예외가 발생합니다.

**리플렉션 규칙** (`RenderingDevice::ReflectionShader` / `AppendMaterialParameter`) — 내부 동작은 [Shader Reflection 동작 구조](#shader-reflection-동작-구조), 모든 JSON 형식의 예시는 [JSON 에셋 레퍼런스](#json-에셋-레퍼런스-전체-예시)를 참고하세요.

| 대상 | 규칙 |
|---|---|
| 읽는 cbuffer | JSON `Parameters`에 이름이 적힌 것**만**. Object(`b0`) · ViewPort(`b1`) · Light(`b2`)처럼 엔진이 관리하는 cbuffer는 JSON에 적지 않으면 무시됨. JSON에 적은 cbuffer가 해당 단계 셰이더에 없으면 실패 |
| cbuffer 슬롯 | 셰이더의 `register(b#)`가 그대로 **절대 슬롯**이 되어 해당 버퍼에 갱신됩니다. 엔진 예약 `b0 ~ b2`를 피해야 함 |
| cbuffer 크기 | 컴파일된 `cbuffer` 크기가 **16의 배수이고 9232 byte 이하**여야 함. CPU 쪽 버퍼가 그 크기만큼 만들어지고 0으로 초기화됨 |
| 변수 타입 | `float` · `float2` · `float3` · `float4`와 그 **배열**만 허용 (배열 요소 간격 16 byte). 구조체는 멤버로 펼쳐 `구조체.멤버` 이름을 붙임. **행렬 · `int` · `uint` · `bool` · 구조체 배열이 하나라도 있으면 그 cbuffer 전체가 실패** |
| 이름 중복 | 같은 (단계, cbuffer, 변수) · 텍스처 · 샘플러 이름이 겹치면 실패 |
| 값 개수 | `SetParameter`의 값 개수가 `Components × ArrayCount`와 같아야 함 (`float4`는 4개, `float4[3]`은 12개) |
| 텍스처 | **PS의 `Texture2D` / `Texture2DArray`만** 지원. 슬롯 `t0 ~ t127`. 텍스처 배열은 `Name[0]`, `Name[1]`… 요소로 펼쳐 등록 |
| 샘플러 | PS의 `SamplerState`. 슬롯 `s0 ~ s15`. 배열은 텍스처와 같은 방식 |

**기본 Material과 Material Instance**

재질 하나를 **기본 Material**(`Parameters`만, 재질당 1개)과 **Material Instance**(메시마다 1개, 같은 `Parameters` + 그 메시가 쓰는 `Textures[]` · `Samplers[]`)로 나눠 만들 수 있고, StaticMesh JSON은 Material Instance 쪽을 참조합니다 ([FBX 변환 도구](#fbx-변환-도구-fbxtostaticmeshjsontranslator)가 이 구조로 생성합니다).

**`DefaultMaterial`** (`Engine/ForestPearlEngine/Assets/Material/DefaultMaterial.json`) — `DefaultVertexShader` + `DefaultPixelShader`, `MaterialConstBuffer`(BaseColor · Diffuse · Ambient `1`, Emissive `0`), 텍스처 `TexDiff` = `Default_Texture512`, 샘플러 `Smpler` = `Filter_Tri_Linear_Sampler_CLAMP`. 다만 **이름이 등록되지 않은 Material의 대체(fallback)는 이제 `DefaultPBRMaterial`**입니다(`FPAssetManager::MakeMaterial`).

> [!IMPORTANT]
> `LoadAssets()`에서는 **셰이더 → 텍스처 → Material → StaticMesh** 순서로 호출해야 합니다. `MakeMaterial`은 JSON에 적힌 셰이더의 **바이트코드**와 텍스처 에셋(`HasTextureData`)을 즉시 조회하므로, 먼저 로드되어 있지 않으면 Material 생성이 실패합니다.

### Shader Reflection 동작 구조

Shader Reflection은 **컴파일된 셰이더 바이트코드를 읽어, HLSL에 선언된 상수 버퍼 변수 · 텍스처 · 샘플러의 위치(오프셋 · 슬롯)를 엔진이 알아내는 단계**입니다. 덕분에 코드나 JSON에 `b3`, `t0`, 바이트 오프셋 같은 숫자를 적지 않고 **HLSL 변수 이름**만으로 값을 연결할 수 있습니다. 이 절은 그 전 과정을 순서대로 설명합니다.

#### 1. 관련 데이터 구조 (`Renderers/FPRenderingCommon.h`)

```cpp
enum class FPShaderType { VS, PS, None };

struct FPReflectionParameterInfo      // cbuffer 변수 1개 (구조체 멤버 · 배열은 펼쳐서 변수 단위로)
{
    FPShaderType Type;                // 어느 단계의 셰이더인가
    std::string  ConstantBufferName;  // cbuffer 이름        예) "MaterialConstBuffer"
    std::string  ParameterName;       // 변수 이름           예) "Material.BaseColor"
    size_t       BufferOffset;        // Material CPU 버퍼 안의 절대 오프셋 (= cbuffer 시작 + 변수 오프셋)
    unsigned int Components;          // float 개수 1~4      (float=1, float2=2, float3=3, float4=4)
    unsigned int ArrayCount;          // 배열 길이 (배열이 아니면 1)
    size_t       ArrayStride;         // 배열 요소 간격 (배열이 아니면 0, 배열이면 16 byte)
};

struct FPReflectionResourceInfo       // 텍스처 변수 1개 (배열이면 요소마다 1개)
{
    std::string  Name;                // "TexDiff" 또는 배열 요소 "Tex[2]"
    std::string  AssetName;           // 연결된 텍스처 에셋 이름 (JSON Textures[].Asset / SetNamedTexture가 채움)
    FPTextureType TextureType;        // Texture2D / Texture2DArray / CubeMap (RenderTarget · DepthStencil 텍스처 포함)
    unsigned int Slot;                // register(t#)
    unsigned int BindCount;           // 배열 길이 (배열이 아니면 1)
};

struct FPReflectionSamplerInfo        // 샘플러 변수 1개 (배열이면 요소마다 1개)
{
    std::string  Name;                // "Smpler" 또는 "Smp[1]"
    std::string SamplerType;          // SamplerState 에셋 이름. 기본값 "Filter_Tri_Linear_Sampler_CLAMP"
    unsigned int Slot;                // register(s#)
    unsigned int BindCount;
};

struct FPShaderReflectionData { std::vector<FPReflectionParameterInfo> Parameters;
                                std::vector<FPReflectionResourceInfo>  Resources;
                                std::vector<FPReflectionSamplerInfo>   Samplers; };   // FPMaterial::ReflectionData
```

리플렉션 결과는 **Material 인스턴스마다 하나씩** `FPMaterial::ReflectionData`에 저장되고, 그와 함께 Material의 **VS · PS CPU 상수 버퍼**(`VertexConstantBuffer` / `PixelConstantBuffer`, `FPConstantBufferRenderData`)가 cbuffer 크기만큼 만들어집니다.

#### 2. 전체 흐름 — `FPAssetManager::MakeMaterial`

```mermaid
sequenceDiagram
    participant SM as GetStaticMesh
    participant AM as FPAssetManager::MakeMaterial
    participant RD as RenderingDevice::ReflectionShader
    participant D3D as D3DReflect
    participant M as FPMaterial

    SM->>AM: MakeMaterial(MaterialName)
    AM->>AM: FPMaterialData 조회 (없으면 DefaultPBRMaterial)
    AM->>AM: VS · PS 바이트코드(blob) 조회 - AllAssetDataCreate가 미리 컴파일 결과를 로드해 둠
    AM->>AM: ManagedCBs = JSON Parameters의 (Type, ConstantBuffer) 집합
    AM->>RD: ReflectionShader(VSCode, PSCode, ManagedCBs, &Reflection, &VSBuf, &PSBuf)
    loop 단계 0 = VS, 단계 1 = PS
        RD->>D3D: D3DReflect(바이트코드)
        D3D-->>RD: 바인딩된 리소스 목록 (cbuffer · texture · sampler)
        RD->>RD: cbuffer → ManagedCBs에 있으면 변수 레이아웃 수집
        RD->>RD: PS texture · sampler → Resources / Samplers 수집
    end
    RD->>RD: ManagedCBs 중 셰이더에서 못 찾은 것이 있으면 실패
    RD-->>AM: FPShaderReflectionData + VS/PS 버퍼 (성공 시에만 교체)
    AM->>M: SetParameter(...) × Parameters[]
    AM->>M: SetNamedTexture(...) × Textures[]
    AM->>M: SetNamedSampler(...) × Samplers[]
    AM-->>SM: FPMaterial* (하나라도 실패하면 delete 후 nullptr)
```

리플렉션은 **게임 중 매 프레임이 아니라 Material을 만드는 시점에 한 번**만 수행됩니다. 렌더링할 때는 이미 계산된 오프셋과 슬롯을 사용합니다.

> [!NOTE]
> `MakeMaterial`은 2번째 인자 `bool bPostProcess = false`도 받습니다. `true`면 위 "VS · PS 바이트코드 조회" 단계에서 `FPMaterialData.VertexShader`(JSON 값)를 무시하고 **항상 `"DefaultQuad2DVertexShader"`**의 바이트코드를 씁니다. `FPCameraComponent::SetPostProcessMaterial`이 이 값을 `true`로 호출합니다 ([PostProcess](#postprocess-camera-단위)).

#### 3. cbuffer 수집 — `ReflectionShader`

각 단계(VS → PS)마다 다음을 합니다.

| 단계 | 동작 |
|---|---|
| ① | `D3DReflect`로 `ID3D11ShaderReflection`을 얻고 `D3D11_SHADER_DESC::BoundResources`개의 바인딩을 순회 |
| ② | 바인딩이 **cbuffer**(`D3D_SIT_CBUFFER`)이고 `(단계, 이름)`이 `ManagedCBs`에 **있는 것만** 처리 — 없는 cbuffer(Object `b0`, ViewPort `b1`, Light `b2` 등 엔진이 직접 채우는 것)는 건너뜀 |
| ③ | `D3D11_SHADER_BUFFER_DESC`로 크기 검사: **0보다 크고, 16의 배수이며, 9232 byte 이하**여야 함 |
| ④ | 해당 단계의 CPU 버퍼 뒤에 `CBDesc.Size`만큼 0으로 채워 늘리고, `FPConstantBufferInfo { Slot = BindPoint, Offset = 시작 위치, Size }`를 기록 → 이후 렌더링 때 **`BindPoint`(= `register(b#)`)가 그대로 갱신 슬롯**이 됨 |
| ⑤ | cbuffer의 변수를 하나씩 `AppendMaterialParameter`로 분석해 `Parameters`에 추가. 하나도 추가되지 않으면 실패 |
| ⑥ | 같은 단계에 managed cbuffer가 여러 개면 CPU 버퍼에 **차례로 이어 붙임** (예: `[MaterialConstBuffer 64 byte][PulseConstBuffer 48 byte]`). 각 변수의 `BufferOffset`은 이 이어 붙인 버퍼 안의 절대 위치 |
| ⑦ | PS이면서 텍스처 · 샘플러 바인딩이면 `Resources` / `Samplers`에 추가 |
| ⑧ | 모든 단계가 끝난 뒤 `ManagedCBs`에 적혀 있는데 셰이더에서 찾지 못한 항목이 있으면 `E_FAIL` |

최종 결과는 **모든 검사를 통과했을 때만** Material에 반영됩니다 (중간에 실패하면 이전 값은 그대로).

#### 4. 변수 분석 — `AppendMaterialParameter`

```
cbuffer MaterialConstBuffer : register(b3)
{
    MATERIAL Material;          // struct { float4 BaseColor; float4 Diffuse; float4 Ambient; float4 Emissive; }
};
```

| 변수 종류 | 처리 |
|---|---|
| **구조체** (`D3D_SVC_STRUCT`) | 멤버마다 재귀 호출. 이름은 `부모.자식`으로 이어 붙이고(`Material.BaseColor`), 오프셋은 `부모 오프셋 + 멤버 오프셋`. **구조체 배열**(`Elements != 0`)은 지원하지 않아 실패 |
| **스칼라 · 벡터** (`D3D_SVC_SCALAR` / `VECTOR`, 타입 `float`, 행 1, 열 1~4) | `Components = 열 개수`로 기록. `ArrayCount` = 배열 길이(배열이 아니면 1), `ArrayStride` = 배열이면 **16 byte**(HLSL은 상수 버퍼 배열 요소를 16 byte 경계에 둠), 아니면 0 |
| 그 밖 (행렬 · `int` · `uint` · `bool` · `double`) | `MaterialConstBuffer가 지원하지 않는 Parameter` — **그 cbuffer 전체가 실패** |
| 범위 검사 | 변수의 시작 + 크기가 cbuffer 크기를 넘으면 실패. 배열은 마지막 요소까지 들어가는지도 검사 |
| 중복 검사 | 같은 `(단계, cbuffer, 변수 이름)`이 이미 있으면 실패 |

`BufferOffset`은 `cbuffer 시작(CPU 버퍼 안) + 변수의 cbuffer 내 오프셋`입니다. 요소 `i`의 위치는 `GetConstantBufferOffset`이 다음과 같이 계산합니다.

```
ArrayStride == 0 (배열 아님) : 오프셋 = BufferOffset                (ArrayIndex는 0만 허용)
ArrayStride  > 0 (배열)     : 오프셋 = BufferOffset + ArrayIndex × ArrayStride   (ArrayStride ≥ Components × 4, 버퍼 범위 안)
```

HLSL 패킹의 예 (`float4`보다 작은 변수는 같은 16 byte 칸을 공유):

```hlsl
cbuffer PulseConstBuffer : register(b4)
{
    float4 TintColor;      // 오프셋  0, Components 4
    float  Speed;          // 오프셋 16, Components 1   ┐ 같은 16 byte 칸
    float2 UVScroll;       // 오프셋 20, Components 2   ┘ (Speed 뒤에 이어서 들어감)
    float  Weights[3];     // 오프셋 32, Components 1, ArrayCount 3, ArrayStride 16  → 요소는 32 / 48 / 64
};                         // cbuffer 크기 = 80 (16의 배수로 올림)
```

배열의 요소 사이는 항상 16 byte 간격이므로 `float Weights[3]`도 실제로는 `3 × 16`을 차지합니다. 값을 넘길 때는 `SetParameter(..., "Weights", {w0, w1, w2})`처럼 **요소 값만 이어서** 전달하고, 패딩은 엔진이 건너뜁니다.

#### 5. 텍스처 · 샘플러 수집

| 항목 | 처리 |
|---|---|
| 대상 | **PS 단계만** (`D3D_SIT_TEXTURE`, `D3D_SIT_SAMPLER`). VS의 텍스처 · 샘플러는 수집하지 않음 |
| 슬롯 검사 | `BindCount ≠ 0`이고 `BindPoint + BindCount`가 텍스처는 **128**, 샘플러는 **16**을 넘지 않아야 함 |
| 텍스처 타입 | `D3D_SRV_DIMENSION_TEXTURE2D` → `Texture2D`, `…TEXTURE2DARRAY` → `Texture2DArray`, `…TEXTURECUBE` → `CubeMap`. 그 밖의 타입(`Texture3D`, `Texture2DMS` 등)은 **실패** |
| 배열 | `Texture2D Tex[4]` → `Tex[0]`, `Tex[1]`, `Tex[2]`, `Tex[3]` 네 항목(슬롯 `BindPoint + i`). 샘플러 배열도 같은 방식 |
| 중복 | 같은 이름 또는 같은 슬롯이 이미 있으면 실패 |
| 초기 상태 | `AssetName`은 빈 문자열, `SamplerType`은 `Filter_Tri_Linear_Sampler_CLAMP`. 이후 `SetNamedTexture` / `SetNamedSampler`가 채움 |

#### 6. 값 채우기 — `SetParameter` · `SetNamedTexture` · `SetNamedSampler`

| 함수 | 동작 |
|---|---|
| `SetParameter(Type, CB, 변수, 값들)` | `Parameters`에서 `(Type, CB, 변수)`가 일치하는 항목을 찾고, **값 개수가 `Components × ArrayCount`와 같은지** 확인한 뒤 모든 요소의 오프셋이 버퍼 범위 안인지 먼저 검사하고, 통과하면 요소마다 `Components × 4` byte를 `memcpy`. 못 찾거나 어긋나면 `false`(버퍼는 바뀌지 않음) |
| `SetParameterElement(…, ArrayIndex, 값들)` | 배열 변수의 한 요소만 쓰기. 값 개수는 `Components`와 같아야 하고 `ArrayStride`가 0(배열 아님)이면 `false` |
| `GetParameter` / `GetParameterElement` | 같은 방식으로 읽어서 패딩을 뺀 `float` 목록으로 돌려줌 |
| `SetNamedTexture(…, HLSL이름, 에셋, TextureType, ArrayIndex)` | `Resources`에서 이름이 `HLSL이름[ArrayIndex]`이거나(ArrayIndex == 0이면 `HLSL이름`) 인 항목을 찾아 `TextureType`이 같고 슬롯이 128 미만이면 `AssetName`을 저장 |
| `SetNamedSampler(…, HLSL이름, SamplerType, ArrayIndex)` | PS이고 `SamplerType`(문자열)이 비어 있지 않을 때(존재하는 에셋인지는 확인하지 않음), `Samplers`에서 같은 방식으로 이름을 찾아 `SamplerType` 저장 |

값은 **Material의 CPU 버퍼**에만 기록됩니다. `MakeMaterial`은 JSON의 `Parameters` · `Textures` · `Samplers`를 위 함수들로 순서대로 적용하며, 하나라도 `false`이면 `delete Material` 후 `nullptr`을 돌려줍니다 (텍스처는 `HasTextureData` / `HasTextureArrayData`로 에셋 존재도 먼저 확인).

#### 7. 렌더링 시 사용

```mermaid
flowchart LR
    SM["FPStaticMeshComponent::SetRenderItemData"] -->|"포인터 연결"| RI["RenderProxy<br/>VertexConstBuffer · PixelConstBuffer<br/>Resources · Samplers"]
    RI -->|"CreateMeshRenderList<br/>매 프레임 값 복사"| MI["MeshRenderItem<br/>(CPU 버퍼 사본 + 목록 사본)"]
    MI -->|"+ Light 블록 AddConstantBuffer(슬롯 2)"| P["MeshRenderPass"]
    P -->|"FPConstantBufferInfo.Slot = register(b#)<br/>Map/memcpy(Offset, Size)"| CB["VS/PS 상수 버퍼 b#"]
    P -->|"Resources: Slot = register(t#)"| SRV["PSSetShaderResources"]
    P -->|"Samplers: Slot = register(s#)"| SMP["PSSetSamplers"]
```

- 상수 버퍼는 `FPConstantBufferInfo { Slot, Offset, Size }` 목록을 따라 **Material CPU 버퍼의 `[Offset, Offset+Size)`를 GPU 버퍼 `b(Slot)`에 통째로 복사**합니다. `SetParameter`가 바꾼 값은 다음 `CreateMeshRenderList`에서 복사되어 그 프레임에 반영됩니다.
- 텍스처는 `Resources` 항목마다 `TextureType`에 따라 `GetTextureData(AssetName)` 또는 `GetTextureArrayData(AssetName)`로 SRV를 얻어 `Slot`에 바인딩합니다. `AssetName`이 비어 있으면 null SRV가 바인딩됩니다.
- 샘플러는 `Samplers` 항목마다 `SamplerType`에 해당하는 샘플러 상태를 `Slot`에 바인딩합니다.

#### 8. 실패 지점 요약

| 증상 (콘솔 메시지의 요지) | 원인 |
|---|---|
| `Shader Reflection Fail!` | 바이트코드가 잘못됐거나 `D3DReflect` 실패 |
| `MaterialConstBuffer가 지원하지 않는 Parameter: …` | cbuffer 안에 `float` 계열이 아닌 변수(행렬 · `int` · `bool` …) |
| `…크기가 유효하지 않음` | cbuffer 크기가 0이거나 16의 배수가 아니거나 9232 초과 |
| `MaterialConstBuffer가 포함하는 Parameter가 없음` | JSON에 적은 cbuffer에 변수가 하나도 없음 |
| `등록된 셰이더에서 찾을 수 없음` | JSON `ConstantBuffer` 이름이 해당 단계 셰이더에 없음 |
| `중복 Parameter` / `Texture 이름 또는 슬롯 중복` / `Sampler 이름 또는 슬롯 중복` | 같은 이름 · 슬롯이 둘 이상 |
| `지원하지 않는 텍스처 타입` | `Texture2D` / `Texture2DArray` / `TextureCube` 외의 SRV |
| `Material parameter missing/type mismatch: CB.Name` | JSON 변수 이름이 셰이더에 없거나 값 개수가 `Components × ArrayCount`와 다름 |
| `Material texture asset not loaded: 이름` | `Textures[].Asset`이 아직 로드되지 않음 (로드 순서 확인) |
| `Material texture failed` / `Material sampler failed` | HLSL 변수 이름이 없거나, 타입 불일치 또는 슬롯 범위 초과 |

모든 경우 Material 생성이 `nullptr`로 끝나므로 StaticMesh에 Material이 붙지 않습니다. 메시지에 나온 **이름과 HLSL 선언을 한 글자씩 대조**하는 것이 가장 빠른 해결 방법입니다.

#### 9. 설계상 제약

- 리플렉션 대상은 **JSON에 적은 cbuffer뿐**이므로, 엔진이 관리하는 Object(`b0`) · ViewPort(`b1`) · Light(`b2`)와 Material cbuffer의 `register(b#)`가 겹치지 않게 선언해야 합니다.
- 슬롯은 **절대 번호**이므로 같은 슬롯을 쓰는 서로 다른 Material cbuffer가 한 셰이더 안에 있으면 안 됩니다 (VS와 PS는 서로 다른 번호 체계라 같은 번호를 써도 됩니다).
- Material 인스턴스마다 리플렉션을 **다시 수행**하고 CPU 버퍼 · `ReflectionData`를 따로 가집니다. 같은 JSON에서 여러 메시를 만들면 그만큼 반복됩니다 (`GetStaticMesh`가 불릴 때마다).
- 컴파일러가 사용하지 않는 변수를 제거하면 리플렉션에도 나타나지 않습니다. 그 변수를 JSON에서 지정하면 `Material parameter missing`이 되므로, 쓰지 않는 변수는 HLSL과 JSON 양쪽에서 함께 지웁니다.

### Legacy 렌더러

`Renderers/Legacy/`에는 DX11 렌더러 이전 단계의 구현이 보존되어 있습니다 (현재 솔루션에는 포함되지 않음).

| 폴더 | 내용 |
|---|---|
| `FPRHI/` | `FPRHI`, `FPRHIDevice`, `FPRHIVertexBuffer` 추상 인터페이스 (DX9 스타일 API) |
| `GDI/` | GDI 백엔드 |
| `DirectX/` | `DXRHI` 백엔드 |
| `Mia/`, `MIARHI/` | 소프트웨어 렌더러 MIA와 RHI 어댑터 |
| `DOHWA/`, `DOHWARHI/` | 소프트웨어 렌더러 DOHWA(圖畵署)와 RHI 어댑터 |
| `Legacy_Renderer.h/.cpp` | FPRHI를 사용하는 렌더러 |

---

## 🔊 Audio 시스템 (FMOD)

[FMOD Core API](https://www.fmod.com/)로 소리를 재생합니다. 라이브러리는 `Engine/ForestPearlEngine/Libraries/FMOD`(`inc/`, `lib/x64/`)에 들어 있습니다.

```mermaid
flowchart LR
    GI["FPGameInstance::Tick"] --> W["World Tick<br/>(AudioComponent 속성 변경)"]
    W --> U["FPAudioSystem::Update(DeltaTime)"]
    U --> L["UpdateListener<br/>활성 카메라 위치 · 방향 · 속도"]
    L --> S["UpdateAudioSources<br/>공간음 Channel의 3D 위치 갱신"]
    S --> C["재생이 끝난 Channel 정리"]
    C --> F["FMOD::System::update"]
```

| 구성 | 설명 |
|---|---|
| `FPAudioSystem` (SubSystem, `GetAudioSystem()`) | `Initialize()`(FMOD `System_Create` + `init(512, FMOD_INIT_NORMAL)`)는 `PreInitialize()`에서 에셋 생성보다 먼저, `Finalize()`(재생 중 Channel 정지 후 `release`)는 GameInstance `Finalize()` 뒤에 호출됩니다. 초기화에 실패하면 이후 호출은 모두 무시됩니다. 컴포넌트마다 **Channel 1개**(`ActiveChannels`)를 관리하며 `PlaySound` · `StopSound` · `PauseSound` · `ResumeSound` · `IsPlaying` · `IsPaused` · `UpdateSoundProperties`를 제공합니다 |
| 리스너 | **`CameraList`의 첫 번째 활성 카메라**의 위치 · Forward · Up과, 이전 프레임 위치로 구한 속도(`PreviousListenerLocation`)를 사용합니다. 활성 카메라가 없으면 그 프레임의 리스너 갱신을 건너뜁니다(다음 프레임에 다시 탐색) |
| `FPAudioComponent` | `FPSceneComponent` 상속. `SetSound(이름)` · `Play` · `Stop` · `Pause` · `Resume`, `SetLoop` · `SetAutoPlay` · `SetSpatial` · `SetVolume`(기본 1.0) · `SetPitch`(기본 1.0) · `SetAudioRadius`(기본 1.0) · `SetFalloffDistance`(기본 30.0) · `SetAttenuationModel`(기본 `Linear`). 재생 중에 속성을 바꾸면 Channel에 즉시 반영됩니다. `Play()`는 재생 중이어도 기존 Channel을 멈추고 처음부터 다시 재생합니다 |
| 거리 감쇠 | `FPAudioAttenuationModel` — `Linear` · `LinearSquare` · `Inverse` · `InverseTapered` · `Custom`. FMOD 최소 거리 = `AudioRadius`(이 안에서는 감쇠 없음), 최대 거리 = `AudioRadius + FalloffDistance`. 모델은 FMOD Rolloff 모드(`ToFMODRolloffMode`)로 변환돼 두 거리 사이를 줄입니다 |
| 2D / 3D | `SetSpatial(false)`면 위치와 무관한 2D(배경음 등), `true`(기본)면 컴포넌트 월드 위치 기준 3D |

**Sound JSON 에셋** — `Assets/Sound/*.json`(설명) + `Assets/SoundResource/*`(원본 파일). `FPAssetLoader::LoadSound(file, owner)`로 읽고, `FPAssetManager`가 보관(`GetSoundData` · `HasSoundData` · `ReleaseSoundData`)합니다. 해제 전에는 그 Sound를 쓰는 Channel을 모두 정지합니다(`StopChannelsUsingSound`).

```json
// Assets/Sound/Cannon1.json
{
  "Name": "Cannon1",
  "Path": "Cannon1.mp3",
  "Streaming": false,
  "Spatial": true
}
```

```cpp
// 게임 프로젝트
AssetLoader->LoadSound("Cannon1.json", AssetOwner::User);   // LoadAssets()에서

FPAudioComponent* Audio = new FPAudioComponent(this);       // Actor::Initialize()에서
Audio->SetupAttachment(RootComponent);
Audio->SetSound("Cannon1");
Audio->SetFalloffDistance(60.0f);
Audio->Play();
```

| 빌드 | 내용 |
|---|---|
| Include | 엔진 · Runner 모두 `$(SolutionDir)Engine/ForestPearlEngine/Libraries/FMOD/inc` |
| 링크 | Runner: Debug `fmodL_vc.lib`, Release `fmod_vc.lib` (라이브러리 폴더 `Libraries\FMOD\lib\x64`) |
| DLL | Runner의 PostBuild가 Debug는 `fmodL.dll`, Release는 `fmod.dll`을 `$(OutDir)`로 복사합니다. 패키징된 exe 옆에도 DLL이 있어야 실행됩니다 |

> [!NOTE]
> FMOD는 별도 라이선스가 적용됩니다. 배포 전에 FMOD 라이선스 조건을 확인하세요. 이 절은 소스를 읽고 정리한 것이며 소리 재생은 실행으로 확인하지 못했습니다.

---

## 🎮 Input 시스템

Unreal Engine의 Enhanced Input과 비슷한 **Mapping Context → Input Action → Binding** 구조입니다.

```mermaid
flowchart LR
    subgraph DEVICE["장치"]
        K["키보드 / 마우스<br/>WM_INPUT"]
        P["게임패드<br/>XInputGetState"]
    end
    subgraph SYS["FPInputSystem"]
        H["HandleRawInput"]
        T["TickInputSystem"]
        QU["InputQueue<br/>FKeyInputInfo"]
    end
    subgraph COMP["FPInputComponent - Controller 소유"]
        IMC["FPInputMappingContext<br/>Key → IA 이름 + Modifier"]
        IA["FPInputAction<br/>바인딩 목록"]
    end
    K --> H --> QU
    P --> T --> QU
    QU -->|"ProcessInputTick"| IMC --> IA
    IA -->|"Possess 필터"| F["Pawn / Controller<br/>멤버 함수 호출"]
```

### 1. 수집 — `FPInputSystem`

| 장치 | 수집 방식 | 발생 이벤트 |
|---|---|---|
| 키보드 | `WM_INPUT` → `HandleKeyboardInput` | 상태 변화 시 `Down` / `Up`. 운영체제 키 반복 입력은 무시 |
| 키보드(누르고 있음) | `TickInputSystem` | `Pressed` 바인딩이 있는 키에 한해 매 프레임 `Pressed` 생성 |
| 마우스 | `WM_INPUT` → `HandleMouseInput` | 좌/우 버튼 `Down` · `Up`, 휠 버튼 `Down` · `Up`. 값은 커서 위치를 **현재 클라이언트 영역 크기**(`FPGameProjectSetting::GetDisplayWidth/Height`, `WM_SIZE`마다 갱신)의 중앙 기준 −1~1(Y는 위쪽이 +)로 정규화한 `X`, `Y`(크기가 0이면 0). 예전에는 800×600 고정이었습니다. **휠 · 이동은 아래 커스텀 키 코드**로 `Pressed` 이벤트 생성 |
| 게임패드 | `TickInputSystem` → `HandleGamepadInput` | 0번 컨트롤러. 버튼 `Down` / `Pressed` / `Up`, 스틱·트리거는 `Pressed` |

**마우스 커스텀 키 코드 (`CUSTOM_MOUSE_INPUT`)** — 휠 · 이동은 표준 `VK_` 코드가 없어 게임패드처럼 `0x100` 이상의 커스텀 `VKey`로 식별합니다.

| 코드 | 이름 | 값 |
|:-:|---|---|
| `0x0112` | `MOUSE_WHEEL` (세로 휠) | `Y` = `Float` = 휠 델타 ÷ 120 (위로 +, 아래로 −) |
| `0x0113` | `MOUSE_HWHEEL` (가로 휠) | `X` = `Float` = 휠 델타 ÷ 120 |
| `0x0114` | `MOUSE_MOVE` (마우스 이동) | `X`, `Y` = 이번 입력의 상대 이동량(픽셀). 절대좌표 장치는 직전 좌표와의 차이 |

휠 · 이동 이벤트는 항상 `EKeyState::Pressed`로 큐에 쌓이므로 `Pressed`로 바인딩합니다. 예: `AddMappingKey("IA_ZoomCamera", static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_WHEEL), …)`.

모든 이벤트는 하나의 구조체로 큐에 쌓입니다.

```cpp
struct FKeyInputInfo
{
    USHORT      VKey;        // 가상 키 코드 (게임패드는 0x100 이상)
    EKeyState   KeyState;    // None / Down / Pressed / Up
    FInputValue InputValue;  // X, Y, Z, bBool, Float
};
```

**게임패드 키 코드 (`XBOX_GAMEPAD`)**

| 코드 | 이름 | 값 |
|:-:|---|---|
| `0x100` | `GAMEPAD_LSTICK` | `X`, `Y` = −1 ~ 1 (데드존 0.1) |
| `0x101` | `GAMEPAD_RSTICK` | `X`, `Y` = −1 ~ 1 (데드존 0.1) |
| `0x102` ~ `0x105` | `GAMEPAD_A` / `B` / `X` / `Y` | `X` = 1 |
| `0x106` / `0x107` | `GAMEPAD_LEFT_SHOULDER` / `RIGHT_SHOULDER` | `X` = 1 |
| `0x108` / `0x109` | `GAMEPAD_START` / `BACK` | `X` = 1 |
| `0x10A` ~ `0x10D` | `GAMEPAD_DPAD_UP` / `DOWN` / `LEFT` / `RIGHT` | `X` = 1 |
| `0x10E` / `0x10F` | `GAMEPAD_LEFT_THUMB` / `RIGHT_THUMB` (스틱 클릭) | `X` = 1 |
| `0x110` / `0x111` | `GAMEPAD_LEFT_TRIGER` / `RIGHT_TRIGER` | `X` = 0 ~ 1 (임계값 초과 시) |

### 2. 매핑 — `FPInputMappingContext`

키 하나를 Input Action 이름과 Modifier에 연결합니다.

```cpp
GetInputComponent().AddMappingKey("IA_Move", 'W', { ESwizzle::YZX, ENegative::Positive });
```

| Modifier | 값 | 효과 |
|---|---|---|
| `ESwizzle` | `XYZ` | 그대로 |
| | `YZX` | `X → Y`, `Y → Z`, `Z → X` (1축 키 입력을 Y축 값으로 사용) |
| | `ZXY` | `X → Z`, `Y → X`, `Z → Y` |
| `ENegative` | `Positive` / `Negative` | `Negative`이면 값에 −1을 곱함 |

- 여러 키를 하나의 Input Action에 매핑할 수 있습니다 (예: W·A·S·D → `IA_Move`).
- **키 하나는 하나의 Input Action에만** 매핑됩니다. 같은 키를 다시 매핑하면 먼저 등록한 매핑이 유지됩니다.

### 3. 바인딩 — `FPInputAction`

```cpp
Controller->GetInputComponent().BindMethod(
    "IA_Move",            // Input Action 이름
    this,                 // 대상 객체
    EKeyState::Pressed,   // 호출 조건: Down / Pressed / Up
    &Player::Move);       // void (T::*)(FInputValue)
```

- 하나의 Input Action에 여러 객체의 함수를 바인딩할 수 있습니다.
- `Pressed`로 처음 바인딩하는 순간, 해당 Action에 매핑된 키들이 "누름 감시 목록"에 등록됩니다. **매핑(`AddMappingKey`)을 바인딩보다 먼저** 해야 합니다.

### 4. 처리 — `FPInputComponent::ProcessInputTick`

매 프레임 `FPAController::Tick()`에서 큐를 비우며 이벤트마다 다음을 수행합니다.

1. `VKey`로 Mapping Context 검색 → Input Action 이름 + Modifier
2. Input Action의 바인딩 순회
3. **Possess 필터** — 바인딩 대상이 *현재 Possess 중인 Pawn* 또는 *Controller 자신*일 때만 통과
4. `KeyState`가 바인딩의 호출 조건과 같을 때만 통과
5. Modifier(Negative → Swizzle) 적용 후 함수 호출

### 5. Possess

```cpp
Controller->Possess(Pawn);     // 이전 Pawn은 자동으로 UnPossess
Controller->UnPossess();
FPPawn* Pawn = Controller->GetPawn();
```

여러 Pawn이 같은 Input Action에 바인딩되어 있어도 **Possess 중인 Pawn만** 입력을 받습니다.
`AddControllerYawInput / PitchInput / RollInput`으로 누적한 Controller 회전은 `bUsePawnControlRotation = true`인 SpringArm이 사용합니다.

---

## 📦 Assets 구조

### 에셋 루트

에셋은 **엔진 에셋**과 **게임 에셋** 두 루트로 나뉘며, 로딩 함수의 `AssetOwner` 인자로 구분합니다.

| 구성 | 게임 에셋 루트 (`AssetOwner::User`) | 엔진 에셋 루트 (`AssetOwner::Engine`) | 컴파일된 셰이더 |
|---|---|---|---|
| Debug | `../../Games/Release_Game/<프로젝트명>/Assets` | `../../Engine/ForestPearlEngine/Assets` | `<루트>/ShaderResource/bin/` |
| Release | `Assets` (exe 옆) | `Assets` (exe 옆) | `<루트>/ShaderResource/` |

Debug 경로는 작업 디렉터리(`Runners/Runner`) 기준 상대 경로이고, **Release 경로는 작업 디렉터리가 아니라 exe가 있는 폴더 기준**(`FPPathManager::GetExecutableDirectory()`, `GetModuleFileNameW`)이라 다른 폴더에서 exe를 실행해도 `Assets`를 찾습니다. `<프로젝트명>`은 `FPPathManager::Get().Initialize("Tri_World")`로 지정합니다.

### 폴더 규칙

```text
Assets/
├── GameProject.json                      ProjectName · StartLevel · GameSetting(창 크기 · MSAA · AF · 전체화면) (게임 에셋 루트 고정, `AssetOwner` 구분 없음)
├── Font/          *.sfont               DirectXTK SpriteFont (굴림9k.sfont 필수)
├── Level/         *.json                레벨 = GameMode + Actor 배치
├── Model/         <모델>/*.fbx          원본 메시 (StaticMesh JSON이 Name/NodeName으로 참조)
├── StaticMesh/    *_StaticMesh.json     메시 + Topology + Socket + Material(참조)
├── Material/      *_Material.json       기본 Material + *_MaterialInstance.json (색 + 텍스처 배열)
├── Texture/       *.json                텍스처 정의 (이미지 경로 + 로드 방식)
├── TextureResource/ *.dds *.bmp …       이미지 원본 (DxTex로 DDS 변환 가능)
├── Sound/         *.json                Sound 정의 (Name · Path · Streaming · Spatial) — [Audio 시스템](#-audio-시스템-fmod)
├── SoundResource/ *.mp3 *.wav …         소리 원본 (FMOD가 읽는 파일, Sound JSON의 `Path`가 이 폴더 기준)
├── RasterizerState/ *.json              Rasterizer State (FillMode · CullMode · FrontCounterClockwise …)
├── SamplerState/  *.json                SamplerState (Filter · AddressU/V/W · ComparisonFunc · BorderColor · MaxAnisotropy …)
├── Shader/        *.json                셰이더 등록 정보 (Name · Path · InputLayout)
└── ShaderResource/ *.vsh *.psh *.hlsli  HLSL 소스
    └── bin/       *.vso *.pso           컴파일 결과 (빌드 시 생성)
```

| 로더 함수 | 기준 폴더 | 예 |
|---|---|---|
| `LoadGameProject(file)` | `Assets/` (게임 에셋 루트) | `"GameProject.json"`. `AssetOwner` 인자가 없고 항상 게임 에셋 루트에서 읽음. `RegistProjectName()`에서 다른 `Load*()`보다 먼저 호출. GameSetting · Level 목록 · StartLevel을 한 번에 등록 ([GameSetting](#gamesetting) · [GameProject JSON](#1-gameproject-json) 참고) |
| `LoadStaticMesh(file, owner)` | `StaticMesh/` | `"Tree_StaticMesh.json"` (FBX는 JSON의 `NodeName`으로 `AllAssetDataCreate()`가 자동으로 찾아 로드) |
| `LoadMaterial(file, owner)` | `Material/` | `"hair.002_Material.json"` ([Material JSON](#material-json)) |
| `LoadLevelData(name, file, owner)` | `Level/` | `"TriWorld", "TriWorld.json"` |
| `LoadTexture(file, owner)` | `Texture/`(JSON) → `TextureResource/`(이미지, `AllAssetDataCreate()`가 로드) | `"Checker_dds.json"` |
| `LoadSound(file, owner)` | `Sound/`(JSON) → `SoundResource/`(원본, `AllAssetDataCreate()`가 FMOD `Sound`로 생성) | `"Cannon1.json"` ([Audio 시스템](#-audio-시스템-fmod)) |
| `LoadVertexShader(file, owner)` / `LoadPixelShader(file, owner)` | `Shader/`(JSON) → `ShaderResource/bin/`(컴파일된 `.vso` / `.pso`) | `"TerrainVertexShader.json"` ([셰이더 JSON](#셰이더-json)) |

> FBX를 직접 가리키는 로더 함수는 더 이상 없습니다. `FPAssetManager::LoadFbxData(FPStaticMeshData&)`가 **내부용**(비공개)으로 바뀌어, `AllAssetDataCreate()`가 로드된 StaticMesh 설명 데이터마다 자동으로 호출합니다.

### GameSetting

다른 `Load*()`보다 먼저, `RegistProjectName()`에서 `FPAssetLoader::LoadGameProject("GameProject.json")`으로 읽습니다. GameSetting은 이 JSON의 `GameSetting` 항목이고, 같은 파일에 ProjectName · StartLevel도 함께 들어 있습니다 (Level 목록은 `GameAssets.json`의 `Levels`) ([GameProject JSON](#1-gameproject-json)). `AssetOwner`가 없고 항상 게임 에셋 루트(`Assets/`)에서 찾습니다. 예전 `LoadGameSetting("GameSetting.json")`(`Assets/GameSetting/`)도 같은 형식을 읽도록 남아 있습니다.

```json
// GameSetting 항목의 형식 (Tri_World). GameProject.json에서는 이 객체 안의 "GameSetting" 값으로 들어감
{
  "GameSetting": {
    "GameName": "Tri_World",
    "Graphics": {
      "MSAA": 4,
      "AnisotropicFiltering": 16,
      "VSync": true,
      "Hz": 60,
      "Resolution": {
        "Width": 960,
        "Height": 600
      },
      "FullScreen": false
    }
  }
}
```

| 키 | 설명 |
|---|---|
| `GameName` | 창 클래스/타이틀로 쓰임 (`FPGameProjectSetting::WinClassName` / `WinName`) |
| `Graphics.MSAA` | 스왑체인·깊이버퍼 `SampleDesc.Count`. **짝수이고 8 이하**가 아니면 `1`(AA off)로 대체 |
| `Graphics.AnisotropicFiltering` | `RenderingDevice::SetAF()`로 `dwAF`에 저장되지만 **현재 아무 샘플러에도 반영되지 않습니다**(Sampler가 JSON 에셋이 되면서 `dwAF`를 읽는 코드가 사라짐). **짝수이고 16 이하**가 아니면 `1`로 대체 |
| `Graphics.VSync` *(신규)* | `RenderingDevice::SetVSync()`에 전달 → `SwapChain->Present(IsVSync ? 1 : 0, 0)`의 SyncInterval |
| `Graphics.Hz` *(신규)* | `RenderingDevice::SetHz()`. 현재는 값만 보관하며 SwapChain 생성 시 refresh rate로 직접 쓰이진 않음 |
| `Graphics.Resolution.Width` / `Height` | 창 크기(`WinWidth` / `WinHeight`), `DisplayAspect` 계산에도 사용 |
| `Graphics.FullScreen` | 전체화면 여부 (`FPGameProjectSetting::FullScreen`). `true`이면 주 모니터를 덮는 **테두리 없는 창**으로 실행되며 `Resolution`은 무시되고 모니터 해상도를 사용 |
| `Input.ShowCursor` *(선택)* | 창 클라이언트 영역 위에서 마우스 커서를 보여줄지 여부 (`FPGameProjectSetting::bShowCursor`). **항목이 없으면 `true`**. `WndProc`의 `WM_SETCURSOR`가 이 값으로 커서를 표시/숨김 처리하며, 런타임에는 `FPGameProjectSetting::SetShowCursor(bool)`로 바꿀 수 있음 |

> [!NOTE]
> `FPGameProjectSetting::SyncGameSettingData()`가 `DisplayWidth/Height · MSAA · AF · FullScreen · VSync · Hz · ShowCursor`의 현재 값을 다시 `FPGameSettingData`로 되돌려 씁니다. `Renderer::ResizeRenderTarget()`이 리사이즈 뒤 이 함수를 호출해, 창 크기 변경이 메모리 상의 설정 데이터에도 반영되도록 합니다(파일에 다시 저장하지는 않음).

```mermaid
flowchart LR
    GSJ["GameProject.json<br/>(GameSetting 항목)"] -->|"LoadGameProject"| GSD["FPAssetManager<br/>FPGameSettingData"]
    GSD -->|"GetGameSettingData"| PS["FPGameProjectSetting::ProjectSetting()<br/>창 크기 · MSAA · AF · FullScreen"]
    PS -->|"GetMSAA / GetAF"| RD["RenderingDevice::SetMSAA / SetAF<br/>(dwAA · dwAF)"]
    RD -->|"CreateSwapChain / CreateDepthStencil"| SC["SwapChain · DepthStencil<br/>SampleDesc = dwAA"]
    RD -.->|"dwAF는 저장만 됨"| SMP["(사용처 없음)<br/>이방성은 SamplerState JSON의 MaxAnisotropy"]
```

> [!IMPORTANT]
> `RenderDevice->SetMSAA()` / `SetAF()`는 `Renderer::InitializeRenderer()`(스왑체인·깊이버퍼 생성) **전에** 호출해야 MSAA 값이 반영됩니다. `ForestPearlEngine::PreInitialize()`가 이미 이 순서로 호출하므로, 부팅 순서를 바꿀 때는 이 제약을 지켜야 합니다. (예전의 `CreateSamplers()`는 삭제됐습니다 — [SamplerState JSON 에셋](#samplerstate-json-에셋))

### 로딩 파이프라인

```mermaid
flowchart LR
    SMJ["StaticMesh/*.json<br/>Name · NodeName · MeshData.Path"] -->|"LoadStaticMesh"| SMD["FPStaticMeshData"]
    MJ["Material/*.json"] -->|"LoadMaterial"| MTD["FPMaterialData"]
    LVJ["Level/*.json"] -->|"LoadLevelData"| LVD["FPActorData 목록<br/>GameMode 이름"]
    TXJ["Texture/*.json"] -->|"LoadTexture"| TXI["FPTextureInfo"]
    SH["Shader/*.json<br/>→ ShaderResource/bin/*.vso *.pso"] -->|"LoadVertex/PixelShader"| SHD["FPVertex/PixelShaderData"]
    SMD --> AM["FPAssetManager<br/>(설명 데이터)"]
    MTD --> AM
    LVD --> AM
    TXI --> AM
    SHD --> AM
    AM -->|"AllAssetDataCreate()"| CREATE["FBX(ufbx, NodeName 매칭) → Mesh Buffer<br/>Texture → SRV<br/>Shader → 바이트코드/오브젝트"]
    CREATE -->|"GetStaticMesh"| SMO["FPStaticMesh<br/>+ MakeMaterial(Material.Name)"] --> SMC["FPStaticMeshComponent"]
    CREATE -->|"GetLevelData"| W["FPWorld::OpenLevel"]
    CREATE -->|"GetTextureData<br/>MeshRenderPass"| TXR["PS t# 바인딩"]
```

**FBX 변환 규칙** — 왼손 좌표계 · Y-Up · 미터 단위로 로드하고, 모든 면을 삼각형화한 뒤 코너마다 정점을 생성합니다. 정점에는 노드 변환이 적용된 위치 · 노멀 · UV와 Vertex Color가 들어가며(색이 없으면 흰색), 위치 · 노멀 · UV · 컬러가 모두 같은 정점은 병합되어 **Index Buffer**로 참조됩니다. 메시 노드 하나가 서브 메시 하나이며, 서브 메시마다 Position · Normal · Color · UV VertexBuffer와 IndexBuffer가 하나씩 만들어집니다. `LoadFbxData`는 StaticMesh JSON의 `NodeName`과 **이름이 같은 노드**를 FBX 씬 전체에서 찾아 그 노드의 메시만 변환하므로, 같은 FBX 파일 안의 서로 다른 노드를 여러 StaticMesh JSON이 각각 가리킬 수 있습니다 (ToonLink 데모처럼 캐릭터 FBX 하나에서 머리카락 · 눈 · 검 등 서브메시 수십 개를 따로 뽑아 쓰는 구성).

### Level JSON

```json
{
  "gamemode": "GameMode",
  "actors": [
    {
      "class": "Terrain",
      "name": "Ground",
      "transform": {
        "location": { "x": 0.0,   "y": -0.5, "z": 0.0 },
        "rotation": { "x": 0.0,   "y": 0.0,  "z": 0.0 },
        "scale":    { "x": 128.0, "y": 1.0,  "z": 128.0 }
      }
    }
  ]
}
```

| 키 | 설명 |
|---|---|
| `gamemode` | `ClassRegistry`에 등록한 GameMode 클래스 이름 |
| `actors[].class` | `ClassRegistry`에 등록한 Actor 클래스 이름 |
| `actors[].name` | 액터 이름 (`GetName()`으로 조회) |
| `actors[].transform` | World 기준 `location` / `rotation`(Degree) / `scale` |

### StaticMesh JSON

```json
{
  "Name": "ToonLink_Hair_StaticMesh",
  "NodeName": "ToonLink__043_Gamemodel_",
  "MeshData": [
    { "Path": "ToonLink/ToonLink.fbx", "Topology": "TRIANGLELIST" }
  ],
  "Sockets": [
    {
      "Name": "WingPoint1",
      "Transform": {
        "Location": { "x": 0.0,   "y": 3.0, "z": -1.0 },
        "Rotation": { "x": -90.0, "y": 0.0, "z": 0.0 },
        "Scale":    { "x": 1.0,   "y": 1.0, "z": 1.0 }
      }
    }
  ],
  "Material": {
    "Name": "hair.002_ToonLink_Hair_StaticMesh_MaterialInstance"
  }
}
```

| 키 | 설명 |
|---|---|
| `Name` | 이 StaticMesh의 등록 이름(파일명과 일치시키는 것이 관례). 변환된 메시 버퍼도 이 이름으로 저장됨 |
| `NodeName` | FBX 씬에서 이 메시를 찾을 **노드 이름**. `"<FBX 파일명(Stem)>_<FBX 노드 이름>"` 형태(예시의 `ToonLink__043_Gamemodel_`는 `ToonLink.fbx`의 `_043_Gamemodel_` 노드)로, 서로 다른 FBX의 같은 이름 노드(`Cube` · `Plane` 등)가 섞이지 않게 합니다. `LoadFbxData`가 전체 노드 중 이름이 같은 것을 찾아 그 메시만 변환하며(여러 StaticMesh가 같은 FBX의 다른 노드를 각각 가리킬 수 있음), 이 값이 그대로 `FPAssetManager`의 Mesh Buffer 조회 키로도 쓰입니다 ([렌더러에 전달되는 데이터](#렌더러에-전달되는-데이터) 참고) |
| `MeshData[].Path` | `Model/` 기준 FBX 경로. 배열이지만 **마지막 항목만** 사용됨 |
| `MeshData[].Topology` | `TRIANGLELIST` / `TRIANGLESTRIP` / `LINELIST` |
| `Sockets[]` | 메시 로컬 기준 부착 지점. 비워 둘 수 있음 |
| `Material.Name` | [Material JSON](#material-json)(대개 Material Instance)의 등록 이름. 없는 이름이거나 `Material` 객체 자체가 없으면 엔진의 `DefaultPBRMaterial`을 사용 |

> 이전 버전에서는 `Material`이 `ClassRegistry`에 등록한 **C++ Material 클래스 이름**(문자열)이었습니다. 지금은 위처럼 **Material JSON을 가리키는 객체**로 바뀌었고, C++ 서브클래스가 필요하면 생성된 `FPStaticMeshComponent`에 `SetMaterial()`로 직접 교체해야 합니다.

#### Two Sided Material

Material JSON의 `TwoSided`는 `FPMaterialData` → `FPMaterial::SetTwoSided()` → `RenderProxy::TwoSided`(포인터) → `RenderingData::MeshRenderItem::TwoSided`(값 복사)로 전달되어 `MeshRenderPass`에서 쓰입니다.

| 단계 | 내용 |
|---|---|
| 정의 | `Material.TwoSided` (`LoadMaterial`이 `Material.value("TwoSided", false)`로 읽음 — 키가 없으면 `false`) |
| 코드 | `FPMaterialInterface::SetTwoSided(bool)` / `GetTwoSided()`. 런타임에 `Mesh->GetMaterial().SetTwoSided(true)`로도 바꿀 수 있음 |
| 렌더링 | `MeshRenderPass`가 메시마다 `SetRasterizerState(true, !(TwoSided))`를 호출 → **`TwoSided = true`이면 Cull 없음**, `false`이면 뒷면 제거 |
| 전역 Cull | Mesh Pass에서는 `ForestPearlEngine::SetbCull`(<kbd>F4</kbd>)이 더 이상 적용되지 않습니다. Gizmo · Normal Pass만 전역 `bCull`을 따릅니다 |
| 픽셀 셰이더 | `bool IsFrontFace : SV_IsFrontFace` 입력을 받음. `DefaultPixelShader` · Tri_World의 Terrain · Tree · Box · WindmillWingBody PS 모두 `if (!IsFrontFace) nrm = -nrm;`로 뒷면 노멀을 반전해 `PixelLight.hlsli::CalculateLight`에 넘김 |
| FBX 변환 도구 | FBX 머티리얼의 `double_sided` 설정을 기본 Material과 Material Instance 양쪽의 `"TwoSided"`로 기록 |
| 디버그 | Normal Line이 뒷면 노멀(주황)을 함께 그림 ([Normal Line](#normal-line)) |

> [!NOTE]
> Per-Pixel Light 전환과 함께 **뒷면에 반대 방향 노멀을 쓰는 셰이더 코드가 추가됐습니다** (`IsFrontFace`로 PS에서 `nrm`을 반전). 이전 버전에서는 Cull만 꺼지고 뒷면도 앞면과 같은 노멀로 라이팅됐지만, 지금은 뒷면이 올바른 방향의 노멀로 라이팅됩니다.
> 한 번 바뀐 Rasterizer State가 Pass 안에서 메시마다 다시 지정되므로, 양면 메시가 많으면 상태 변경 횟수가 늘어납니다.

### JSON 에셋 레퍼런스 (전체 예시)

엔진이 읽는 JSON 형식과 **지원하는 모든 경우**를 한곳에 모았습니다. 각 절은 ① 형식 ② 허용 값 ③ 예시 ④ 로드 호출 순서로 구성됩니다. 폴더는 게임 `Assets/`(`AssetOwner::User`) 또는 엔진 `Assets/`(`AssetOwner::Engine`) 아래입니다.

| 종류 | 폴더 | 로더 함수 | 한 파일에 담는 것 |
|---|---|---|---|
| [GameProject](#1-gameproject-json) | (게임 에셋 루트) | `LoadGameProject(file)` | ProjectName · StartLevel · GameSetting 한 파일 (Level 목록은 `GameAssets.json`의 `Levels`) |
| [Level](#2-level-json) | `Level/` | `LoadLevelData(name, file, owner)` | 레벨 1개 (GameMode + 액터 목록) |
| [Shader](#3-shader-json) | `Shader/` | `LoadVertexShader(file, owner)` · `LoadPixelShader(file, owner)` | 셰이더 1개 |
| [Texture](#4-texture-json) | `Texture/` | `LoadTexture(file, owner)` | 텍스처 1개 |
| [Texture2DArray](#5-texture2darray-json) | `Texture2DArray/` | `LoadTexture2DArray(file, owner)` | 텍스처 배열 1개 |
| [StaticMesh](#6-staticmesh-json) | `StaticMesh/` | `LoadStaticMesh(file, owner)` | 메시 1개 (+ Socket, Material 참조) |
| [Material](#7-material-json-전체-예시) | `Material/` | `LoadMaterial(file, owner)` | Material 1개 |
| [RenderTarget](#scenecapture--rendertarget-mirror-데모) | `RenderTarget/` | `LoadRenderTargetTexture2D(file, owner)` | RenderTarget(현재 `Texture2D`만) 1개 |
| [DepthStencil](#scenecapture--rendertarget-mirror-데모) | `DepthStencil/` | `LoadDepthStencil(file, owner)` | DepthStencil 1개 |
| [DepthStencilState](#scenecapture--rendertarget-mirror-데모) | `DepthStencilState/` | `LoadDepthStencilState(file, owner)` | DepthStencilState 1개(엔진 기본 9종: `DS_DEPTH_ON`/`OFF`/`WRITE_OFF` + 스텐실 6종). Mesh · SceneCapture는 서브 패스가 이름을 정함 |
| [BlendState](#8-blendstate-json) | `BlendState/` | `LoadBlendState(file, owner)` | BlendState 1개(엔진 기본 2종: `BS_DEFAULT` / `BS_ADD`) |
| [RasterizerState](#9-rasterizerstate-json) | `RasterizerState/` | `LoadRasterizerState(file, owner)` | Rasterizer State 1개(엔진 기본 12종) |
| [SamplerState](#10-samplerstate-json) | `SamplerState/` | `LoadSamplerState(file, owner)` | SamplerState 1개(엔진 기본 38종) |
| [DepthStencilArray](#11-depthstencilarray-json) | `DepthStencilArray/` | `LoadDepthStencilArray(file, owner)` | DepthStencil Texture2DArray 1개 (**현재 호출하는 곳 없음**) |

> [!NOTE]
> 모든 파일은 **JSON 문법을 정확히 지켜야** 합니다 (주석 · 후행 쉼표 불가 — 아래 예시의 `//` 주석은 설명용이므로 실제 파일에는 넣지 마세요). 파일을 열지 못하거나 파싱에 실패하면 콘솔에 메시지만 출력하고 그 에셋은 등록되지 않습니다. 필수 키가 없으면 로드 중 예외가 발생합니다.

#### 로드 순서 (`LoadAssets()`)

게임 에셋은 코드에 호출을 하나씩 적지 않고 **`Assets/GameAssets.json`(Manifest)** 에 Type별 상대 경로로 적습니다. `LoadAssets()`는 이 파일 하나를 읽도록 한 줄만 남습니다 ([Asset Manifest](#asset-manifest-json-기반-에셋-로딩) 참고).

```cpp
void LoadAssets()
{
    FPAssetLoader* L = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
    L->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}   // 이 뒤 PreInitialize 끝에서 AssetManager->AllAssetDataCreate()가 GPU 리소스를 한꺼번에 생성
```

```json
{
    "PreLoad": {},
    "Load": {
        "VertexShader":   [ "TerrainVertexShader.json" ],
        "PixelShader":    [ "TerrainPixelShader.json" ],
        "Texture":        [ "Terrain/Field_micro02_dds.json" ],
        "Texture2DArray": [ "Terrain_Texture2DArray.json" ],
        "Material":       [ "Terrain/Terrain_Material.json" ],
        "StaticMesh":     [ "Terrain/Terrain_StaticMesh.json" ]
    }
}
```

- GameSetting · 시작 Level 이름은 `RegistProjectName()`의 `LoadGameProject("GameProject.json")` 하나로, Level 목록은 `LoadAssets()`의 `LoadAssetManifest("GameAssets.json", …)`가 `Levels`로 등록합니다 (Tri_World 참고). 엔진 기본 셰이더 · StaticMesh(Cube · Sphere · Plane · SkyBoxQuad) · Texture(`DefaultSphereMap` 포함) · `DefaultMaterial` · `DefaultSkyBoxMaterial` · `DefaultPBRMaterial`은 `LoadEngineAssets()`가 `EngineAssets.json`을 읽어 `AssetOwner::Engine`으로 미리 로드합니다.
- Load 함수들은 **설명 데이터만 등록**합니다. 텍스처 · Texture2DArray · FBX · 셰이더의 실제 GPU 리소스는 `AllAssetDataCreate()`가 `Texture → Texture Array → FBX(StaticMesh) → 메시 버퍼 → Vertex Shader → Pixel Shader → … → DepthStencilState → BlendState` 순서로 만들고, Material은 StaticMesh가 컴포넌트에 쓰일 때(`GetStaticMesh`) 만들어집니다.
- 같은 이름을 두 번 등록하면 콘솔 메시지만 출력하고 **뒤의 것이 무시**되는 에셋은 Level · Texture2DArray · StaticMesh · BlendState입니다. Texture · Shader · Material은 **덮어씁니다** (Texture의 중복 검사는 이미 GPU 리소스가 만들어진 뒤에만 동작하므로 로드 단계에서는 덮어쓰기).

---

#### 1. GameProject JSON

`Assets/GameProject.json` — 호출: `LoadGameProject("GameProject.json")` (소유자 인자 없음, 게임 폴더). 예전 `GameSetting/GameSetting.json` + 코드의 `ReturnStartLevel()` + `ProjectName`을 한 파일로 합친 것입니다. (Level 목록은 이 파일이 아니라 `GameAssets.json`의 `Levels`에서 읽습니다.) 이 파일을 찾으려면 Asset Root가 먼저 정해져야 하므로, **Project 이름만 `RegistProjectName()`에서 `FPPathManager::Initialize("<이름>")`로 코드에 하드코딩**합니다.

| 최상위 키 | 필수 | 허용 값 |
|---|:-:|---|
| `ProjectName` | ✔ | 문자열. `FPPathManager::Initialize`에 적은 이름과 달라도 Asset Root는 이미 정해졌으므로 **경고만** 출력 (다른 Project에서 JSON을 복사해 온 실수를 알리는 용도) |
| `StartLevel` | ✔ | 문자열. `GameAssets.json`의 `Levels`에 등록된 Level 이름이어야 함 (Asset을 모두 읽은 뒤 `PreInitialize()`가 확인하고, 없으면 부팅 중단). `ForestPearlEngine::Initialize()`가 `FPAssetManager::GetStartLevelName()`으로 읽어 `OpenLevel` |
| `GameSetting` | ✔ | 객체 — 아래 표 |

하나라도 실패하면 `GameProject.json 로딩 오류로 초기화를 중단합니다.`를 출력하고 부팅을 멈춥니다 (`FPAssetLoader::HasLoadError()`).

`GameSetting` 객체의 키:

| 키 | 필수 | 허용 값 |
|---|:-:|---|
| `GameSetting.GameName` | ✔ | 문자열 — 창 제목 · 프로젝트 이름 |
| `Graphics.MSAA` | ✔ | 정수. **짝수이고 8 이하**여야 함(`2`, `4`, `8`). 홀수이거나 8 초과면 메시지 출력 후 `1`(끔)로 대체 |
| `Graphics.AnisotropicFiltering` | ✔ | 정수. **짝수이고 16 이하**(`2`, `4`, `8`, `16`). 아니면 `1`로 대체. **현재는 읽기만 하고 샘플러에 반영되지 않음**(이방성은 SamplerState JSON의 `MaxAnisotropy`) |
| `Graphics.Resolution.Width` / `Height` | ✔ | 정수 (창 클라이언트 크기) |
| `Graphics.FullScreen` | ✔ | `true` / `false` |
| `Input.ShowCursor` | — | `true` / `false`. 생략하면 `true`(커서 표시). `"Input": { "ShowCursor": false }` 형태 |

```json
{
  "ProjectName": "Tri_World",
  "StartLevel": "TriWorld",
  "GameSetting": {
    "GameName": "Tri_World",
    "Graphics": {
      "MSAA": 4,
      "AnisotropicFiltering": 16,
      "VSync": true,
      "Hz": 60,
      "Resolution": { "Width": 960, "Height": 600 },
      "FullScreen": false
    }
  }
}
```

`Input.ShowCursor`를 제외한 `GameSetting`의 모든 키가 `at`으로 읽히므로 하나라도 빠지면 `GameSetting` 항목 읽기가 실패해 로딩 오류로 처리됩니다. (`Input`은 선택 항목입니다. 예전 `LoadGameSetting("GameSetting.json")`은 같은 형식을 읽되 실패해도 메시지(`GameSetting JSON 읽기 실패`)만 출력합니다.)

---

#### 2. Level JSON

`Assets/Level/<이름>.json` — 호출: `LoadLevelData("TriWorld", "TriWorld.json", AssetOwner::User)`

| 키 | 필수 | 설명 |
|---|:-:|---|
| `gamemode` | ✔ | `ClassRegistry`에 등록한 GameMode 클래스 이름 |
| `actors[]` | ✔ | 액터 배열 (순서대로 생성) |
| `actors[].class` | ✔ | `ClassRegistry`에 등록한 Actor 클래스 이름 |
| `actors[].name` | ✔ | 액터 이름 (`GetName()`으로 조회) |
| `actors[].transform.location` / `rotation` / `scale` | ✔ | 각각 `{ "x", "y", "z" }` (실수). `rotation`은 **Degree**, 모두 월드 기준 |

```json
{
  "gamemode": "GameMode",
  "actors": [
    {
      "class": "Terrain",
      "name": "Ground",
      "transform": {
        "location": { "x": 0.0,   "y": -0.5, "z": 0.0 },
        "rotation": { "x": 0.0,   "y": 0.0,  "z": 0.0 },
        "scale":    { "x": 128.0, "y": 1.0,  "z": 128.0 }
      }
    },
    {
      "class": "Tree",
      "name": "Tree_001",
      "transform": {
        "location": { "x": 12.5, "y": 0.0, "z": -7.0 },
        "rotation": { "x": 0.0,  "y": 45.0, "z": 0.0 },
        "scale":    { "x": 1.0,  "y": 1.0,  "z": 1.0 }
      }
    }
  ]
}
```

---

#### 3. Shader JSON

`Assets/Shader/<이름>.json` — 호출: `LoadVertexShader` / `LoadPixelShader`. **컴파일된 파일**(`ShaderResource/bin/*.vso`, `*.pso`)을 가리키는 등록 정보입니다.

| 키 | 대상 | 필수 | 허용 값 |
|---|---|:-:|---|
| `Name` | VS · PS | ✔ | 등록 이름 (Material JSON의 `VertexShader` / `PixelShader`가 참조). 대소문자 구분 |
| `Path` | VS · PS | ✔ | `ShaderResource/bin/` 기준 파일명 (Release 패키지는 `ShaderResource/`) |
| `InputLayout` | **VS만** | ✔ | `"Default"` — `POSITION`(슬롯 0) · `NORMAL`(1) · `COLOR`(2) · `TEXCOORD`(3), 정점 단위<br/>`"NormalDebug"` — `POSITION`(0) · `NORMAL`(1)을 **인스턴스 단위**로 읽음 (Normal Line 전용) |

```json
// Vertex Shader — 일반 메시 (Default Input Layout)
{ "Name": "TerrainVertexShader", "Path": "TerrainVertexShader.vso", "InputLayout": "Default" }
```
```json
// Vertex Shader — Normal Line 전용 (Per-Instance Input Layout)
{ "Name": "NormalDebugVertexShader", "Path": "NormalDebugVertexShader.vso", "InputLayout": "NormalDebug" }
```
```json
// Pixel Shader — InputLayout 키 없음
{ "Name": "TerrainPixelShader", "Path": "TerrainPixelShader.pso" }
```

- 알 수 없는 `InputLayout` 값은 셰이더를 만들지 않고 넘어가므로(`nullptr` 등록) 철자에 주의하세요.
- 엔진 기본 셰이더(`DefaultVertex/PixelShader`, `DefaultGizmo*`, `NormalDebug*`, `DefaultSkyBoxQuad*`, `DefaultPlanarReflection*`, `DefaultPBRPixelShader`, `DefaultOcean*`, `IBL*PixelShader`)는 `LoadEngineAssets()`가 `AssetOwner::Engine`으로 로드합니다. 게임에서 같은 이름을 쓰지 마세요.

---

#### 4. Texture JSON

`Assets/Texture/<이름>.json` — 호출: `LoadTexture("Terrain/Field_micro02_dds.json", AssetOwner::User)`. 이미지는 `TextureResource/` 아래에 둡니다.

| 키 | 필수 | 허용 값 |
|---|:-:|---|
| `Name` | ✔ | 등록 이름 (Material JSON `Textures[].Asset`, Texture2DArray `SourceTextures[]`가 참조) |
| `Path` | ✔ | `TextureResource/` 기준 이미지 경로 (하위 폴더 포함 가능) |
| `Type` | ✔ | `"WIC"` — Windows Imaging Component가 읽는 형식(`png` · `jpg` · `bmp` · `tiff` · `gif` 등), 밉맵 자동 생성<br/>`"DDS"` — DDS 파일 (밉맵이 들어 있으면 그대로 사용) |
| `CubeMap` | | `true` / `false`. 생략하면 `false`. `true`이면 큐브맵으로 로드되어 Material JSON에서는 `"TextureType": "CubeMap"`으로 사용. **SkyLight(`SetSphereMap`)와 엔진 SkyBox는 이제 `false`로 로드한 2:1 SphereMap 이미지를 받습니다**(이름만 `CubeMap`, 커밋 `669a7bc`) |

```json
// WIC (png / jpg / bmp / tga …)
{ "Name": "Hair_png", "Path": "ToonLink/hair.png", "Type": "WIC" }
```
```json
// DDS
{ "Name": "Field_micro02_dds", "Path": "Terrain/Field_micro02.dds", "Type": "DDS" }
```
```json
// 큐브맵 (DDS) — Assets/Texture/CubeMap/uffizi_cross_dds.json
{ "Name": "uffizi_cross_dds", "Path": "CubeMap/uffizi_cross.dds", "Type": "DDS", "CubeMap": true }
```

`Type`이 `"WIC"` · `"DDS"`가 아니면 텍스처가 만들어지지 않고(경고 없음) 빈 SRV가 등록됩니다. `"CubeMap": true`는 6면이 들어 있는 **DDS 큐브맵**과 함께 쓰는 것이 안전합니다 (WIC 이미지는 단일 2D 이미지라 6면 큐브맵을 담을 수 없어 `"WIC"` + `"CubeMap": true`는 로드에 실패할 수 있습니다 — 코드를 읽어 추정한 내용). 이전 JSON에는 `CubeMap` 키가 없어도 동작하며, 엔진 · Tri_World의 기존 Texture JSON에는 `"CubeMap": false`가 일괄로 추가되었습니다.

---

#### 5. Texture2DArray JSON

`Assets/Texture2DArray/<이름>.json` — 호출: `LoadTexture2DArray("Terrain_Texture2DArray.json", AssetOwner::User)`. 이미 `LoadTexture`로 등록한 Texture2D들을 한 장의 배열 텍스처로 합칩니다.

| 키 | 필수 | 허용 값 |
|---|:-:|---|
| `Name` | ✔ | 등록 이름 (Material JSON `Textures[].Asset`에서 `"TextureType": "Texture2DArray"`로 참조) |
| `Width` / `Height` | ✔ | 양의 정수, **16384 이하**. 모든 원본 텍스처의 해상도와 같아야 함 |
| `ArraySize` | ✔ | 1 ~ **2048**, 반드시 `SourceTextures`의 개수와 같아야 함 |
| `SourceTextures[]` | ✔ | 원본 **Texture2D 에셋 이름** 목록. 배열 슬라이스 순서가 곧 목록 순서. 포맷 · 해상도가 모두 같아야 함 (밉맵 수는 가장 작은 쪽에 맞춤) |

```json
{
  "Name": "Terrain_Texture2DArray",
  "Width": 512,
  "Height": 512,
  "ArraySize": 4,
  "SourceTextures": [ "Grass_Texture", "Stone_Texture", "Sand_Texture", "Snow_Texture" ]
}
```

HLSL에서는 `Texture2DArray` 변수로 받고 슬라이스 번호는 UV의 세 번째 값으로 지정합니다.

```hlsl
Texture2DArray TerrainLayers : register(t0);
float4 c = TerrainLayers.Sample(Smpler, float3(uv, 2));   // 2번 슬라이스 (Sand_Texture)
```

조건을 어기면(크기 0, 개수 불일치, 2048 초과, 해상도 범위 초과 등) 콘솔 메시지와 함께 배열이 만들어지지 않습니다.

---

#### 6. StaticMesh JSON

`Assets/StaticMesh/<이름>.json` — 호출: `LoadStaticMesh("Windmill/Windmill_Body_StaticMesh.json", AssetOwner::User)`

| 키 | 필수 | 설명 |
|---|:-:|---|
| `Name` | ✔ | 등록 이름. `new FPStaticMeshComponent(this, "<Name>")`의 인자 |
| `NodeName` | ✔ | FBX 안에서 이 메시로 쓸 **노드 이름** (한 FBX 파일에 여러 노드가 있으면 노드마다 StaticMesh JSON을 만듦) |
| `MeshData[].Path` | | `Model/` 기준 FBX 경로 |
| `MeshData[].Topology` | | `"TRIANGLELIST"` · `"TRIANGLESTRIP"` · `"LINELIST"`. 그 밖의 값은 `TRIANGLELIST`로 대체 |
| `Sockets[]` | | Socket 목록. 없거나 빈 배열 가능 |
| `Sockets[].Name` | ✔ | Socket 이름 (`AttachToActor(Body, "WingPoint1")`의 인자) |
| `Sockets[].Transform.Location` / `Rotation` / `Scale` | ✔ | `{ "x", "y", "z" }`. 메시 **로컬** 기준, `Rotation`은 Degree. 대문자로 시작하는 키 이름 주의 (Level JSON은 소문자) |
| `Material` | | 객체. `Material.Name`이 [Material JSON](#7-material-json-전체-예시)의 `Name`을 가리킴. 키 자체가 없거나 객체가 아니거나 이름이 등록되지 않았으면 엔진의 `DefaultPBRMaterial` 사용 |

```json
// ① 가장 단순한 형태 — Socket 없음, 기본 Material
{
  "Name": "Plane_StaticMesh",
  "NodeName": "Plane",
  "MeshData": [ { "Path": "Primitive_Model/Plane.fbx", "Topology": "TRIANGLELIST" } ],
  "Sockets": []
}
```
```json
// ② Socket 여러 개 + Material 참조
{
  "Name": "Windmill_Body_StaticMesh",
  "NodeName": "Windmill_Body",
  "MeshData": [ { "Path": "Windmill/Windmill.fbx", "Topology": "TRIANGLELIST" } ],
  "Sockets": [
    {
      "Name": "WingPoint1",
      "Transform": {
        "Location": { "x": 0.0,   "y": 3.0, "z": -1.0 },
        "Rotation": { "x": -90.0, "y": 0.0, "z": 0.0 },
        "Scale":    { "x": 1.0,   "y": 1.0, "z": 1.0 }
      }
    },
    {
      "Name": "UpScaleWingPoint1",
      "Transform": {
        "Location": { "x": 0.0, "y": 1.0, "z": -1.5 },
        "Rotation": { "x": -90.0, "y": 0.0, "z": 0.0 },
        "Scale":    { "x": 1.5, "y": 1.5, "z": 1.5 }
      }
    }
  ],
  "Material": { "Name": "WindmillBody_Material" }
}
```

- `Topology`는 `"TRIANGLELIST"` · `"TRIANGLESTRIP"` · `"LINELIST"`를 적을 수 있고 `FPStaticMeshData`에 저장되지만, **현재 `MeshRenderPass`는 Topology를 `TRIANGLELIST`로 고정**해 그리므로 값이 렌더링에는 반영되지 않습니다.
- `MeshData`에 항목을 여러 개 적어도 **마지막 항목의 값만** 사용됩니다.
- FBX는 이 파일이 아니라 `AllAssetDataCreate()`가 `MeshData[].Path` + `NodeName`으로 찾아 읽습니다.

---

#### 7. Material JSON 전체 예시

형식 · 규칙은 [Material JSON](#material-json)에 있으며, 여기서는 **지원하는 모든 경우를 한 번씩** 보여줍니다. 각 JSON 값 옆에 대응하는 HLSL 선언을 함께 적었습니다.

**허용 값 한눈에 보기**

| 키 | 허용 값 |
|---|---|
| `Parameters[].Type` · `Textures[].Type` · `Samplers[].Type` | `"VS"` · `"PS"` (텍스처 · 샘플러는 **`"PS"`만** 유효) |
| `Parameters[].Values.<변수>` | 숫자 1개(`float`) 또는 숫자 배열(`float2`=2개, `float3`=3개, `float4`=4개, 배열 변수는 요소 값을 이어서 `Components × ArrayCount`개) |
| `Textures[].TextureType` | `"Texture2D"` · `"Texture2DArray"` · `"CubeMap"` · `"RenderTargetTexture2D"` · `"DepthStencilTexture2D"` · `"StencilTexture2D"` (그 밖의 값이면 메시지 출력 후 `Texture2D`). `"CubeMap"`은 `HasTextureData`로 에셋 존재를 확인하고 `GetTextureData().ShaderResourceView`로 바인딩 |
| `Textures[].ArrayIndex` / `Samplers[].ArrayIndex` | 0 이상의 정수 (HLSL **배열** 변수의 요소 번호, 생략 시 0) |
| `Samplers[].SamplerType` | 로드된 **SamplerState 에셋의 `Name`** — 엔진 기본은 아래 36개 + `Filter_Shadow_Comparison_Sampler`. 없는 이름이면 오류 없이 `nullptr` 샘플러(D3D 기본: Linear · Clamp) |
| `TwoSided` | `true` · `false` (생략 시 `false`) |
| `BlendState` | 로드된 [BlendState 에셋](#8-blendstate-json)의 `Name` (생략 시 `"BS_ADD"`). 엔진 기본: `BS_DEFAULT` · `BS_ADD` |
| `Details` | `"Opaque"`(생략 시) · `"Masked"` · `"Translucent"`. 그 밖의 문자열은 `Opaque` |
| `bIsSky` | `true` / `false`(생략 시). `true`이면 Sky 서브 패스. (이전의 `DepthStencilState` 키는 더 이상 읽지 않음) |
| `bUsePlanarForwardReflections` | `true` / `false`(생략 시). 반사면 Material이면 `true` ([Planar Reflection](#planar-reflection-평면-반사)) |

**엔진 기본 SamplerState 이름** — `Filter_<필터>_Sampler_<주소모드>` 조합 (4 × 9 = 36개, 예전 열거형 이름과 동일) + `Filter_Shadow_Comparison_Sampler`

| 필터(`Filter_…`) | JSON `Filter` | D3D11 필터 |
|---|---|---|
| `Point` | `"Point"` | `MIN_MAG_MIP_POINT` |
| `Bi_Linear` | `"BiLinear"` | `MIN_MAG_LINEAR_MIP_POINT` |
| `Tri_Linear` | `"TriLinear"` | `MIN_MAG_MIP_LINEAR` |
| `Anistropy_Linear` | `"Anisotropic"` | `ANISOTROPIC`, JSON `MaxAnisotropy: 8`. **이름 철자가 `Anisotropy`가 아니라 `Anistropy`** |
| (`Filter_Shadow_Comparison_Sampler`) | `"ComparisonBiLinear"` | `COMPARISON_MIN_MAG_LINEAR_MIP_POINT`, `ComparisonFunc: LESS_EQUAL`, `BORDER` 흰색 — CSM의 PCF용 |

| 주소 모드(`…Sampler_…`) | JSON `AddressU/V/W` | 설명 |
|---|---|---|
| `CLAMP` · `Wrap` · `Mirror` · `Mirror_Once` | `CLAMP` · `WRAP` · `MIRROR` · `MIRROR_ONCE` | 이름의 대소문자 주의: `CLAMP`만 대문자 |
| `Border` | `BORDER` | 경계색 흰색 |
| `BorderColor_RED` · `BorderColor_BLUE` · `BorderColor_GREEN` · `BorderColor_MAGENTA` | `BORDER` + `BorderColor` | 경계색 지정 |

예) `Filter_Point_Sampler_CLAMP`, `Filter_Bi_Linear_Sampler_Mirror_Once`, `Filter_Tri_Linear_Sampler_Wrap`, `Filter_Anistropy_Linear_Sampler_BorderColor_RED` … 직접 만든 SamplerState 에셋의 이름도 쓸 수 있습니다 ([10. SamplerState JSON](#10-samplerstate-json)).

**① 최소 — 기본 Mesh 셰이더 (Parameters만, 텍스처 · 샘플러 없음)**

```json
{
  "Material": {
    "Name": "Red_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "DefaultPixelShader",
    "Parameters": [
      {
        "Type": "PS",
        "ConstantBuffer": "MaterialConstBuffer",
        "Values": {
          "Material.BaseColor": [1.0, 0.0, 0.0, 1.0],
          "Material.Diffuse":   [1.0, 1.0, 1.0, 1.0],
          "Material.Ambient":   [0.1, 0.1, 0.1, 1.0],
          "Material.Emissive":  [0.0, 0.0, 0.0, 0.0]
        }
      }
    ]
  }
}
```
```hlsl
// PixelLight.hlsli (기본 PS가 포함)
struct MATERIAL { float4 BaseColor; float4 Diffuse; float4 Ambient; float4 Specular; float4 Roughness; float4 Emissive; };
cbuffer MaterialConstBuffer : register(b3) { MATERIAL Material; };     // 구조체 멤버 → "Material.BaseColor" (예시는 BaseColor·Diffuse·Ambient·Emissive만 지정 — 나머지는 기본값 0)
```
> 이 상태에서 기본 PS(`TexDiff` · `Smpler` 선언)를 쓰면 텍스처가 연결되지 않아 검게 보입니다. 텍스처가 필요 없으면 해당 변수를 쓰지 않는 PS를 사용하세요.

**② 텍스처 + 샘플러 + 양면 (기본 PS)**

```json
{
  "Material": {
    "Name": "Brick_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "DefaultPixelShader",
    "TwoSided": true,
    "Parameters": [
      { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
        "Values": { "Material.BaseColor": [1,1,1,1], "Material.Diffuse": [1,1,1,1],
                    "Material.Ambient":   [1,1,1,1], "Material.Emissive": [0,0,0,0] } }
    ],
    "Textures": [
      { "Type": "PS", "Parameter": "TexDiff", "Asset": "Brick", "TextureType": "Texture2D" }
    ],
    "Samplers": [
      { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Anistropy_Linear_Sampler_Wrap" }
    ]
  }
}
```
```hlsl
Texture2D    TexDiff : register(t0);
SamplerState Smpler  : register(s0);
```

**③ 모든 값 형태 — `float` · `float2` · `float3` · `float4` · 배열 · 구조체 · VS와 PS 양쪽**

```json
{
  "Material": {
    "Name": "AllTypes_Material",
    "VertexShader": "AllTypesVertexShader",
    "PixelShader": "AllTypesPixelShader",
    "Parameters": [
      {
        "Type": "PS",
        "ConstantBuffer": "MaterialConstBuffer",
        "Values": {
          "Material.BaseColor": [1,1,1,1], "Material.Diffuse": [1,1,1,1],
          "Material.Ambient":   [1,1,1,1], "Material.Emissive": [0,0,0,0]
        }
      },
      {
        "Type": "PS",
        "ConstantBuffer": "SurfaceCB",
        "Values": {
          "Roughness":   0.35,                          // float          → 숫자 1개
          "UVScroll":    [0.1, 0.0],                    // float2         → 2개
          "Tint":        [1.0, 0.8, 0.6],               // float3         → 3개
          "Highlight":   [1.0, 1.0, 0.0, 1.0],          // float4         → 4개
          "Weights":     [0.1, 0.2, 0.3],               // float Weights[3]   → 3 × 1 = 3개
          "Palette":     [1,0,0,1,  0,1,0,1,  0,0,1,1],  // float4 Palette[3]  → 3 × 4 = 12개 (요소를 이어서)
          "Detail.Scale":  2.0,                         // 구조체 멤버 → "구조체.멤버"
          "Detail.Offset": [0.5, 0.5]
        }
      },
      {
        "Type": "VS",
        "ConstantBuffer": "WaveCB",
        "Values": { "Amplitude": 0.25, "Speed": 2.0 }
      }
    ]
  }
}
```
```hlsl
cbuffer SurfaceCB : register(b4)          // PS 상수 버퍼 (b0 = Object 예약, b1~ 사용 가능)
{
    float  Roughness;
    float2 UVScroll;
    float3 Tint;
    float4 Highlight;
    float  Weights[3];                    // 배열 요소는 16 byte 간격으로 배치됨 (엔진이 처리)
    float4 Palette[3];
    DetailInfo Detail;                    // struct DetailInfo { float Scale; float2 Offset; };
};
cbuffer WaveCB : register(b5)             // VS 상수 버퍼 (b0 Object · b1 ViewPort · b2 Light 제외)
{
    float Amplitude;
    float Speed;
};
```
> JSON 안의 `//` 주석은 설명용입니다. 같은 `ConstantBuffer`의 변수를 한 `Values`에 모아 쓰고, 단계(`VS` / `PS`)가 다르면 항목을 따로 만듭니다. 같은 cbuffer를 두 항목으로 나눠 적어도 동작하지만 `ManagedCBs`는 `(단계, 이름)` 집합이므로 한 번만 처리됩니다.

**④ 텍스처 여러 장 + 텍스처 배열 변수 + 샘플러 여러 개**

```json
{
  "Material": {
    "Name": "Layered_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "LayeredPixelShader",
    "Parameters": [
      { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
        "Values": { "Material.BaseColor": [1,1,1,1], "Material.Diffuse": [1,1,1,1],
                    "Material.Ambient":   [1,1,1,1], "Material.Emissive": [0,0,0,0] } }
    ],
    "Textures": [
      { "Type": "PS", "Parameter": "TexDiff",   "Asset": "Windmill_jpg",   "TextureType": "Texture2D" },
      { "Type": "PS", "Parameter": "TexMask",   "Asset": "Windmill_a_jpg", "TextureType": "Texture2D" },
      { "Type": "PS", "Parameter": "Layers",    "ArrayIndex": 0, "Asset": "Grass_Texture", "TextureType": "Texture2D" },
      { "Type": "PS", "Parameter": "Layers",    "ArrayIndex": 1, "Asset": "Stone_Texture", "TextureType": "Texture2D" }
    ],
    "Samplers": [
      { "Type": "PS", "Parameter": "Smpler",                     "SamplerType": "Filter_Tri_Linear_Sampler_Wrap" },
      { "Type": "PS", "Parameter": "MaskSmpler",                 "SamplerType": "Filter_Point_Sampler_CLAMP" },
      { "Type": "PS", "Parameter": "LayerSmp", "ArrayIndex": 0,  "SamplerType": "Filter_Bi_Linear_Sampler_Mirror" },
      { "Type": "PS", "Parameter": "LayerSmp", "ArrayIndex": 1,  "SamplerType": "Filter_Anistropy_Linear_Sampler_BorderColor_RED" }
    ]
  }
}
```
```hlsl
Texture2D    TexDiff   : register(t0);
Texture2D    TexMask   : register(t1);
Texture2D    Layers[2] : register(t2);        // t2, t3 → 리플렉션 이름 "Layers[0]", "Layers[1]"
SamplerState Smpler      : register(s0);
SamplerState MaskSmpler  : register(s1);
SamplerState LayerSmp[2] : register(s2);      // s2, s3 → "LayerSmp[0]", "LayerSmp[1]"
```

**⑤ Texture2DArray 텍스처**

```json
{
  "Material": {
    "Name": "TerrainArray_Material",
    "VertexShader": "TerrainVertexShader",
    "PixelShader": "TerrainArrayPixelShader",
    "TwoSided": true,
    "Parameters": [
      { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
        "Values": { "Material.BaseColor": [1,1,1,1], "Material.Diffuse": [1,1,1,1],
                    "Material.Ambient":   [1,1,1,1], "Material.Emissive": [0,0,0,0] } }
    ],
    "Textures": [
      { "Type": "PS", "Parameter": "TerrainLayers", "Asset": "Terrain_Texture2DArray", "TextureType": "Texture2DArray" }
    ],
    "Samplers": [
      { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Tri_Linear_Sampler_Wrap" }
    ]
  }
}
```
```hlsl
Texture2DArray TerrainLayers : register(t0);     // Texture2D로 선언하면 타입 불일치로 Material 생성 실패
SamplerState   Smpler        : register(s0);
```

**⑥ 코드에서 같은 값을 바꾸기**

```cpp
FPMaterialInterface& Mat = Mesh->GetMaterial();

Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "Roughness", 0.8f);                       // float
Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "UVScroll",  FPVector2(0.2f, 0.0f));      // float2
Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "Tint",      FPVector3(1, 0.5f, 0.2f));   // float3
Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "Highlight", FPVector4(1, 1, 0, 1));      // float4
Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "Weights",   std::vector<float>{ 0.1f, 0.2f, 0.3f });   // 배열 전체
Mat.SetParameterElement(FPShaderType::PS, "SurfaceCB", "Palette", 1, { 0, 1, 0, 1 });                    // 배열의 1번 요소만
Mat.SetParameter(FPShaderType::PS, "SurfaceCB", "Detail.Scale", 3.0f);                    // 구조체 멤버

Mat.SetNamedTexture(FPShaderType::PS, "TexDiff", "Brick", Texture2D);
Mat.SetNamedTexture(FPShaderType::PS, "Layers", "Sand_Texture", Texture2D, 1);            // 텍스처 배열의 1번 요소
Mat.SetNamedTexture(FPShaderType::PS, "TerrainLayers", "Terrain_Texture2DArray", Texture2DArray);
Mat.SetNamedSampler(FPShaderType::PS, "Smpler", Filter_Point_Sampler_CLAMP);
Mat.SetNamedSampler(FPShaderType::PS, "LayerSmp", Filter_Tri_Linear_Sampler_Wrap, 1);     // 샘플러 배열의 1번 요소
Mat.SetTwoSided(true);
Mat.SetBlendState("BS_DEFAULT");                 // 이 메시만 블렌드 Off (BlendState 에셋 이름)
Mat.SetDetail(FPMaterialDetail::Translucent);     // Translucent 서브 패스 (깊이 비교만, 쓰기 없음)
Mat.SetIsSky(false);
```

**⑦ 기본 Material과 Material Instance**

같은 `Parameters`를 가진 Material을 재질용(기본)과 메시용(Instance)으로 나눠 저장하는 방식입니다 (FBX 변환 도구가 생성). 엔진에서는 둘 다 일반 Material JSON이며 `Name`으로만 구분합니다.

```json
// Material/hair.002_Material.json — 기본 Material (Parameters만)
{ "Material": { "Name": "hair.002_Material", "VertexShader": "DefaultVertexShader", "PixelShader": "DefaultPixelShader",
                "TwoSided": false, "BlendState": "BS_ADD", "Details": "Opaque", "bIsSky": false,
                "Parameters": [ { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
                                  "Values": { "Material.BaseColor": [0.8,0.8,0.8,1], "Material.Diffuse": [0.8,0.8,0.8,1],
                                              "Material.Ambient": [0.05,0.05,0.05,1], "Material.Emissive": [0,0,0,0] } } ] } }
```
```json
// Material/hair.002_ToonLink_Hair_StaticMesh_MaterialInstance.json — 이 메시 전용 Instance (+ Textures / Samplers)
{ "Material": { "Name": "hair.002_ToonLink_Hair_StaticMesh_MaterialInstance",
                "VertexShader": "DefaultVertexShader", "PixelShader": "DefaultPixelShader", "TwoSided": false,
                "BlendState": "BS_ADD", "Details": "Opaque", "bIsSky": false,
                "Parameters": [ { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
                                  "Values": { "Material.BaseColor": [0.8,0.8,0.8,1], "Material.Diffuse": [0.8,0.8,0.8,1],
                                              "Material.Ambient": [0.05,0.05,0.05,1], "Material.Emissive": [0,0,0,0] } } ],
                "Textures": [ { "Type": "PS", "Parameter": "TexDiff", "Asset": "Hair_png", "TextureType": "Texture2D" } ],
                "Samplers": [ { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Anistropy_Linear_Sampler_Wrap" } ] } }
```

**⑧ BlendState · Details 지정**

```json
{
  "Material": {
    "Name": "Opaque_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "DefaultPixelShader",
    "BlendState": "BS_DEFAULT",          // 블렌드 Off — 알파를 무시하고 그대로 덮어씀
    "Details": "Opaque",                 // 불투명 서브 패스, DS_DEPTH_ON (생략 시 기본값)
    "Parameters": [ ]
  }
}
```
```json
{
  "Material": {
    "Name": "Smoke_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "DefaultPixelShader",
    "TwoSided": true,
    "BlendState": "BS_ADD",              // 표준 알파 블렌드 (생략 시 기본값)
    "Details": "Translucent",            // 불투명 · Masked 뒤에, DS_DEPTH_WRITE_OFF(깊이 비교만, 쓰기 없음) — 반투명 메시가 뒤쪽 메시를 가리지 않게
    "Parameters": [ ]
  }
}
```
```json
{
  "Material": {
    "Name": "Leaf_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "DefaultPixelShader",
    "TwoSided": true,
    "BlendState": "BS_ADD",
    "Details": "Masked",                 // Opaque 다음에 그려짐, DS_DEPTH_ON (Tri_World의 Tree · Windmill)
    "Parameters": [ ]
  }
}
```
```json
{
  "Material": {
    "Name": "MySky_Material",
    "VertexShader": "DefaultSkyBoxQuadVertexShader",
    "PixelShader": "DefaultSkyBoxQuadPixelShader",
    "BlendState": "BS_DEFAULT",
    "bIsSky": true,                      // Details와 무관하게 Sky 서브 패스(가장 먼저). DefaultSkyBoxMaterial 참고
    "Parameters": [ ]
  }
}
```

> `BlendState` 이름은 대소문자까지 정확해야 하며, 틀리면 오류 없이 D3D 기본 상태로 그려집니다 ([Alpha Blend · BlendState](#alpha-blend--blendstate)). 직접 만든 State를 쓰려면 `LoadAssets()`에서 `LoadBlendState`로 먼저 로드하세요. `Details`도 `Opaque` · `Masked` · `Translucent` 외의 값은 오류 없이 `Opaque`가 됩니다 ([Mesh 서브 패스](#mesh-서브-패스)).

**⑨ 흔한 실수**

| 잘못된 예 | 결과 |
|---|---|
| `"Type": "vs"` (소문자) · `"Type": "Vertex"` | 단계를 못 찾아 `None` → 변수를 찾지 못해 Material 생성 실패 |
| `"Values": { "BaseColor": … }` (구조체 이름 빠짐) | `Material parameter missing` — `"Material.BaseColor"`로 써야 함 |
| `"Material.BaseColor": [1, 1, 1]` (3개) | 값 개수가 `float4`의 4개와 달라 실패 |
| `"Palette": [1,0,0,1]` (`float4 Palette[3]`에 4개) | 배열은 `3 × 4 = 12`개 필요 |
| `"Samplers"`의 `"Type": "VS"` | 샘플러는 PS만 허용 → 실패 |
| `"Asset"`에 아직 로드하지 않은 텍스처 | `Material texture asset not loaded` |
| `Texture2D` 변수에 `"TextureType": "Texture2DArray"` | 타입 불일치로 실패 |
| `Parameters` 키 없음 | 로드 중 예외 (빈 배열 `[]`이라도 키는 있어야 함) |
| `"BlendState"`에 로드하지 않았거나 철자가 다른 이름 | 오류 없이 D3D 기본 상태(`nullptr`)로 그려짐 — 불투명인데 투명하게 보일 수 있음 |
| `"DepthStencilState"` 키를 Material에 적음 | 이제 읽지 않고 **무시**됨 — 반투명 처리는 `"Details": "Translucent"`로 |
| `"Details"`를 잘못 적음(`"translucent"` · `"Transparent"` 등) | 오류 없이 `Opaque`로 그려짐 |
| 불투명 메시인데 `"BlendState"`를 생략 | 기본 `BS_ADD`로 그려져 텍스처 알파가 0인 부분이 투명해짐 |

#### 8. BlendState JSON

`FPAssetLoader::LoadBlendState(file, owner)`가 `BlendState/<file>`(엔진 에셋은 엔진 `Assets/BlendState/`)을 읽습니다. Material의 `"BlendState"`가 이 JSON의 **`Name`**을 가리킵니다. 키는 `D3D11_BLEND_DESC`에 거의 1:1로 대응합니다. 저장소에는 `BS_DEFAULT.json` · `BS_ADD.json` · 빈 양식 `EX)BlendState.json`이 있습니다.

**① 최소 — Blend Off (`BS_DEFAULT.json`)**

```json
{
  "Name": "BS_DEFAULT",
  "AlphaToCoverageEnable": false,
  "IndependentBlendEnable": false,
  "RenderTargets": [
    {
      "BlendEnable": false,
      "SrcBlend": "ONE",       "DestBlend": "ZERO",  "BlendOp": "ADD",
      "SrcBlendAlpha": "ONE",  "DestBlendAlpha": "ZERO", "BlendOpAlpha": "ADD",
      "RenderTargetWriteMask": ["RED", "GREEN", "BLUE", "ALPHA"]
    }
  ]
}
```

**② 알파 블렌드 (`BS_ADD.json`)** — `BlendEnable: true`, `SRC_ALPHA` / `INV_SRC_ALPHA`, `AlphaToCoverageEnable: true` ([Alpha Blend · BlendState](#alpha-blend--blendstate)에 전체 JSON).

**③ 가산(Additive) 예시** *(저장소에 없는 가상의 파일 — 글로우 · 파티클처럼 밝아지기만 하는 합성)*

```json
{
  "Name": "BS_Additive_Example",
  "AlphaToCoverageEnable": false,
  "IndependentBlendEnable": false,
  "RenderTargets": [
    {
      "BlendEnable": true,
      "SrcBlend": "SRC_ALPHA", "DestBlend": "ONE", "BlendOp": "ADD",     // 결과색 = Src.rgb * Src.a + Dest.rgb
      "SrcBlendAlpha": "ZERO", "DestBlendAlpha": "ONE", "BlendOpAlpha": "ADD",
      "RenderTargetWriteMask": ["RED", "GREEN", "BLUE"]                    // 알파 채널은 쓰지 않음
    }
  ]
}
```

**키 목록**

| 키 | 필수 | 타입 / 허용 값 | 설명 |
|---|:-:|---|---|
| `Name` | ✔ | 문자열 | 등록 이름. Material의 `"BlendState"`가 참조. **같은 이름이 이미 있으면 `같은 이름의 BlendState가 존재합니다.`를 출력하고 뒤의 것을 무시** |
| `AlphaToCoverageEnable` | ✔ | `true` · `false` | MSAA 렌더 타깃에서 픽셀 알파를 샘플 커버리지로 바꿈 |
| `IndependentBlendEnable` | ✔ | `true` · `false` | `false`면 **`RenderTargets[0]` 하나만** 읽고 나머지 항목은 무시(D3D가 전 렌더 타깃에 `[0]`을 적용). `true`면 항목 순서가 렌더 타깃 번호(최대 8개, 초과분은 잘림) |
| `RenderTargets[]` | ✔ | 객체 배열 | 렌더 타깃별 설정. 현재 모든 Pass가 렌더 타깃 1개에 그리므로 `[0]`만 의미가 있음 |
| `BlendEnable` | ✔ | `true` · `false` | 블렌딩 On/Off |
| `SrcBlend` · `DestBlend` | ✔ | Blend 계수 (아래 표) | 색(RGB) 혼합 계수 |
| `BlendOp` | ✔ | Blend 연산 (아래 표) | 색(RGB) 혼합 연산 |
| `SrcBlendAlpha` · `DestBlendAlpha` | ✔ | Blend 계수 | 알파 채널 혼합 계수 |
| `BlendOpAlpha` | ✔ | Blend 연산 | 알파 채널 혼합 연산 |
| `RenderTargetWriteMask` | ✔ | `"RED"` · `"GREEN"` · `"BLUE"` · `"ALPHA"`의 배열 | 쓸 채널. 적은 값을 **OR로 합침**(순서 무관). **빈 배열이면 마스크 0 → 아무 채널도 쓰지 않음** |

| 종류 | 허용 값 (문자열, **대문자**) | 알 수 없는 값이면 |
|---|---|---|
| Blend 계수 (`FPBlend`) | `ZERO` · `ONE` · `SRC_COLOR` · `INV_SRC_COLOR` · `SRC_ALPHA` · `INV_SRC_ALPHA` · `DEST_ALPHA` · `INV_DEST_ALPHA` · `DEST_COLOR` · `INV_DEST_COLOR` · `SRC_ALPHA_SAT` · `BLEND_FACTOR` · `INV_BLEND_FACTOR` · `SRC1_COLOR` · `INV_SRC1_COLOR` · `SRC1_ALPHA` · `INV_SRC1_ALPHA` | `ONE` |
| Blend 연산 (`FPBlendOp`) | `ADD` · `SUBTRACT` · `REV_SUBTRACT` · `MIN` · `MAX` | `ADD` |
| 쓰기 마스크 (`FPColorWriteMask`) | `RED` · `GREEN` · `BLUE` · `ALPHA` | `ALPHA`로 처리 |

> [!NOTE]
> - 위 열거형은 C++ 쪽에서 `enum class FPBlend` · `FPBlendOp` · `FPColorWriteMask`이고, `StringToFPBlend` · `StringToFPBlendOp` · `StringToFPColorWriteMask`가 문자열을 바꿉니다. 철자 오류는 위 표처럼 **조용히 기본값으로 대체**됩니다. `RenderingDevice::FPBlendToD3DBlend` 등이 `D3D11_BLEND` · `D3D11_BLEND_OP` · `D3D11_COLOR_WRITE_ENABLE`로 옮깁니다.
> - `BLEND_FACTOR`를 써도 `OMSetBlendState`의 BlendFactor가 `NULL`(= 1,1,1,1)로 고정되어 값을 바꿀 수 없습니다. `SRC1_*`는 듀얼 소스 블렌딩용으로 PS가 두 번째 출력을 내야 합니다.
> - 키가 빠지면(`RenderTargets` 안의 키 포함) 로드 중 예외가 나거나 assert가 걸립니다. 파일을 열지 못하거나 JSON 파싱에 실패하면 콘솔에 메시지만 출력하고 등록되지 않습니다.
> - `IndependentBlendEnable: false`인데 `RenderTargets`에 항목을 여러 개 적어도 **첫 항목 외에는 읽지만 D3D 객체에는 반영되지 않습니다.**

---

#### 9. RasterizerState JSON

`Assets/RasterizerState/*.json` (`LoadRasterizerState(file, owner)`, 엔진 기본 12종은 `LoadEngineAssets()`가 로드). 동작은 [Rasterizer State](#rasterizer-state-json-에셋)를 참고하세요.

```json
{
  "Name": "RS_CULLBACK_FCCW",
  "FillMode": "SOLID",
  "CullMode": "BACK",
  "FrontCounterClockwise": false,
  "DepthBias": 0,
  "DepthBiasClamp": 0.0,
  "SlopeScaledDepthBias": 0.0,
  "DepthClipEnable": true,
  "ScissorEnable": false,
  "MultisampleEnable": true,
  "AntialiasedLineEnable": true
}
```

| 키 | 필수 | 설명 |
|---|:-:|---|
| `Name` | ✔ | 등록 이름. 중복이면 `Duplicate RasterizerState name.` 출력 후 무시 |
| `FillMode` | ✔ | `"SOLID"` · `"WIREFRAME"`. 그 밖의 값은 `SOLID` |
| `CullMode` | ✔ | `"NONE"` · `"FRONT"` · `"BACK"`. 그 밖의 값은 `NONE`. **`FillMode` · `CullMode`가 없으면 JSON 접근에서 예외가 날 수 있습니다**(`operator[]`로 읽음) |
| `FrontCounterClockwise` | | 생략 시 `false` |
| `DepthBias` · `DepthBiasClamp` · `SlopeScaledDepthBias` | | 생략 시 `0` · `0.0` · `0.0` |
| `DepthClipEnable` · `MultisampleEnable` · `AntialiasedLineEnable` | | 생략 시 `true` |
| `ScissorEnable` | | 생략 시 `false` |

#### 10. SamplerState JSON

`Assets/SamplerState/*.json` (`LoadSamplerState(file, owner)`, 엔진 기본 38종은 `LoadEngineAssets()`가 로드). 동작은 [SamplerState JSON 에셋](#samplerstate-json-에셋)을 참고하세요.

```json
{
  "Name": "Filter_Shadow_Comparison_Sampler",
  "Filter": "ComparisonBiLinear",
  "AddressU": "BORDER",
  "AddressV": "BORDER",
  "AddressW": "BORDER",
  "ComparisonFunc": "LESS_EQUAL",
  "BorderColor": [1.0, 1.0, 1.0, 1.0],
  "MaxAnisotropy": 1,
  "MinLOD": 0.0,
  "MipLODBias": 0.0
}
```

| 키 | 필수 | 설명 |
|---|:-:|---|
| `Name` | ✔ | 등록 이름 = Material `Samplers[].SamplerType`에 적는 값. 중복이면 `Duplicate SamplerState name.` 출력 후 무시 |
| `Filter` | ✔ | `"Point"` · `"BiLinear"` · `"TriLinear"` · `"Anisotropic"` · `"ComparisonBiLinear"`. 그 밖의 값은 `TriLinear`. **없으면 JSON 접근에서 예외가 날 수 있습니다**(`operator[]`로 읽음) |
| `AddressU` · `AddressV` · `AddressW` | | `"CLAMP"` · `"WRAP"` · `"MIRROR"` · `"MIRROR_ONCE"` · `"BORDER"`. 생략 또는 그 밖의 값은 `CLAMP` |
| `ComparisonFunc` | | DepthStencilState와 같은 이름(`"LESS_EQUAL"` 등). 생략 시 `"NERVER"`(코드의 철자 그대로 — `NEVER`). `ComparisonBiLinear`에서만 의미 있음 |
| `BorderColor` | | `[r, g, b, a]`. 생략 시 `[1, 1, 1, 1]` |
| `MaxAnisotropy` | | 생략 시 `1`. 엔진 이방성 샘플러는 `8` |
| `MinLOD` · `MaxLOD` · `MipLODBias` | | 생략 시 `0.0` · `3.402823466e+38`(FLT_MAX) · `0.0`. 엔진 JSON에는 `MaxLOD`가 없어 FLT_MAX |

#### 11. DepthStencilArray JSON

`Assets/DepthStencilArray/*.json` (`LoadDepthStencilArray(file, owner)`). DepthStencil의 **Texture2DArray** 버전으로, 슬라이스마다 DSV를 하나씩 만들고 SRV는 배열 전체를 봅니다. **지금은 이 함수를 부르는 곳이 없고**, 엔진의 `EX)DepthStencilArray.json`도 예시일 뿐 로드되지 않습니다. Cascade Shadow Map은 JSON이 아니라 `FPAssetManager::CreateCascadeShadowMap()`이 같은 `FPDepthStencilArrayInfo`를 코드로 채워 만듭니다([Cascade Shadow Map](#cascade-shadow-map-csm)).

```json
{
  "Name": "CSM_DepthStencilArray",
  "SizeX": 2048,
  "SizeY": 2048,
  "DepthStencilFormat": "D32F",
  "ArraySize": 4,
  "ClearDepth": 1.0,
  "ClearStencil": 0,
  "MSAA": 1,
  "ShaderResource": true
}
```

| 키 | 설명 |
|---|---|
| `Name` · `SizeX` · `SizeY` · `DepthStencilFormat` · `ClearDepth` · `ClearStencil` · `MSAA` · `ShaderResource` | [DepthStencil](#depthstencil--depthstencilstate-에셋)과 같음. **모두 필수**(`operator[]`로 읽음). `ScaleX`/`ScaleY`는 구조체에만 있고 읽지 않음 |
| `ArraySize` | 슬라이스 개수(= DSV 개수) |

### FBX 변환 도구 (FBXToStaticMeshJsonTranslator)

> 위치: [`Tool/FBXToStaticMeshJsonTranslator`](Tool/FBXToStaticMeshJsonTranslator)

위에서 설명한 StaticMesh / Material / Material Instance / Texture JSON을 사람이 손으로 쓰는 대신, FBX 파일을 그대로 밀어 넣어 한 번에 뽑아내는 **독립 콘솔 툴**입니다. 엔진과 같은 `ufbx` · `nlohmann::json` 라이브러리를 그대로 가져와 쓰며(엔진 본체에는 의존하지 않음), ToonLink 데모 캐릭터의 StaticMesh/Material/Texture JSON 전체가 이 도구로 생성되었습니다.

```text
FBXToStaticMeshJsonTranslator.exe [FBX입력폴더] [Json출력폴더]
# 인자를 생략하면 실행 파일 기준 EXE/FBX, EXE/Json 폴더를 사용
```

| 단계 | 하는 일 |
|---|---|
| FBX 스캔 | 입력 폴더의 모든 `.fbx`를 읽어, **메시를 가진 노드마다** StaticMesh JSON 하나를 생성 (`Name` = 파일명 그대로, `NodeName` = `"<FBX 파일명(Stem)>_<FBX 노드 이름>"` — 서로 다른 FBX의 같은 노드 이름이 엔진의 NodeName 기준 메시 버퍼 캐시에서 충돌하지 않도록 파일명을 붙임) |
| 소켓 | 메시가 없는 자식 노드(로케이터/더미)는 `Sockets[]`로 변환 |
| Material | 메시에 연결된 첫 머티리얼마다 **기본 Material**(`<재질명>_Material.json`, 재질당 1번만 저장, `Parameters`만)과 **Material Instance**(`<재질명>_<StaticMesh이름>_MaterialInstance.json`, 메시마다 저장, 같은 `Parameters` + `Textures[]` · `Samplers[]`)를 함께 기록. `VertexShader` / `PixelShader`는 FBX에 정보가 없으므로 `DefaultVertexShader` / `DefaultPixelShader`로 채우고, `Parameters`는 엔진이 항상 읽는 `MaterialConstBuffer`(PS: `Material.BaseColor` / `Diffuse` / `Ambient` / `Emissive`)만 고정으로 생성 |
| Texture | 머티리얼에 연결된 텍스처를 **실제 이미지 파일 기준으로 중복 없이** Texture JSON으로 저장 (DDS면 `"DDS"`, 그 외엔 `"WIC"`). Material Instance의 `Textures[]`에는 FBX 텍스처 속성 이름(`material_prop`)을 `Parameter`로, 같은 속성에 텍스처가 여러 장이면 `ArrayIndex`를 붙여 기록. `Samplers[]`에는 FBX의 Wrap 설정을 `"Filter_Tri_Linear_" + Sampler_Wrap/CLAMP`로 기록 (필터 정보는 FBX에 없어 항상 Tri-Linear). 같은 `Parameter`에서 `SamplerType`이 겹치는 샘플러는 하나로 합침 Texture JSON에는 FBX에서 큐브맵을 구분할 수 없어 항상 `"CubeMap": false`를 기록 |

- `Material.Emissive`는 FBX 값과 무관하게 항상 `[0, 0, 0, 0]`으로 기록합니다 (필요하면 JSON에서 직접 수정). 색은 `[r, g, b, a]` 배열로 기록됩니다.
- 툴은 셰이더를 모르므로 **`Parameter` 이름이 HLSL 변수 이름과 다를 수 있습니다.** 엔진은 이름이 셰이더와 일치해야 하므로, 사용할 셰이더(예: 기본 PS의 `TexDiff` · `Smpler`)에 맞게 생성된 JSON의 `Parameter`를 직접 수정해야 합니다.
- FBX 머티리얼의 **Two Sided(`double_sided`)** 설정이 켜져 있으면 두 Material JSON에 `"TwoSided": true`를 기록합니다 (엔진 `FPMaterial::TwoSided`와 같은 의미).
- 두 Material JSON(기본 Material · Material Instance) 모두에 **`"BlendState": "BS_ADD"` · `"Details": "Opaque"` · `"bIsSky": false` · `"bUsePlanarForwardReflections": false`를 항상 같은 값으로 기록**합니다 (엔진 기본값과 동일. 예전에 기록하던 `"DepthStencilState": "DS_DEPTH_ON"`은 더 이상 쓰지 않음). 불투명/반투명/Masked를 자동으로 구분하지는 않으므로 필요하면 JSON에서 직접 수정하세요. 기존에 변환해 둔 JSON에 이 키들이 없으면 엔진이 같은 기본값을 씁니다.
- 빌드된 실행 파일이 `Tool/FBXToStaticMeshJsonTranslator/EXE/`에 포함되어 있습니다.
- 출력 폴더 아래 `StaticMesh/`, `Material/`, `Texture/` 하위 폴더가 자동으로 만들어집니다.
- 생성된 JSON은 그대로 게임 프로젝트의 `Assets/`에 복사해 쓸 수 있으며, `GameProjectLoader.cpp`의 `LoadAssets()`에서 **Texture → Material → StaticMesh** 순서로 호출만 추가하면 됩니다 (실제 이미지 · FBX 파일도 함께 복사해야 함).
- 엔진 쪽 `FPAssetManager::LoadFbxData`와 **노드 탐색 로직이 일치해야** 같은 결과가 나오므로, FBX 구조를 바꾸는 작업을 할 때는 이 둘을 함께 확인해야 합니다.

### FBX 변환 도구 (FBXToStaticMeshPBRJsonTranslator)

> 위치: [`Tool/FBXToStaticMeshPBRJsonTranslator`](Tool/FBXToStaticMeshPBRJsonTranslator) · 솔루션의 `Tools` 폴더에 추가됨

위 변환 도구를 복사해 **Material만 [PBR](#pbr-metallic--roughness)용으로 바꾼** 콘솔 툴입니다. StaticMesh · Socket · Texture 변환 방식과 사용법은 같습니다.

```text
FBXToStaticMeshPBRJsonTranslator.exe [FBX입력폴더] [Json출력폴더]
```

| Material 항목 | FBX(ufbx PBR 속성)에서 읽는 값 | 값이 없을 때 |
|---|---|---|
| `PixelShader` | 고정 `DefaultPBRPixelShader` (VS는 `DefaultVertexShader`) | — |
| `Material.Metallic` | `pbr.metalness` | `0.0` |
| `Material.Roughness` | `pbr.roughness` | `0.5` |
| `Material.AmbientOcclusion` | `pbr.ambient_occlusion` | `1.0` |
| `Material.Specular` | `pbr.specular_factor` | `0.5` |
| `Material.Emissive` | `pbr.emission_color × pbr.emission_factor` | factor `0.0` → 발광 없음 |
| `Material.NormalStrength` · `EmissiveIntensity` | FBX에서 읽지 않음 | `1.0` 고정 |

- `Material.Diffuse` · `Ambient`는 만들지 않습니다. `BaseColor`를 읽는 방식과 `TwoSided` · `BlendState` · `Details` 기록은 원래 툴과 같습니다.
- **`DefaultPBRPixelShader`에는 텍스처 변수가 없습니다.** 텍스처가 있는 모델은 Material Instance의 `PixelShader`를 직접 만든 PBR 셰이더(예: `FrigatePBRPixelShader`)로 바꾸고, `Textures[].Parameter`(FBX 속성 이름)를 셰이더 변수 이름과 맞춰야 합니다.
- 실행 파일은 `EXE/`에 포함돼 있고, `EXE/FBX/` · `EXE/JSON/`의 내용은 `.gitignore`로 제외됩니다. `Libraries/` 바로 아래의 `ufbx` · `json` 파일은 하위 폴더(`Ufbx/` · `nlohmann/`)와 중복이며 프로젝트는 하위 폴더 쪽을 씁니다.

---

## 🛠 Build 시스템

### 요구 사항

| 항목 | 내용 |
|---|---|
| IDE | Visual Studio 2022 (Platform Toolset **v143**) |
| 언어 표준 | C++17, Unicode |
| SDK | Windows SDK 10.0 (Direct3D 11, DXGI 1.6, XInput, D3DCompiler) |
| 구성 | `Debug` / `Release` × `x64` / `x86` |

### 솔루션 구성

| 프로젝트 | 유형 | 참조 | 비고 |
|---|---|---|---|
| `Engine/ForestPearlEngine` | Static Library | → **게임 프로젝트** | HLSL 컴파일(FxCompile) 포함 |
| `Runners/Runner` | Application (Console) | → `ForestPearlEngine` | `DirectXTK.lib` 링크, 패키징 타깃 |
| `Games/Release_Game/TEST_Panokseon` | Static Library | — | **엔진이 현재 참조.** `Release` 솔루션 폴더. 판옥선 + PlanarReflection 바닥 Dev 테스트 ([Panokseon · TurtleShip · TextureCompression](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) |
| `Games/Release_Game/TEST_TurtleShip` · `TEST_TextureCompression` | Static Library | — | **솔루션에 없음**(폴더와 `.vcxproj`만 있음). 위와 같은 절 |
| `Games/Release_Game/TEST_DECAL` | Static Library | — | **솔루션에서 제외됨**(폴더와 `.vcxproj`는 남아 있음, 예전 `Dev` 솔루션 폴더는 지금 비어 있음). 이전에 엔진이 참조하던 [Screen Space Decal](#screen-space-decal) 확인용 프로젝트 |
| `Games/Release_Game/TEST_CubeField` · `TEST_Effect_CubeField` | Static Library | — | **솔루션에 없음**(폴더와 `.vcxproj`만 있음). [CubeField](#-dev-테스트-프로젝트--cubefield) |
| `Games/Release_Game/TEST_PBR` | Static Library | — | **솔루션에서 제외됨**(폴더와 `.vcxproj`는 남아 있음, 원래도 `Dev` 폴더) |
| `Games/Release_Game/DEMO_UI` · `DEMO_Audio` · `PROTO2` | Static Library | — | **솔루션에서 제외됨**(폴더와 `.vcxproj`는 남아 있음) |
| `Games/Release_Game/DEMO_WATER` · `DEMO_WATER_SHIP` | Static Library | — | **솔루션에서 제외됨**(폴더와 `.vcxproj`는 남아 있음) |
| `Games/Release_Game/Tri_World` | Static Library | — | **솔루션에서 제외됨**(폴더와 `Tri_World.vcxproj`는 남아 있음) |
| `Tool/FBXToStaticMeshJsonTranslator` · `FBXToStaticMeshPBRJsonTranslator` | Application (Console) | — | 에셋 변환 도구 |

빌드 순서는 **TEST_Panokseon.lib → ForestPearlEngine.lib → Runner.exe** 입니다.
엔진 프로젝트가 게임 프로젝트를 참조하므로, 게임이 구현한 Hook 함수가 최종 실행 파일에 함께 링크됩니다.

### 외부 라이브러리

| 라이브러리 | 위치 | 용도 | 연결 방식 |
|---|---|---|---|
| DirectXTK | `Libraries/DirectXTK` | `SpriteBatch`, `SpriteFont`, `WICTextureLoader`, `DDSTextureLoader` | 헤더 `Inc/`, 라이브러리 `Bin/Desktop_2022/$(Platform)/$(Configuration)/DirectXTK.lib` |
| ufbx | `Libraries/Ufbx` | FBX 로딩 | `ufbx.c`를 엔진에 포함해 컴파일 |
| nlohmann/json | `Libraries/nlohmann` | JSON 파싱 | 헤더 전용 |
| FMOD Core API | `Libraries/FMOD` | 소리 재생 ([Audio 시스템](#-audio-시스템-fmod)) | 헤더 `inc/`, 라이브러리 `lib/x64/` — Runner가 Debug `fmodL_vc.lib` · Release `fmod_vc.lib`를 링크하고 PostBuild로 `fmodL.dll` / `fmod.dll`을 출력 폴더에 복사 |

### Visual Studio 설정

프로젝트 속성은 저장소의 `.vcxproj`에 이미 들어 있습니다.
**①** 은 clone 후 PC마다 직접 해야 하는 설정이고, **② ~ ⑤** 는 새 게임 프로젝트를 만들거나 설정을 점검할 때 확인하는 항목입니다.

#### ① clone 후 직접 해야 하는 설정

`.vs/`, `*.vcxproj.user`, `**/Bin/`은 git에 포함되지 않으므로 아래 항목은 저장소에 저장되지 않습니다.

| # | 항목 | 설정 방법 |
|:-:|---|---|
| 1 | 워크로드 | Visual Studio Installer → **C++를 사용한 데스크톱 개발** (MSVC v143, Windows 10/11 SDK) |
| 2 | DirectXTK 라이브러리 | `Engine/ForestPearlEngine/Libraries/DirectXTK/DirectXTK_Desktop_2022.sln`을 열어 `Debug\|x64`, `Release\|x64`를 각각 빌드 → `Bin/Desktop_2022/x64/<구성>/DirectXTK.lib` 생성. x86으로 빌드하려면 `Win32` 구성도 빌드 |
| 3 | 시작 프로젝트 | 솔루션 탐색기 → **Runner** 우클릭 → **시작 프로젝트로 설정**. 엔진과 게임은 정적 라이브러리라 실행할 수 없음 |
| 4 | 솔루션 플랫폼 | 도구 모음에서 **x64** 선택. 패키징은 `Release\|x64`에서만 동작 |
| 5 | 디버깅 작업 디렉터리 | Runner 속성 → 디버깅 → 작업 디렉터리 = `$(ProjectDir)` (기본값 유지). Debug 구성은 작업 디렉터리 기준 `../../Games/…`, `../../Engine/…`에서 에셋을 읽음 |
| 6 | 시스템 로캘 | Windows 시스템 로캘 **한국어** 기준. 엔진의 C++ 소스는 **UTF-8(BOM)** 또는 ASCII로 바뀌었지만, HLSL 셰이더와 일부 게임 · Runner 소스는 아직 CP949(ANSI)입니다. 렌더러가 `Font/굴림9k.sfont`를 좁은 문자열 경로로 엶 |

> [!CAUTION]
> 프로젝트에 `/utf-8` 컴파일 옵션을 추가하지 마세요. 남아 있는 BOM 없는 CP949 소스의 한글 문자열과 주석이 깨지고, 좁은 문자열 리터럴(예: `굴림9k.sfont` 경로)의 실행 인코딩도 UTF-8로 바뀝니다.

#### ② 게임 프로젝트 속성

프로젝트 우클릭 → 속성. 구성 **모든 구성**, 플랫폼 **모든 플랫폼**으로 두고 설정합니다.

| 속성 페이지 | 항목 | 값 |
|---|---|---|
| 구성 속성 → 일반 | 구성 형식 | **정적 라이브러리(.lib)** |
| 구성 속성 → 일반 | 플랫폼 도구 집합 | Visual Studio 2022 (v143) |
| 구성 속성 → 일반 | C++ 언어 표준 | ISO C++17 표준 (`/std:c++17`) |
| 구성 속성 → 고급 | 문자 집합 | **유니코드 문자 집합 사용** (엔진 API가 `TCHAR` 문자열을 주고받음) |
| C/C++ → 일반 | 추가 포함 디렉터리 | `$(SolutionDir)Engine` |
| C/C++ → 미리 컴파일된 헤더 | 미리 컴파일된 헤더 | 사용 안 함 |
| 구성 속성 → 일반 | 출력 디렉터리 | 기본값 유지 (x64 기준 `$(SolutionDir)x64\$(Configuration)\`) |

- 프로젝트 위치는 `Games/Release_Game/<이름>/<이름>.vcxproj` 이어야 합니다.
- **폴더 이름 = 프로젝트 이름 = `FPPathManager::Get().Initialize("<이름>")`** 을 모두 같게 맞춥니다. 프로젝트 이름은 패키징된 exe 이름이 됩니다.
- Level / StaticMesh JSON은 **기존 항목 추가**로 넣어 두면 편집하기 편합니다. 빌드에는 참여하지 않습니다.

#### ③ 솔루션 연결 (참조)

| 순서 | 작업 |
|:-:|---|
| 1 | 솔루션 폴더 `Games/Release` 우클릭 → 추가 → 기존 프로젝트 → 게임 `.vcxproj` |
| 2 | **ForestPearlEngine** → 참조 우클릭 → **참조 추가** → 게임 프로젝트 체크 |
| 3 | 같은 창에서 이전 게임 프로젝트의 체크 해제 |

> [!IMPORTANT]
> 엔진이 참조하는 `Games/Release_Game` 아래 프로젝트는 **정확히 1개**여야 합니다.
> 0개이거나 2개 이상이면 패키징 스크립트가 실패하고, 2개 이상이면 어느 게임의 Hook 함수가 링크될지 보장되지 않습니다.

#### ④ 엔진 · Runner 프로젝트 속성 (확인용)

| 프로젝트 | 속성 | 값 |
|---|---|---|
| ForestPearlEngine | 구성 형식 | 정적 라이브러리(.lib) |
| | C/C++ → 일반 → 추가 포함 디렉터리 | `$(SolutionDir)Engine/ForestPearlEngine/Libraries/DirectXTK/Inc` |
| | 참조 | 게임 프로젝트 1개 |
| Runner | 구성 형식 | 애플리케이션(.exe) |
| | 링커 → 시스템 → 하위 시스템 | 콘솔 (로그용 콘솔 창이 게임 창과 함께 열림) |
| | C/C++ → 일반 → 추가 포함 디렉터리 | `$(SolutionDir)Engine/ForestPearlEngine/Libraries/DirectXTK/Inc` |
| | 링커 → 일반 → 추가 라이브러리 디렉터리 | `$(SolutionDir)Engine\ForestPearlEngine\Libraries\DirectXTK\Bin\Desktop_2022\$(Platform)\$(Configuration)` |
| | 링커 → 입력 → 추가 종속성 | `DirectXTK.lib` + Debug `fmodL_vc.lib` / Release `fmod_vc.lib` |
| | 링커 → 일반 → 추가 라이브러리 디렉터리 (추가분) | `$(SolutionDir)Engine\ForestPearlEngine\Libraries\FMOD\lib\x64` |
| | C/C++ → 일반 → 추가 포함 디렉터리 (추가분) | `$(SolutionDir)Engine/ForestPearlEngine/Libraries/FMOD/inc` |
| | 빌드 이벤트 → 빌드 후 이벤트 | `copy /Y …\FMOD\lib\x64\fmodL.dll`(Debug) / `fmod.dll`(Release) `"$(OutDir)"` |
| | 참조 | ForestPearlEngine |

`D3D11`, `dxgi`, `d3dcompiler`, `dxguid`, `Xinput`은 엔진 소스의 `#pragma comment(lib, …)`로 링크되므로 따로 설정하지 않습니다. `dxguid.lib`는 [Shader Reflection](#shader-reflection-동작-구조)이 쓰는 `D3DReflect` / `ID3D11ShaderReflection`의 GUID 때문에 추가되었습니다 (`Renderers/RenderingDevice.h`).

#### ⑤ HLSL 파일 속성

셰이더 파일을 프로젝트에 추가하면 Visual Studio가 HLSL 컴파일 대상으로 처리합니다.
기본값은 진입점 `main`, 출력 `$(OutDir)%(Filename).cso`이므로 **파일마다** 속성을 바꿔야 합니다 (파일 우클릭 → 속성, 모든 구성 / 모든 플랫폼).

| 속성 페이지 | 항목 | Vertex Shader | Pixel Shader |
|---|---|---|---|
| HLSL 컴파일러 → 일반 | 진입점 이름 | `VS_Main` | `PS_Main` |
| HLSL 컴파일러 → 일반 | 셰이더 형식 | 꼭짓점 셰이더 (`/vs`) | 픽셀 셰이더 (`/ps`) |
| HLSL 컴파일러 → 일반 | 셰이더 모델 | Shader Model 5.0 (`/5_0`) | Shader Model 5.0 (`/5_0`) |
| HLSL 컴파일러 → 출력 파일 | 개체 파일 이름 | `$(ProjectDir)\Assets\ShaderResource\bin\%(Filename).vso` | `$(ProjectDir)\Assets\ShaderResource\bin\%(Filename).pso` |

컴파일하지 않을 참고용 파일(`.fx` 등)은 구성 속성 → 일반 → **빌드에서 제외 = 예**로 설정합니다.

> [!NOTE]
> HLSL 소스는 `Assets/Shader/`가 아니라 **`Assets/ShaderResource/`** 아래에 둡니다. `Assets/Shader/`는 [셰이더 JSON](#셰이더-json)(`LoadVertexShader` / `LoadPixelShader`가 읽는 등록 정보)만 들어가는 별도 폴더입니다 ([`FPPathManager::GetAssetShaderPath`](#에셋-루트)가 실제로 참조하는 경로도 `ShaderResource/bin/`(Debug) · `ShaderResource/`(Release)입니다).
>
> 라이팅 디버깅 중인 일부 셰이더(`DefaultVertexShader` · `WindmillWingBody` 등)는 HLSL 컴파일러 → 명령줄 속성에서 **최적화 사용 안 함**(`DisableOptimizations = true`)이 켜져 있습니다. 전체 셰이더에 적용된 것은 아니라 파일마다 속성을 확인해야 합니다.
>
> Tri_World의 `TerrainPixelShader` · `BoxPixelShader` · `TreePixelShader` · `WindmillWingBody` PS는 `#include "PixelLight.hlsli"`로 **Engine 프로젝트의** `Assets/ShaderResource/`에 있는 파일을 참조하므로, HLSL 컴파일러 → 일반 → **추가 포함 디렉터리**에 `$(SolutionDir)Engine\ForestPearlEngine\Assets\ShaderResource\`를 추가해 둬야 컴파일됩니다 (`Tri_World.vcxproj`의 해당 `FxCompile` 항목에 `AdditionalIncludeDirectories`로 설정됨).

#### 프로젝트 템플릿

`GameTemplate/ForestPearlEngineGameBase_TriWorld_Ver2.0.zip`은 Visual Studio **프로젝트 템플릿**입니다(이전의 `TriWorldTemplate_Ver1.0.zip`을 대체). 안에는 `Tri_World.vcxproj` · `.filters`와 `Player` · `Windmill` · `Terrain` · `Tree` · `UI` 등의 소스, `ASSETS/LEVEL/Triworld.json` · `ASSETS/STATICMESH/*.json` 일부가 들어 있습니다.

1. zip 파일을 압축을 풀지 않은 채 `문서\Visual Studio 2022\Templates\ProjectTemplates\`에 복사합니다.
2. Visual Studio를 다시 시작합니다.
3. 솔루션에서 추가 → 새 프로젝트 → `ForestPearlEngineGameBase_TriWorld_Ver2.0`을 선택하고, 위치를 `Games\Release_Game\`으로 지정합니다.

> [!NOTE]
> 템플릿은 ②의 프로젝트 속성을 그대로 담고 있지만, 포함된 소스는 이전 버전 API 기준입니다
> (예: `FPAssetManager::LoadLevelData` → 현재는 `FPAssetLoader::LoadLevelData(…, AssetOwner)`).
> 소스는 현재 `Tri_World`를 기준으로 맞춰야 빌드됩니다.

### 빌드 절차

1. [Visual Studio 설정](#visual-studio-설정)의 ①을 마칩니다 (DirectXTK 빌드, 시작 프로젝트, x64).
2. `ForestPearlEngine.sln`을 엽니다.
3. 구성을 선택하고 **Runner**를 빌드합니다. 참조에 따라 게임 → 엔진 → Runner 순으로 빌드됩니다.

| 구성 | 결과 | 실행 |
|---|---|---|
| `Debug\|x64` | `x64/Debug/Runner.exe` | Visual Studio에서 F5. 에셋을 소스 폴더에서 직접 읽음 |
| `Release\|x64` | `x64/Release/<게임이름>.exe` + `x64/Release/Assets/` | 폴더째 배포 가능 |

### 셰이더 빌드

엔진 프로젝트의 **FxCompile** 항목이 HLSL을 컴파일합니다.

| 소스 | 종류 | 진입점 | 모델 | 출력 |
|---|:-:|---|:-:|---|
| `Assets/ShaderResource/DefaultVertexShader.vsh` | Vertex | `VS_Main` | 5.0 | `Assets/ShaderResource/bin/DefaultVertexShader.vso` |
| `Assets/ShaderResource/DefaultPixelShader.psh` | Pixel | `PS_Main` | 5.0 | `Assets/ShaderResource/bin/DefaultPixelShader.pso` |
| `Assets/ShaderResource/DefaultShader.fx` | — | — | — | 빌드 제외 |

게임 프로젝트의 셰이더도 같은 방식으로 `Assets/ShaderResource/bin/`에 출력하도록 설정합니다. 엔진은 `Debug|x64`와 `Release|x64` 모두 이 경로로 출력하며, Tri_World도 `Release|x64`에서 `.vsh`는 Vertex, `.psh`는 Pixel 셰이더(Shader Model 5.0)로 컴파일하도록 설정이 추가되었습니다 (`TerrainVertexShader` · `TerrainPixelShader` · `TreePixelShader` · `WindmillWingBody`).

### Release 패키징

`Runner.vcxproj`의 `PackageReleaseGame` 타깃이 **Release|x64 빌드 직후** `Build/PackageGame.ps1`을 실행합니다.

```mermaid
flowchart TD
    A["Runner 빌드 완료<br/>Release x64"] --> B["PackageGame.ps1<br/>-SolutionDir -RunnerExe"]
    B --> C["ForestPearlEngine.vcxproj에서<br/>ProjectReference 검색"]
    C --> D{"Games/Release_Game 아래<br/>참조 개수"}
    D -->|"0개 또는 2개 이상"| X["Packaging Failed"]
    D -->|"1개"| E["게임 이름 = vcxproj 파일명"]
    E --> F["Runner.exe를 게임이름.exe로 복사<br/>(Runner.exe는 지우지 않음)"]
    F --> G["Release/Assets 삭제 후 재생성"]
    G --> H["엔진 Assets 복사"]
    H --> I["게임 Assets 복사<br/>같은 파일은 게임이 덮어씀"]
    I --> J["Packaging Complete"]
```

> 패키징은 이제 `Runner.exe`를 **삭제하지 않습니다.** 디버깅 · 프로파일링 실행 파일 경로가 기본값 `$(TargetPath)`(= `Runner.exe`)라서, 지워 버리면 Visual Studio Performance Profiler 등이 실행 파일을 찾지 못하기 때문입니다. 기존 `<게임이름>.exe`가 있으면 지우고 새로 복사합니다.

에셋 복사 규칙:

- `ShaderResource` 폴더를 제외한 모든 항목(`Shader/*.json` 포함)을 그대로 복사합니다.
- 셰이더는 `ShaderResource/bin/*`만 `Assets/ShaderResource/`로 복사합니다 (`bin` 폴더와 HLSL 소스는 포함되지 않음).

```text
x64/Release/
├── TEST_Panokseon.exe
├── Runner.exe            (원본은 그대로 남음)
├── fmod.dll              (Runner PostBuild가 복사)
└── Assets/
    ├── Font/
    ├── Level/
    ├── Model/
    ├── Shader/          *.json
    ├── ShaderResource/  *.vso, *.pso
    ├── Sound/ · SoundResource/   (Audio를 쓰는 게임)
    ├── StaticMesh/
    ├── Material/
    ├── Texture/
    └── TextureResource/
```

### 실행할 게임 바꾸기

1. 게임 프로젝트를 `Games/Release_Game/<이름>/`에 두고 솔루션에 추가합니다.
2. `ForestPearlEngine` 프로젝트의 **참조**를 해당 게임 프로젝트 하나로 교체합니다.
3. 게임의 `RegistProjectName()`에서 `FPPathManager::Get().Initialize("<이름>")`을 폴더 이름과 같게 지정합니다.
4. `Assets/GameProject.json`(ProjectName · StartLevel · GameSetting)을 반드시 추가하고 `RegistProjectName()`에서 `LoadGameProject("GameProject.json")`을 호출합니다 ([GameProject JSON](#1-gameproject-json) 참고). 파일이 없거나 형식이 틀리면 엔진이 `GameProject.json 로딩 오류`를 출력하고 부팅을 멈춥니다.

> `Runners/Runner/ReleaseGameProject.props`에는 `GameProjectName`, `GameAssetDir` 매크로가 정의되어 있으나, `GameProjectName`은 `DEMO_WATER`로 남아 있어 엔진이 참조하는 `TEST_Panokseon`과 **값이 다릅니다**. 이 매크로를 읽는 다른 프로젝트 파일은 저장소에서 찾지 못했고, 현재 패키징은 엔진 프로젝트의 참조를 기준으로 동작합니다(`.props` 값은 그대로 두었으니 필요하면 직접 맞추세요).

> [!NOTE]
> `Games/Release_Game`에는 **`Tri_World`** · **`DEMO_WATER_SHIP`**(Water · Frigate/Cannon · PBR 데모) · **`DEMO_WATER`**(Ocean 데모) · **`DEMO_UI`**([UI 시스템 데모](#-demo-프로젝트--demo_ui)) · **`DEMO_Audio`**([Audio 시스템 데모](#-demo-프로젝트--demo_audio)) · **`TEST_CubeField`** · **`TEST_Effect_CubeField`**([Instancing 테스트](#-dev-테스트-프로젝트--cubefield), 솔루션에 없음) · **`PROTO2`**(대포 모듈 + Ocean 프로토타입) · **`TEST_PBR`**([PBR Dev 테스트](#-dev-테스트-프로젝트--test_pbr)) · **`TEST_DECAL`**([Screen Space Decal Dev 테스트](#-dev-테스트-프로젝트--test_decal)) · **`TEST_TurtleShip`** · **`TEST_TextureCompression`** · **`TEST_Panokseon`**([선박 · 텍스처 압축 Dev 테스트](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 폴더가 있습니다. `ForestPearlEngine.sln`에 포함된 게임은 **`TEST_Panokseon`뿐**이고(`Release` 솔루션 폴더), 나머지 `Tri_World` · `DEMO_WATER_SHIP` · `DEMO_WATER` · `DEMO_UI` · `DEMO_Audio` · `PROTO2` · `TEST_PBR` · `TEST_DECAL` · `TEST_TurtleShip` · `TEST_TextureCompression`은 폴더와 `.vcxproj`만 남아 있습니다. `ForestPearlEngine.vcxproj`의 **`ProjectReference`는 `TEST_Panokseon.vcxproj` 하나**라서 그대로 빌드하면 `TEST_Panokseon.exe`가 만들어집니다. 다른 게임을 실행하려면 위 절차 1~2번대로 그 프로젝트를 솔루션에 다시 추가하고 참조를 바꾸세요. 두 게임을 동시에 참조할 수는 없습니다. 예전에 있던 더미 프로젝트(`Test_SphereMap` · `Car` · `Ship` · `Lambert_Light` · `ShaderCode_Triangle`)는 삭제됐습니다.

---

## 📝 콘텐츠 프로그래머 가이드

`Games/Release_Game/Tri_World`를 기준으로 게임을 만드는 순서입니다.

### 0. 프로젝트 만들기

- [Visual Studio 설정](#visual-studio-설정)의 ② 게임 프로젝트 속성, ③ 솔루션 연결을 따라 프로젝트를 만듭니다 ([프로젝트 템플릿](#프로젝트-템플릿) 사용 가능).
- 구성 형식 **정적 라이브러리**, C++17, 유니코드, 추가 포함 디렉터리 `$(SolutionDir)Engine`
- 엔진 헤더는 `#include "ForestPearlEngine/..."` 형태로 포함합니다.
- [실행할 게임 바꾸기](#실행할-게임-바꾸기) 절차로 엔진에 연결합니다.

### 1. GameProjectLoader.cpp — 엔진 Hook 구현

엔진이 부팅 중 호출하는 함수 3개를 구현합니다. (예전의 `LoadLevel()` · `ReturnStartLevel()`은 사라졌습니다 — Level 목록은 `GameAssets.json`의 `Levels`, 시작 Level은 `GameProject.json`의 `StartLevel`)

| 함수 | 호출 시점 | 할 일 |
|---|---|---|
| `RegistProjectName()` | 윈도우 생성 전 | Project 이름만 하드코딩(`FPPathManager::Initialize`) + `GameProject.json` 로드 (ProjectName · StartLevel · 창 크기 · MSAA · AF · 전체화면) |
| `LoadClassRegist()` | 엔진 에셋 로드 다음 | 클래스 등록 |
| `LoadAssets()` | `LoadClassRegist` 다음 | `GameAssets.json`(Manifest)으로 Shader · Texture · Material · StaticMesh 등 등록 |

```cpp
#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "Player.h"
// ...

void RegistProjectName()
{
    // Asset Root를 정해야 JSON을 읽을 수 있으므로 Project 이름만 코드에 하드코딩 (폴더 이름과 동일)
    FPPathManager::Get().Initialize("Tri_World");

    // Assets/GameProject.json 하나로 ProjectName · StartLevel · GameSetting을 로드
    // (GameSetting = 창 크기 · MSAA · AF · 전체화면. ProjectSetting()은 엔진이 나중에 직접 호출)
    FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
    AssetLoader->LoadGameProject("GameProject.json");
}

void LoadClassRegist()
{
    FPGameProjectClassRegistry* Registry =
        static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

    Registry->Register<GameMode>("GameMode");
    Registry->Register<GameController>("GameController");
    Registry->Register<Player>("Player");
    // Level JSON · GameMode · StaticMesh JSON에서 이름으로 쓰는 모든 클래스
}

void LoadAssets()
{
    FPAssetLoader* Loader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

    Loader->LoadAssetManifest("GameAssets.json", AssetOwner::User);   // Asset 목록은 Assets/GameAssets.json 에 적음
}
```

#### Asset Manifest (JSON 기반 에셋 로딩)

엔진 · 게임의 에셋 등록 목록은 코드가 아니라 **Manifest JSON**에 있습니다. Hook(`LoadEngineAssets` · `RegistProjectName` · `LoadAssets`)은 그대로 두고, 안에서 JSON 하나만 읽습니다. `LoadClassRegist()`는 JSON으로 옮기지 않았습니다. (ProjectName · StartLevel · GameSetting은 `GameProject.json` 한 파일, Level 목록은 `GameAssets.json`의 `Levels`입니다.)

| 파일 | 위치 | 읽는 곳 | Owner |
|---|---|---|---|
| `EngineAssets.json` | `Engine/ForestPearlEngine/Assets/` | `EngineLoader.h`의 `LoadEngineAssets()` → `LoadAssetManifest("EngineAssets.json", AssetOwner::Engine)` | `Engine` (Engine Asset Root 기준) |
| `GameAssets.json` | `Games/Release_Game/<Project>/Assets/` | `LoadAssets()` → `LoadAssetManifest("GameAssets.json", AssetOwner::User)` | `User` (Game Asset Root 기준) |
| `GameProject.json` | 〃 | `RegistProjectName()` → `LoadGameProject("GameProject.json")` (ProjectName · StartLevel · GameSetting) | `User` |

```json
{
    "Levels": [ { "Name": "TriWorld", "Path": "TriWorld.json" } ],
    "PreLoad": {},
    "Load": {
        "StaticMesh": [ "Terrain/Terrain_StaticMesh.json" ],
        "Material":   [ "Terrain/Terrain_Material.json" ]
    }
}
```

`Levels`(선택)는 `[ { "Name": "<LevelName>", "Path": "<Level/ 폴더 기준 경로>" } ]` 배열이고, `LoadAssetManifest`가 `PreLoad` · `Load` 뒤에 `LoadLevelData(Name, Path, Owner)`로 등록합니다. 경로가 Asset Root를 벗어나거나 이름이 겹치면 다른 Asset과 같은 방식으로 로딩 오류가 됩니다. `GameProject.json`의 `StartLevel`은 여기 등록된 이름이어야 합니다.

- **AssetOwner는 JSON에 적지 않습니다.** 어떤 Hook이 어떤 Manifest를 읽느냐로 정해집니다. `BuiltIn*` Type은 Engine Manifest에서만 쓸 수 있습니다 (게임 Manifest에 쓰면 오류).
- **지원 Type 21종**: `BuiltInStaticMesh` · `BuiltInMaterial` · `BuiltInVertexShader` · `BuiltInPixelShader` · `BuiltInRenderTargetTexture2D` · `BuiltInDepthStencil` · `VertexShader` · `PixelShader` · `GeometryShader` · `RenderTargetTexture2D` · `DepthStencil` · `DepthStencilArray` · `DepthStencilState` · `BlendState` · `RasterizerState` · `SamplerState` · `Texture` · `Texture2DArray` · `StaticMesh` · `Material` · `Sound`. 쓰지 않는 Type은 생략합니다. 각 항목은 해당 `Assets/<Type>/` 폴더 기준 상대 경로이고, 개별 Asset JSON의 형식은 그대로입니다. 폴더를 자동으로 훑지 않으며, 반복문으로 만들던 경로(`Image_0 ~ Image_63` 등)도 전부 풀어서 적습니다.
- **처리 순서**: `LoadAssetManifest`는 Manifest를 **한 번만 읽고 Parsing · 형식 검증**해서 PreLoad / Load / Levels 항목을 문자열로 보관할 뿐 Asset을 등록하지 않습니다. 등록은 `PreLoad` 그룹 전부(`RegisterPreLoadAssets`, Engine → Game 순) → `Load` 그룹 + `Levels`(`RegisterLoadAssets`, Loading Loop에서 프레임마다 제한된 개수 · 시간씩)입니다. 그 안에서 Type 순서는 코드(`FPAssetLoader.cpp`의 표)가 정하며 JSON 키 순서와 무관합니다. `PreLoad`는 Loading Screen이 쓰는 Asset만 담고(엔진 쪽은 `EngineAssets.json`에 있음), 같은 항목을 `Load`에 또 적을 필요가 없습니다 (적어도 한 번만 처리).
- **중복 · 오류**: 같은 (Owner · Type · 정규화한 경로)가 두 번 나오면 한 번만 처리합니다(`PreLoad`가 우선). `..`로 Asset Root를 벗어나는 경로, 지원하지 않는 Type, 열 수 없거나 파싱에 실패하는 파일은 오류입니다. 서로 다른 JSON이 **같은 에셋 이름**을 등록하는 것도 오류로 취급하므로, 게임이 엔진과 이름이 같은 에셋(예: `BS_FX_ALPHA`)을 다시 등록하지 마세요.
- **오류 처리**: 오류는 `[FPAssetLoader] 오류 : Manifest / Type / Path / Owner / 원인` 형태로 `std::cerr`에 남고 누적됩니다(`HasLoadError()` · `ResetLoadError()`). 하나가 실패해도 나머지는 계속 등록하며, `PreInitialize()`가 `RegistProjectName()`(`GameProject.json`) · `LoadEngineAssets()` · `LoadAssets()`(= Manifest 읽기) · `PreLoad()` 뒤에 `HasLoadError()`를 확인해 오류가 있으면 초기화를 중단하고, `Load` 그룹 등록 중 오류는 `AssetLoadingLoop()`가 중단합니다. 등록에 실패한 Asset은 요청 상태(`RequestedAssetKeys`)에서 빼고 실패 상태(`FailedAssetKeys`)로 따로 기록해 다시 시도할 수 있습니다. `StartLevel`이 `Levels`에 등록돼 있는지는 모든 Level이 등록된 Loading 완료 시점에 확인합니다.
- **배포**: `Build/PackageGame.ps1`이 `Assets`의 자식을 통째로 복사하므로 Manifest도 같이 배포됩니다.
- 새 에셋 추가 = ① Asset JSON · 원본 파일 추가 ② Manifest의 해당 Type 배열에 상대 경로 한 줄 추가 (코드 수정 없음).

#### 비동기 Asset Loading

`AllAssetDataCreate()`가 Main Thread에서 FBX 읽기 · Tangent 계산 · GPU Resource 생성을 한꺼번에 하느라 화면이 멈추던 문제를 해결하는 구조입니다. **기존 JSON Manifest · Hook · 개별 Asset JSON 형식은 그대로**이고, 새 `FPAssetLoadingSystem`(SubSystem)이 Loading 작업과 Thread를 관리합니다.

| 클래스 | 역할 |
|---|---|
| `FPAssetLoader` | Manifest 읽기 · Parsing · 보관, PreLoad / Load / Levels 등록 (`RegisterPreLoadAssets` · `RegisterLoadAssets`) |
| `FPAssetManager` | Asset 데이터 보관, **GPU Resource 생성 작업**(`FPAssetCreateJob`)의 목록 만들기 · 실행 (`CollectAssetCreateJobs` · `ExecuteAssetCreateJob` · `CreatePreLoadAssets`), FBX CPU 변환(`LoadFbxCPUData`, static) |
| `FPAssetLoadingSystem` | Worker Thread · PendingTaskQueue · CompletedTaskQueue · Loading 상태 · 진행률 · 완료 판단 · 종료 (FBX Task + Texture Task) |
| `Renderer` | `LoadingScreenRenderPass()` : Quad2D + Material로 Loading Screen 출력 |
| `ForestPearlEngine` | `PreLoad()` · `AssetLoadingLoop()` · Device 복구 연동 |

```text
PreInitialize : ... LoadEngineAssets / LoadAssets (Manifest 읽기만) -> PreLoad() (등록 + GPU 동기 생성)
AssetLoadingLoop :
  Main   : MessagePump -> (Device 소실이면 RecoverDevice) -> FPAssetLoadingSystem::Tick(프레임 Budget 안에서)
             1) 완료된 FBX CPU 데이터 수신 -> AddMeshData(이동) -> MeshBuffer 생성 작업 추가
             2) Manifest Asset 등록 (프레임당 MaxRegisterPerTick 개 · FrameBudgetMs) -> 새 StaticMesh 의 FBX Task 생성
             3) 등록이 끝나면 GPU Resource 생성 작업 목록을 만들고 남은 시간만큼 실행
           -> LoadingScreenRenderPass -> Present
  Worker : FBX 읽기(ufbx) -> 삼각형화 -> Tangent -> 중복 정점 제거 -> BoundingBox -> CompletedTaskQueue
완료 : BakeBRDFLUT -> Initialize(OpenLevel · BeginPlay) -> GameLoop
```

- **PreLoad** : `EngineAssets.json`의 `PreLoad`에 Loading Screen이 쓰는 Quad2D Mesh · `DefaultQuad2DVertexShader` · `DefaultUIImagePixelShader` · BackBufferDepthStencil · State · `LoadingWhite` 텍스처 · `DefaultLoadingScreenMaterial` / `DefaultLoadingBarMaterial`을 두었습니다. `GameAssets.json`의 `PreLoad`에는 프로젝트의 Loading Screen용 Texture · Material을 넣을 수 있습니다. PreLoad로 만든 Asset은 `CreatedAssetKeys`에 기록되어 일반 Load 과정에서 다시 만들지 않습니다.
- **Texture는 기존 DDS 생성 방식 그대로 Worker가 만듭니다** : `ID3D11Device`의 리소스 생성 함수는 멀티스레드에서 호출해도 안전하므로, Worker가 `CreateDDSTextureFromFileEx`를 **Immediate Context 없이**(`RenderingDevice::CreateDDSTextureFromFileNoContext`) 호출해 파일 읽기 · 헤더 해석 · GPU Texture 생성까지 하고, Main Thread는 완성된 SRV를 넘겨받아 등록만 합니다(`AddPrecreatedTexture` → `MakeTexture`). Immediate Context가 필요한 경우는 Worker가 만들지 않고 Main Thread가 기존 `Create*FromFile`로 만듭니다(`Main 직접 생성 N개`로 집계) : **WIC(PNG · JPG · BMP)** 와 **Mip이 1개뿐인 무압축 DDS**(DirectXTK가 `GenerateMips`로 Mip을 자동 생성). `FPAssetManager.cpp`의 내부 함수 `DdsNeedsImmediateContext`가 DDS 헤더만 읽어 판별합니다. **Device 소실 복구**는 `RecoverDevice()`가 먼저 Worker를 정지(`PauseWorkers`, 실행 중 Task가 끝날 때까지 대기)하고 옛 Device로 만든 GPU Texture를 모두 버린 뒤(`DiscardWorkerGpuResults`) Device를 교체하며, 버려진 Texture는 `MakeTexture`가 파일에서 다시 만듭니다. Texture Array는 모든 Texture가 만들어진 뒤 작업이 추가됩니다.
- **FBX는 파일 단위 Task** : 같은 FBX(Owner + 정규화한 경로)는 StaticMesh JSON이 여러 개여도 한 번만 읽고, 필요한 `NodeName`만 기록해 두었다가 결과가 오면 존재 여부를 확인합니다.
- **Thread 경계** : Worker Thread는 CPU 데이터(`FPMeshData`, `ufbx_scene` 주소는 담지 않음)만 만들고, `FPAssetManager`의 공유 Map · `RenderingDevice` · `Renderer`에는 접근하지 않습니다. 등록과 GPU Resource 생성은 모두 Main Thread입니다. Queue 접근에만 Mutex를 쓰고 FBX 변환 중에는 풀어 둡니다. 완료 Queue의 개수 · 크기가 한도(`MaxCompletedCount` · `MaxCompletedMegabytes`)에 닿으면 Worker가 `condition_variable`로 대기합니다.
- **완료 조건** : Manifest 등록 완료 · Pending / Running / Completed Queue 비어 있음 · FBX Task 모두 처리 · GPU 작업 모두 실행 · 오류 없음 · `StartLevel` 등록 확인. Pending Queue가 비었다는 이유만으로 완료로 보지 않습니다.
- **오류 · 종료** : Worker의 예외는 `try/catch`로 잡아 결과(`FPFbxLoadResult::Error`)로 전달합니다. 창을 닫으면 `RequestCancel()` → ufbx `progress_cb`로 실행 중 FBX 읽기도 중단 → `Finalize()`가 모든 Worker를 `join()`합니다(정상 Loading 중 프레임마다 join하지 않음).
- **Device 소실** : Loading 중에는 `RecoverDevice()`가 이미 만들어 둔 Asset(`CreatedAssetKeys`)만 다시 만들고, 아직 만들지 않은 Asset은 작업 Queue가 이어서 만듭니다. BRDF LUT는 Loading이 끝난 뒤에만 다시 굽습니다.
- **`FPSystemTimer`** 는 `std::mutex`로 보호되어 Thread에서 호출해도 안전합니다 (Worker는 경과 시간만 계산해 결과로 넘기고 로그는 Main Thread가 남깁니다).
- **`AllAssetDataCreate()`** 는 일반 초기화에서 더 이상 호출하지 않습니다. 동기 모드(`Async: false`)와 Device 소실 복구(Loading 완료 후)에서만 쓰입니다.

**측정 (PROTO2 · Release x64 · VSync 끔 · FBX 6개 / StaticMesh 648개 / Texture 757개 / Sound 16개, 한 번씩 측정한 값이라 오차가 있음)**

| 방식 | Asset Loading 전체 | Loading 중 화면 | FBX 읽기 (Worker 누적) | 첫 Loading Screen 출력 | 최대 Loading Frame |
|---|--:|---|--:|--:|--:|
| 동기 (`Async: false`) | 8.0초 | **멈춤** (Frame 0개) | — | — | — |
| 비동기 Worker 1개 | 7.0초 | 갱신 | 6.6초 | 19.6ms | 162ms |
| 비동기 Worker 2개 | 5.6초 | 갱신 | 7.0초 | 16.9ms | 159ms |
| 비동기 Worker 4개 | 4.7초 | 갱신 | 7.9초 | 17.5ms | 165ms |

- 동기 첫 실행(디스크 캐시 없음)은 24초였고 위 표는 캐시가 데워진 뒤 값입니다. 최대 Frame 160ms 안팎은 Texture · Sound 하나를 만드는 단일 GPU/FMOD 작업이 길어서이며, Asset 작업 사이에서만 시간을 검사하므로 이런 작업은 더 나눌 수 없으면 한도를 넘습니다.
- **기존 동기 `LoadFbxData`는 같은 FBX를 반복해서 읽었습니다** : StaticMesh의 `NodeName`이 FBX 노드와 다르면(PROTO2 `turtleshipHD`의 532개) "이미 읽었는지"를 알 수 없어 StaticMesh마다 10MB FBX를 통째로 다시 읽었고, 이 경우 Loading이 5분 넘게 걸렸습니다. 지금은 동기 경로도 FBX 파일 단위로 한 번만 읽습니다 (위 동기 값은 이 수정 후).
- **Texture Worker 효과 (PROTO2 · Release · DDS 761개, 켬 / 끔)** : Main Thread의 Texture 생성 시간이 **1.2초 → 약 0.01초**로 사라졌습니다(Worker 2개 : 1.28 → 0.015초, 4개 : 1.17 → 0.010초). Texture 작업은 Worker가 대신 하며 CPU 시간으로 1.5 ~ 2.1초가 듭니다. 반면 **Loading 전체 시간은 같습니다**(Worker 2개 6.6초 / 6.7초, 4개 5.3초 / 5.2초) : 전체 시간은 가장 큰 FBX 변환이 정하는 경로(critical path)라 Texture를 병렬로 돌려도 줄지 않습니다. 이득은 Main Thread가 Texture 업로드에서 해방되어 프레임당 Asset 작업 여유가 늘고 Loading 화면이 더 부드러워지는 쪽입니다(최대 프레임 160 ~ 190ms는 그대로 : Sound 등 다른 단일 작업이 원인).
- **데이터 정리** : PROTO2의 `turtleshipHD` 165개 · `panokseon` 367개 StaticMesh의 `NodeName` 접두어가 FBX 파일 이름(`turtleshipHD_` · `panokseon_`)과 달라 메시를 못 찾던 문제를 JSON에서 고쳤습니다(FBX 실제 노드 목록과 대조해 532개 모두 일치 확인). `Icosphere_StaticMesh.json`의 FBX 경로(`turtleship/…` → `KM/turtleship/…`)도 바로잡았습니다. `muzzlef1sq0.dds`(557×335) · `P1_1_Title.dds`(1024×579)는 BC3(DXT5)인데 크기가 4의 배수가 아니라 D3D11이 거부하던 파일이라, 4의 배수 크기(556×336 · 1024×580)의 무압축 DDS(Mip 포함)로 다시 만들었습니다. **BC 압축 DDS는 가로 · 세로가 4의 배수여야 합니다.**
- Debug 빌드는 STL 검사 때문에 FBX 변환이 Release의 수십 배 느려 성능 비교에 쓸 수 없습니다.

`GameProject.json`의 선택 항목 `Loading` (없으면 기본값) :

| 키 | 기본 | 설명 |
|---|:-:|---|
| `Async` | `true` | `false`면 기존처럼 Loading Screen 없이 모두 등록하고 동기로 생성 (성능 비교용) |
| `WorkerThreadCount` | `2` | FBX Worker Thread 개수. 코어 수 · FBX 크기 · 메모리를 보고 정하며 늘린다고 항상 빨라지지는 않음 (PROTO2 Release 측정은 아래 참고) |
| `FrameBudgetMs` | `8` | Main Thread가 한 Tick에서 등록 · GPU 생성에 쓰는 최대 시간(ms). Asset 작업 사이에서 검사 |
| `MaxRegisterPerTick` | `64` | 한 Tick에서 등록하는 Manifest 항목 최대 개수 |
| `MaxCompletedCount` / `MaxCompletedMegabytes` | `8` / `256` | 완료 Queue에 쌓아둘 FBX 결과의 개수 · CPU 데이터 크기 한도 |
| `TextureWorker` | `true` | `false`면 Texture 파일 읽기 · 디코딩을 Main Thread에서 함 (FBX는 그대로 Worker). 성능 비교 · 문제 확인용 |
| `StrictAssetCheck` | `false` | `true`면 FBX에 없는 Mesh Node · 중복 NodeName · 읽지 못한 FBX를 Loading 오류로 처리. 기본은 경고만 출력 (NodeName 접두어가 FBX와 맞지 않는 기존 데이터도 기존 동기 방식처럼 계속 실행됨) |
| `LoadingMaterial` | (엔진 기본) | PreLoad에 등록한 Material 이름. Vertex Shader는 `DefaultQuad2DVertexShader`로 고정됨 |
| `ShowProgressBar` | `true` | 진행률 Bar · 문구 표시 |
| `BarColor` / `BarBackColor` / `BackgroundColor` | — | `[r, g, b, a]`. `BackgroundColor`는 엔진 기본 배경 Material의 Tint |

```json
{ "ProjectName": "PROTO2", "StartLevel": "Proto2", "GameSetting": { ... },
  "Loading": { "WorkerThreadCount": 2, "FrameBudgetMs": 8, "LoadingMaterial": "LoadingScreen_Material" } }
```

#### 클래스 등록 규칙

> [!WARNING]
> **등록 이름은 반드시 등록하는 C++ 클래스 이름과 같아야 합니다** (대소문자 포함).
>
> ```cpp
> Registry->Register<Player>("Player");   // ✔ 클래스 이름 = 등록 이름
> Registry->Register<Player>("Hero");     // ✘ 이름이 다름
> Registry->Register<Windmill>("Player"); // ✘ 다른 클래스의 이름
> ```

레지스트리는 문자열과 타입이 일치하는지 검사하지 않습니다. 등록 이름은 데이터와 코드가 클래스를 가리키는 유일한 수단이며, 아래 모든 곳에서 **클래스 이름**으로 사용됩니다.

| 이름을 사용하는 곳 | 예 |
|---|---|
| Level JSON `gamemode` | `"gamemode": "GameMode"` |
| Level JSON `actors[].class` | `"class": "Tree"` |
| `FPAGameMode::ControllerList` | `ControllerList.push_back("GameController")` |
| StaticMesh JSON `Material` | `"Material": "CB2Material"` |
| `FPGameplayStatics` | `GetActorOfClass(GetWorld(), "Player")` → 결과를 `static_cast<Player*>`로 사용 |
| `FPWorld::SpawnActor` | `SpawnActor("Tree", "RuntimeTree")` |

| 잘못된 등록 | 결과 |
|---|---|
| 사용하는 이름이 등록되어 있지 않음 | Level 로드 · Controller 생성 · `SpawnActor`에서 `nullptr` 역참조로 종료. GameMode는 콘솔에 `…의 Class가 존재하지 않음`을 출력한 뒤 World 초기화에서 종료. `GetActorOfClass`는 `nullptr` 반환(`GetAllActorsOfClass`는 빈 결과) |
| 다른 클래스의 이름으로 등록 | 엉뚱한 클래스가 생성되고, 이름을 믿고 `static_cast`한 코드가 잘못된 타입을 다룸 |
| 같은 이름으로 두 번 등록 | 경고 없이 나중 등록이 앞의 것을 덮어씀 |
| Material 이름이 등록되어 있지 않음 | 기본 `FPMaterial` 사용 (오류 없음) |

그 밖의 조건:

- 등록하는 클래스는 `FPObject`를 상속하고 **기본 생성자**가 있어야 합니다.
- Level JSON · GameMode · StaticMesh JSON · `FPGameplayStatics`에서 이름으로 쓰는 클래스는 **모두** 등록해야 합니다.
- **`FPEffectSystem` 계열은 별도 함수 `RegisterEffectSystem<T>("이름")`** 으로 등록합니다. `Register<T>`와 달리 `FPObject`가 아니라 `FPEffectSystem`을 상속해야 하고(`static_assert`), **같은 이름이나 같은 타입을 두 번 등록하면 Debug 빌드에서는 `assert`로 멈춥니다**(Release에서는 검사가 사라져 나중 등록이 덮어씀)([Effect System](#effect-system-fpeffectsystem)).

### 2. GameMode — 사용할 Controller 지정

```cpp
class GameMode : public FPAGameMode { /* Initialize / BeginPlay / Tick override */ };

void GameMode::Initialize()
{
    ControllerList.push_back("GameController");   // 0번 = Player Controller
    __super::Initialize();                        // 여기서 Controller가 생성됨
}
```

### 3. Controller — 키 매핑과 전역 입력

```cpp
void GameController::Initialize()
{
    // ① 매핑: Input Action 이름, 키, Modifier
    GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'W', { ESwizzle::YZX, ENegative::Positive });
    GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'S', { ESwizzle::YZX, ENegative::Negative });
    GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'A', { ESwizzle::XYZ, ENegative::Negative });
    GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'D', { ESwizzle::XYZ, ENegative::Positive });
    GetInputComponent().AddMappingKey("IA_SetMoveTriangel",
        static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_LSTICK), { ESwizzle::XYZ, ENegative::Positive });

    // ② 바인딩: Controller 자신에게 바인딩한 함수는 Possess 대상과 무관하게 호출됨
    GetInputComponent().BindMethod("IA_NextActor", this, EKeyState::Down, &GameController::NextPawn);

    __super::Initialize();
}

void GameController::NextPawn(FInputValue Value)
{
    ControllPawnIndex = (ControllPawnIndex + 1) % ControllPawnSize;
    Possess(ControllPawn[ControllPawnIndex]);
}
```

### 4. Actor / Pawn — 컴포넌트 조립

| 베이스 | 용도 | Tri_World 예 |
|---|---|---|
| `FPActor` | 배치만 하는 오브젝트 | `Terrain`, `Tree`, `Grid`, `Axis`, `UI` |
| `FPPawn` | Possess 대상 | `Player`, `Windmill`, `WindmillWing`, `TripleWindmillWing`, `TripleWingWindmill` |

```cpp
void Player::Initialize()
{
    // 메시를 Root로
    Mesh = new FPStaticMeshComponent(this, "ToonLinkTriangle_StaticMesh");
    SetRootComponent(Mesh);

    // 자식 컴포넌트
    ShieldPivot = new FPSceneComponent(this);
    ShieldPivot->SetupAttachment(Mesh);
    ShieldPivot->SetRelativeLocation({ 0.0f, 2.0f, 0.0f });

    // 3인칭 카메라
    SpringArm = new FPSpringArmComponent(this);
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 50.0f;
    SpringArm->SetRelativeRotation({ 30.0f, 0.0f, 0.0f });
    SpringArm->bUsePawnControlRotation = true;

    PlayerCamera = new FPCameraComponent(this);
    PlayerCamera->SetupAttachment(SpringArm);

    // 입력 바인딩 + Possess
    FPAController* Controller = GetWorld()->GetController(0);
    Controller->GetInputComponent().BindMethod("IA_SetMoveTriangel", this, EKeyState::Pressed, &Player::Move);
    Controller->Possess(this);
}

void Player::Move(FInputValue Value)
{
    float Delta = GetWorld()->GetGameTimer()->DeltaTime();
    RootComponent->AddWorldOffset({ Value.X * 10.0f * Delta, 0.0f, Value.Y * 10.0f * Delta });
}

void Player::Tick()
{
    // ... 로직
    __super::Tick();   // 필수: 컴포넌트 트랜스폼 갱신
}
```

**생명주기**

| 함수 | 시점 | 권장 작업 |
|---|---|---|
| `Initialize()` | 레벨의 모든 액터가 생성된 뒤 | 컴포넌트 생성, 입력 바인딩 |
| `BeginPlay()` | 모든 액터의 `Initialize()` 이후 | 다른 액터 검색, Attach |
| `Tick()` | 매 프레임 | 로직 후 `__super::Tick()` |

> [!CAUTION]
> 소멸 처리는 아직 구성되지 않았습니다. 액터와 컴포넌트를 런타임에 `delete`하지 말고 `SetActive(false)`로 숨기세요.
> 자세한 내용은 [알려진 문제 — 소멸 처리](#-알려진-문제--소멸-처리)를 참고하세요.

### 5. 컴포넌트 레퍼런스

#### `FPSceneComponent` — 트랜스폼 계층

| 분류 | 함수 |
|---|---|
| 부착 | `SetupAttachment(Parent, SocketName = "")`, `DetachFromComponent()`, `GetAttachmentRoot()` |
| 설정 (부모 기준) | `SetRelativeLocation`, `SetRelativeRotation`, `SetRelativeScale3D` |
| 설정 (월드 기준) | `SetWorldLocation`, `SetWorldRotation`, `SetWorldScale3D` |
| 증분 | `AddLocalOffset`, `AddLocalRotation`(자신의 축 기준 회전), `AddRelativeLocation`, `AddRelativeRotation`(부모 축 기준 회전), `AddWorldOffset`, `AddWorldRotation` |
| 조회 | `GetComponentTransform / Location / Rotation / Quat / Scale`, `GetRelativeTransform / Location / Rotation / Scale3D`, `GetSocketTransform(name)` |
| 방향 벡터 | `GetForwardVector()` · `GetRightVector()` · `GetUpVector()` — 월드 회전 행렬의 행(DX 왼손 좌표계: Right `+X`, Up `+Y`, Forward `+Z`). `FPActor`에도 `GetActorForwardVector()` · `GetActorRightVector()` · `GetActorUpVector()`가 있고 RootComponent의 값을 돌려줍니다 |
| Bounds | `GetBounds()` — 로컬 Bounds(`CalculateBounds()`, 기본은 원점 · 반지름 1 상자)를 월드 행렬(`Scale × Rotation × Location`)로 변환한 `FPBoxSphereBounds`를 **호출할 때마다 다시 계산**해 반환. `FPStaticMeshComponent`는 메시의 AABB를 씀. `FPActor::GetBounds()` · `FPWorld::GetBounds()`도 있음 ([Bounds](#bounds-aabb--boxspherebounds)) |

월드 변환은 `Scale = 부모 × 로컬`, `Rotation = 부모 사원수 × 로컬 사원수`, `Location = 부모 위치 + Rotate(부모 회전, 로컬 위치 × 부모 스케일)`로 계산합니다. Socket에 붙은 경우 부모 대신 Socket의 월드 Transform을 사용합니다.

#### `FPStaticMeshComponent` — 메시 렌더링

```cpp
auto* Body = new FPStaticMeshComponent(this, "Windmill_Body_StaticMesh");  // LoadStaticMesh 이름
```

| 함수 | 설명 |
|---|---|
| `SetActive(bool)` | 렌더링 On/Off. `false`면 Render List 생성 단계에서 제외됨 |
| ~~`SetPriority(int)`~~ | **삭제됨.** 메시는 카메라 거리로 자동 정렬됩니다([Mesh 정렬](#mesh-정렬-카메라-거리)). 기존 게임 코드의 `SetPriority` 호출은 지워야 컴파일됩니다 |
| `SetCastShadow(bool)` | Cascade Shadow Map에 그릴지 여부(`FPMeshComponent`, 기본 `true`). `false`여도 **그림자를 받는 것**은 PS가 결정하므로 계속 받습니다 ([Cascade Shadow Map](#cascade-shadow-map-csm)) |
| `SetMaterial(FPMaterialInterface*)` | Material 교체 ([상수 버퍼 운용 시 유의사항](#8-커스텀-material과-상수-버퍼)) |
| `SetStaticMesh(name)` | 메시 교체. `RegistMeshRenderList()`가 **이전 렌더 항목을 먼저 해제**하고 다시 등록하므로(정렬용 Bounds도 새 메시로 다시 계산) 두 메시가 함께 그려지지 않습니다. 이전 `FPStaticMesh` 객체는 여전히 해제하지 않음 ([알려진 문제](#-알려진-문제--소멸-처리)) |
| `SetCustomDepthStencil(bool)` / `GetCustomDepthStencil()` | 이 메시를 `CustomDepthStencilPass`(Opaque만)에 그릴지 여부. 기본 `false` ([Depth Pre-Pass](#depth-pre-pass)) |
| `SetStencilRefValue(int)` / `GetStencilRefValue()` | `CustomDepthStencil`에 쓸 스텐실 값(StencilRef). `0 ~ 255`로 잘림, 기본 `0`. **`1`은 Wall(가림막) 전용 값**으로 예약되어 있어 `CustomDepthStencilPass`에서는 건너뛰고 `OpaqueRenderPass`가 `BackBufferDepthStencil`에만 기록합니다 ([Depth Pre-Pass](#depth-pre-pass)) |
| `GetSocketTransform(name)` | Socket의 월드 Transform |

> Fill(Solid / Wireframe) · Cull(뒷면 제거)은 컴포넌트별이 아니라 렌더러 전역 설정입니다.
> `ForestPearlEngine::GetGameEngine().SetbFill(bool)` / `SetbCull(bool)`로 바꾸며, `MeshRenderPass`와 `GizmoRenderPass`에 모두 적용됩니다.

#### `FPCameraComponent` — 카메라

| 멤버 | 기본값 | 설명 |
|---|---|---|
| `Fov` | 45° | 시야각 |
| `Aspect` | 960 / 600 | 화면비 |
| `Zn` / `Zf` | 1 / 1000 | 근/원 평면 (`Zf` 기본값은 예전 `300`) |
| `ProjectionMode` | `Perspective` | 투영 방식 `Perspective` / `Orthographic` ([투영 모드](#투영-모드-perspective--orthographic)) |
| `OrthoWidth` | `100.0` | `Orthographic`일 때 가로 폭(월드 단위). 세로는 `OrthoWidth / Aspect` |
| `Active` | `true` | 사용 여부 |

컴포넌트의 월드 위치·회전으로 View 행렬을 만들기 때문에, SpringArm이나 다른 컴포넌트에 붙이는 것만으로 카메라가 움직입니다.

| 함수 | 설명 |
|---|---|
| `SetProjectionMode(Mode)` | `Perspective` / `Orthographic` 전환. 모드를 바꾸는 즉시 `ProjectionMatrix`를 다시 계산(`Tick()`에서도 매 프레임 계산). `Get` 함수와 `SetOrthoWidth`는 없고 멤버가 `public` |
| `SetPostProcessMaterial(MaterialName)` | 이 카메라에 PostProcess Material을 걸거나(로드된 Material 이름) 뗌(`""`). 내부적으로 `MakeMaterial(이름, bPostProcess = true)`로 **새 `FPMaterial` 인스턴스**를 만들어 소유하므로, 다른 메시와 Material을 공유하지 않습니다 ([PostProcess](#postprocess-camera-단위)) |
| `GetPostProcessMaterial()` | 현재 걸려 있는 PostProcess Material(`FPMaterialInterface*`). 없으면 `nullptr` |

#### `FPSpringArmComponent` — 스프링 암

| 멤버 | 설명 |
|---|---|
| `TargetArmLength` | 자식(카메라)이 놓이는 거리. 암의 전방(+Z) 반대 방향 |
| `bUsePawnControlRotation` | `true`면 부모 회전 대신 **Controller의 회전**을 사용 |

Pawn에서 `AddControllerYawInput(v)`, `AddControllerPitchInput(v)`를 호출하면 카메라가 회전합니다.

#### `FPSceneCaptureComponent2D` — 씬을 텍스처로 캡처

| 멤버 | 기본값 | 설명 |
|---|---|---|
| `Fov` / `Aspect` / `Zn` / `Zf` | 45° / 960·600 / 1 / 300 | 투영 파라미터. `Zf` 기본값만 `FPCameraComponent`(1000)와 다름 |
| `ProjectionMode` / `OrthoWidth` | `Perspective` / `100.0` | 투영 방식과 직교 가로 폭 ([투영 모드](#투영-모드-perspective--orthographic)). `SetProjectionMode(Mode)` · `SetOrthoWidth(float)` · `GetProjectionMode()`로 다루며 **Set은 Projection 행렬을 즉시 다시 계산** |
| `RenderTarget` / `DepthStencil` | `"BackbufferRenderTarget"`(소문자 b) / `"BackBufferDepthStencil"` | 캡처한 씬을 그릴 대상. 거울 데모는 `"Mirror_RenderTarget"` / `"Mirror_DepthStencil"`로 바꿈. 기본값인 `"BackbufferRenderTarget"`은 실제 에셋이 아니므로 `SetRenderTarget`을 부르지 않으면 매 프레임 로그만 남고 아무것도 그려지지 않음 |
| `CaptureEveryFrame` / `CaptureThisFrame` | `true` / `true` | `false`로 두고 필요할 때만 `CaptureScene()`을 부르면 그 프레임에만 캡처(실시간 매핑 대신 스냅샷 용도) |
| `AddHiddenActor(FPActor*)` / `RemoveHiddenAcotr` / `EmptyHiddenActor` | — | 이 캡처에서 **빼고** 그릴 액터 지정. 거울 자신처럼 캡처 카메라 바로 앞의 메시를 숨겨 무한 반사를 막는 용도 |

컴포넌트의 월드 위치·회전으로 View/Projection을 계산하는 방식은 `FPCameraComponent`와 같습니다. 실제로 화면에 비추는 것은 `FPSceneCaptureComponent2D` 자신이 아니라, 매 프레임 `SceneCaptureRenderPass`가 이 컴포넌트가 등록해 둔 값으로 씬을 그려 `RenderTarget`을 채우는 쪽입니다 — 그 결과 텍스처를 Material에서 쓰려면 Material JSON의 `Textures[]`에 `"TextureType": "RenderTargetTexture2D"`로 같은 이름을 지정합니다([SceneCapture · RenderTarget](#scenecapture--rendertarget-mirror-데모) 참고).

#### `FPOceanComponent` — 바다 표면

`Cells` · `OceanPlaneSize`를 설정하면 격자 Mesh를 만들고 Gerstner Wave로 움직이는 수면을 그립니다. 함수 목록과 제한은 [Ocean (Gerstner Wave)](#ocean-gerstner-wave)를 참고하세요.

#### `FPGizmoGridComponent` · `FPGizmoAxisComponent` — Grid / Axis

```cpp
// Grid::Initialize()
GridComponent = new FPGizmoGridComponent(this, "Grid");        // 두 번째 인자 = 기즈모 메시 이름 (VertexBuffer 키, 기즈모마다 고유하게)
SetRootComponent((FPSceneComponent*)GridComponent);

// Axis::Initialize()
AxisComponent = new FPGizmoAxisComponent(this, "Axis");        // X 빨강 / Y 초록 / Z 파랑
SetRootComponent((FPSceneComponent*)AxisComponent);
```

생성자가 기본값(`GIZMO_GRIDINFO` / `GIZMO_AXISINFO`)으로 라인 메시를 만들어 `FPGizmoRenderProxyList`에 등록합니다.
기즈모는 `GizmoRenderPass`에서 `LINELIST`로 그려지며, 메시와 같은 Material · 상수 버퍼 규칙을 따릅니다. `SetActive`, `SetPriority`를 제공합니다.

#### `FPTextComponent` — 화면 텍스트

```cpp
FPTextComponent* Text = new FPTextComponent();
Text->SetTextData(&bShow, 10, 10, { 1.0f, 1.0f, 0.0f, 1.0f }, _T("Hello"));
//                 ↑ 표시 여부 bool의 주소 (여러 텍스트가 하나의 플래그를 공유 가능)
```

좌표는 클라이언트 영역 픽셀, 색은 RGBA(0~1)입니다. 내용이 바뀌면 `SetTextData`를 다시 호출합니다.

#### `FPInputComponent` — 입력

Controller가 소유합니다. `GetWorld()->GetController(0)->GetInputComponent()`로 접근하며 `AddMappingKey`, `BindMethod`를 제공합니다 ([Input 시스템](#-input-시스템) 참고).

#### `FPMovementComponent`

`UpdatedComponent`를 가지는 골격만 정의되어 있습니다.

### 6. Socket과 Attach

```cpp
// 액터를 다른 액터의 Root 메시 Socket에 부착
AttachToActor(Body, "WingPoint1");

// 액터를 특정 컴포넌트에 부착 (Socket 이름은 생략 가능)
AttachToComponent(ShieldPivot);
AttachToComponent(Hand, "TorchPoint");     // 컴포넌트의 Socket에 부착

// 컴포넌트를 Socket에 부착
Wing1->SetupAttachment(Body, "UpScaleWingPoint1");

// 분리
DetachFromActor();
```

- Socket은 StaticMesh JSON의 `Sockets`에 정의합니다.
- Socket 이름이 없거나 찾을 수 없으면 부모 컴포넌트의 Transform에 붙습니다.
- Attach 후 `SetRelative*`로 Socket 기준 오프셋을 조정합니다.

### 7. 유틸리티

```cpp
// 액터 검색 (ClassRegistry에 등록한 이름)
FPActor* P = FPGameplayStatics::GetActorOfClass(GetWorld(), "Player");

std::vector<FPActor*> Windmills;
FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "Windmill", Windmills);

// 시간
float Delta = GetWorld()->GetGameTimer()->DeltaTime();

// 런타임 스폰 (Initialize → BeginPlay 즉시 호출)
FPActor* NewTree = GetWorld()->SpawnActor("Tree", "RuntimeTree");

// 엔진 기능
ForestPearlEngine::GetGameEngine().SetZEnable(false);              // 깊이 테스트
ForestPearlEngine::GetGameEngine().GetAdapterDescription(0);       // GPU 이름
ForestPearlEngine::GetGameEngine().StopEngine();                   // 종료
```

### 8. 커스텀 Material과 상수 버퍼

셰이더에 값(색, 시간, 비율 등)을 넘기는 방식이 **Shader Reflection 기반**으로 바뀌었습니다. 이전처럼 `FPMaterial`을 상속해 `AddConstantBuffer` / `UpdateConstantBuffer`로 슬롯을 직접 등록하지 않고, **HLSL에 `cbuffer`를 선언하고 Material JSON에 그 이름과 변수 이름을 적으면** 엔진이 오프셋과 슬롯을 알아서 계산합니다 ([Material JSON](#material-json)).

#### 작성 순서

**① HLSL — `cbuffer`를 선언 (엔진 예약 `b0 ~ b2`를 피함)**

```hlsl
// Assets/ShaderResource/Pulse.psh
cbuffer PulseConstBuffer : register(b4)        // 이름이 JSON의 "ConstantBuffer"가 됨
{
    float4 TintColor;
    float  Speed;
    float2 UVScroll;                           // float ~ float4와 그 배열만 사용 가능
};

Texture2D    TexDiff : register(t0);           // 이름이 JSON의 "Parameter"가 됨
SamplerState Smpler  : register(s0);
```

**② Material JSON — 값 · 텍스처 · 샘플러를 이름으로 연결**

```json
{
  "Material": {
    "Name": "Pulse_Material",
    "VertexShader": "DefaultVertexShader",
    "PixelShader": "PulsePixelShader",
    "Parameters": [
      { "Type": "PS", "ConstantBuffer": "MaterialConstBuffer",
        "Values": { "Material.BaseColor": [1,1,1,1], "Material.Diffuse": [1,1,1,1],
                    "Material.Ambient": [1,1,1,1],   "Material.Emissive": [0,0,0,0] } },
      { "Type": "PS", "ConstantBuffer": "PulseConstBuffer",
        "Values": { "TintColor": [1.0, 0.5, 0.0, 1.0], "Speed": 2.0, "UVScroll": [0.1, 0.0] } }
    ],
    "Textures": [ { "Type": "PS", "Parameter": "TexDiff", "Asset": "Brick", "TextureType": "Texture2D" } ],
    "Samplers": [ { "Type": "PS", "Parameter": "Smpler", "SamplerType": "Filter_Tri_Linear_Sampler_Wrap" } ]
  }
}
```

기본 Mesh PS(`DefaultPixelShader`, `PixelLight.hlsli` 포함)를 쓰면 `MaterialConstBuffer`(`"Type": "PS"`, BaseColor · Diffuse · Ambient · Specular · Roughness · Emissive)를 **반드시** Parameters에 적어야 합니다. 이 값이 라이트 계산(`CalculateLight`)에 쓰이기 때문입니다.

**③ C++ — 런타임에 값 바꾸기**

```cpp
FPMaterialInterface& Mat = Mesh->GetMaterial();

FPVector4 Tint = { 1.0f, 0.2f, 0.2f, 1.0f };
Mat.SetParameter(FPShaderType::PS, "PulseConstBuffer", "TintColor", Tint);       // float4
Mat.SetParameter(FPShaderType::PS, "PulseConstBuffer", "Speed", 3.0f);           // float
Mat.SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Emissive", FPVector4(1, 1, 1, 1));

FPVector4 Out;
if (Mat.GetParameter(FPShaderType::PS, "PulseConstBuffer", "TintColor", Out)) { /* Out 사용 */ }

// 배열 변수의 특정 요소만 (float4 Colors[4]; 의 2번째)
Mat.SetParameterElement(FPShaderType::PS, "PulseConstBuffer", "Colors", 1, { 0.0f, 1.0f, 0.0f, 1.0f });

// 텍스처 · 샘플러 교체
Mat.SetNamedTexture(FPShaderType::PS, "TexDiff", "Checker_dds", Texture2D);
Mat.SetNamedSampler(FPShaderType::PS, "Smpler", Filter_Tri_Linear_Sampler_Wrap);
```

| 함수 (`FPMaterialInterface`) | 설명 |
|---|---|
| `SetParameter(Type, CB, Name, 값)` | 값은 `float` · `FPVector2/3/4` · `std::vector<float>`. 성공하면 `true`, 변수를 못 찾거나 **값 개수가 맞지 않으면 `false`** |
| `GetParameter(Type, CB, Name, Out)` | 위와 같은 타입으로 읽기 (`const`) |
| `SetParameterElement` / `GetParameterElement` | 배열 변수의 `ArrayIndex`번째 요소만 쓰기 / 읽기 |
| `SetNamedTexture(Type, HLSL이름, 에셋이름, TextureType, ArrayIndex = 0)` | 텍스처 변수에 에셋 연결. 변수가 없거나 `TextureType`이 셰이더 선언과 다르면 `false` |
| `SetNamedSampler(Type, HLSL이름, SamplerType, ArrayIndex = 0)` | 샘플러 변수에 SamplerState 에셋 이름(`std::string`) 지정. PS 샘플러만 허용 |
| `SetTwoSided` / `GetTwoSided` | 양면 렌더링 |
| `SetBlendState` / `GetBlendState` | 이 Material이 쓸 BlendState 에셋 이름 (기본 `"BS_ADD"`). `Get`은 `std::string*` |
| `SetDetail` / `GetDetail` | 그리는 서브 패스 `FPMaterialDetail`(`Opaque`(기본) · `Masked` · `Translucent`) |
| `SetIsSky` / `GetIsSky` | `true`이면 Sky 서브 패스(`Details` 무시). 기본 `false` |
| `SetUsePlanarForwardReflections` / `GetUsePlanarForwardReflections` | 반사면 Material 여부. 기본 `false` |
| `GetReflectionData()` | 리플렉션된 변수 · 텍스처 · 샘플러 목록 (`FPShaderReflectionData`) |

제거된 함수: `SetBaseColor` · `SetDiffuse` · `SetAmbient` · `SetEmissive`와 각 `Get*`, `SetTexture` · `SetTextureSampler` · `AddTexture` · `DeleteTexture` · `GetTextureList`. 색은 `SetParameter(VS, "MaterialConstBuffer", "Material.BaseColor", 값)`처럼 바꿉니다.

#### ⚠️ 유의사항

| 항목 | 이유 / 어기면 |
|---|---|
| **cbuffer는 `float` 계열만 쓴다** | 행렬 · `int` · `uint` · `bool` · 구조체 배열이 JSON에 적은 cbuffer 안에 하나라도 있으면 그 Material은 **생성 실패**(`nullptr`)합니다. 정수 값이 필요하면 `float`로 받아 셰이더에서 변환하세요 |
| **cbuffer 크기는 16의 배수, 9232 byte 이하** | HLSL 패킹 규칙대로 컴파일된 크기를 검사합니다. `float3` 뒤에 `float`은 같은 16 byte에 들어가고, `float2` 다음 `float3`은 다음 16 byte로 넘어갑니다 |
| **엔진 예약 슬롯 `b0 ~ b2`를 쓰지 않는다** | `b0` Object(행렬 20개), `b1` ViewPort, `b2` Light 블록입니다. Material cbuffer의 `register(b#)`는 `b3` 이상으로 두세요 (기본 `MaterialConstBuffer`가 `b3`) |
| **JSON의 이름은 셰이더 변수 이름과 정확히 같아야 한다** | cbuffer · 변수 · 텍스처 · 샘플러 이름 모두 대소문자까지 일치해야 하며, 틀리면 `false`/`nullptr`이 되고 콘솔에 메시지만 출력됩니다 |
| **구조체 멤버는 `구조체.멤버`로 쓴다** | `Material.BaseColor`처럼. 변수 이름만 쓰면 찾지 못합니다 |
| **`SetParameter`의 반환값을 확인한다** | 실패해도 예외가 나지 않고 `false`만 돌려줍니다. 값 개수는 `Components × ArrayCount`와 같아야 합니다 |
| **엔진은 값을 자동으로 갱신하지 않는다** | `Tick()`에서 `SetParameter`를 호출하면 됩니다. Render List가 `Tick` 뒤에 복사하므로 같은 프레임에 반영됩니다. `UpdateMaterial()`은 이제 비어 있어 호출할 필요가 없습니다 |
| **Material 한 개 = 상수 버퍼 한 세트** | 같은 Material 객체를 공유하는 메시는 값도 공유합니다. 메시마다 다른 값이 필요하면 Material을 따로 만들어야 합니다 |
| **셰이더가 선언한 cbuffer는 JSON에 모두 적는다** | JSON에 없는 cbuffer는 엔진이 값을 채우지 않아, 직전에 그린 Material의 값이나 0이 보입니다 (엔진 관리 `b0 ~ b2` 제외) |
| **텍스처 · 샘플러는 PS만 지원** | VS에서 `Texture2D`를 쓰면 리플렉션 대상이 아닙니다 |
| **Material을 `delete`하지 않는다** | 렌더 항목이 Material의 데이터 **주소**를 들고 있어 Dangling이 됩니다 ([알려진 문제](#-알려진-문제--소멸-처리)) |

**체크리스트**

- [ ] `cbuffer`가 `float` 계열만이고 크기가 16의 배수이며 9232 이하인가?
- [ ] `register(b#)`가 `b3` 이상이며 다른 Material cbuffer와 겹치지 않는가?
- [ ] JSON의 `ConstantBuffer` · 변수 · `Parameter` 이름이 HLSL과 같은가?
- [ ] 기본 Mesh VS를 쓴다면 `MaterialConstBuffer`의 네 값(BaseColor · Diffuse · Ambient · Emissive)을 모두 적었는가?
- [ ] `LoadAssets()` 순서가 셰이더 → 텍스처 → Material → StaticMesh인가?
- [ ] `SetParameter` / `SetNamedTexture`의 반환값을 확인했는가?

> [!NOTE]
> 예전의 `ShaderCode_Triangle` 샘플(`CB2Material` 등, **이미 삭제됨**)은 `FPMaterial` 상속과 `VertextConst = 포인터` 방식을 썼기 때문에 현재 엔진에서는 **그대로 빌드 · 동작하지 않았습니다.** 커스텀 Material은 [커스텀 Material과 상수 버퍼](#8-커스텀-material과-상수-버퍼)의 `SetParameter` 방식을 따르세요.

### 9. Texture 사용

텍스처는 **에셋으로 로드**한 뒤, Material JSON의 `Textures[]`(또는 `SetNamedTexture`)로 **HLSL 텍스처 변수에 이름으로 연결**합니다. 내부 흐름은 [Texture](#texture)를 참고하세요.

```cpp
// ① 에셋 준비: Assets/Texture/Brick.json → Assets/TextureResource/brick.dds
//    { "Name": "Brick", "Path": "brick.dds", "Type": "DDS" }

// ② LoadAssets()에서 로드 (이름 "Brick"이 이후 연결에 쓰는 키)
Loader->LoadTexture("Brick.json", AssetOwner::User);

// ③ 연결 — 방법 A: Material JSON  "Textures": [ { "Type":"PS", "Parameter":"TexDiff", "Asset":"Brick", "TextureType":"Texture2D" } ]
//          방법 B: 코드 (Actor::BeginPlay 등)
FPMaterialInterface& Material = Mesh->GetMaterial();
Material.SetNamedTexture(FPShaderType::PS, "TexDiff", "Brick", Texture2D);
Material.SetNamedSampler(FPShaderType::PS, "Smpler", Filter_Tri_Linear_Sampler_Wrap);
```

엔진이 기본 제공하는 에셋: 메시 `Plane_StaticMesh`(`Primitive_Model/Plane.fbx`), 텍스처 `Default_Texture512` · `Checker_bmp` · `Checker_dds`.

#### 여러 텍스처를 쓰는 셰이더

```hlsl
Texture2D    TexDiff   : register(t0);   // Material JSON에서 Parameter "TexDiff"
Texture2D    TexDetail : register(t1);   // Parameter "TexDetail" — 슬롯 번호는 셰이더가 정함
SamplerState Smpler    : register(s0);
```

슬롯 번호는 Material에서 지정하지 않습니다. 셰이더의 `register(t#)` / `register(s#)`가 그대로 바인딩 슬롯입니다.

#### ⚠️ 유의사항

| 항목 | 이유 / 어기면 |
|---|---|
| **텍스처 에셋은 Material보다 먼저 로드한다** | `MakeMaterial`이 `Asset` 이름을 즉시 확인하고, 없으면 Material 생성이 실패합니다(`nullptr`). `SetNamedTexture`는 에셋 존재를 확인하지 않으므로 로드되지 않은 이름을 넘기면 그릴 때 빈(null) SRV가 바인딩되어 기본 PS에서는 메시가 검게 보입니다 |
| **`Parameter`는 HLSL 변수 이름이다** | `TexDiff`처럼 셰이더에 선언한 이름과 같아야 합니다. 없는 이름이면 `false`가 되고 Material 생성이 실패합니다 |
| **`TextureType`이 셰이더 선언과 같아야 한다** | `Texture2D`로 선언한 변수에 `Texture2DArray`를 연결하면 타입 불일치로 `false`입니다 |
| **텍스처를 연결하지 않은 변수는 비어 있다** | 셰이더가 읽는 모든 텍스처 변수를 JSON에서 연결하세요. Pass는 텍스처를 **해제하지 않으므로**, 연결되지 않은 변수는 에셋 이름이 비어 null SRV가 바인딩됩니다 |
| **쓰지 않는 텍스처 변수는 셰이더에서 지운다** | 선언된 텍스처 변수는 연결이 필요합니다. 기본 PS에서 쓰지 않던 `TexDiff2` 선언을 제거하고 Material JSON의 해당 항목도 지운 것이 그 예입니다 |
| **텍스처는 Material 단위다** | 같은 Material 객체를 여러 메시에 `SetMaterial`하면 텍스처도 함께 바뀝니다 |
| **샘플러 이름은 SamplerState 에셋 이름 그대로 적는다** | JSON `Samplers[].SamplerType`은 문자열 그대로 [SamplerState 에셋](#samplerstate-json-에셋)을 찾습니다. 없는 이름이면 오류 없이 `nullptr` 샘플러(D3D 기본 상태)가 바인딩되므로, 기대한 필터 · 주소 모드가 아니라면 철자를 확인하세요 (`Filter_Anistropy_Linear_Sampler_Wrap` 등). 코드의 `SetNamedSampler`로도 바꿀 수 있습니다 |
| **메시 그리는 Pass(`MeshRenderPass` · `SceneCaptureRenderPass` · `PostProcessRenderPass`)에서만 동작한다** | Gizmo · Normal · UI Pass는 텍스처를 바인딩하지 않습니다 |
| **큰 텍스처는 DDS(밉맵 포함)로 변환해 쓴다** | `Tool/DXTexViewer/DxTex.exe`로 변환할 수 있습니다. 텍스처 변수 수만큼 SRV 바인딩이 *메시 × 카메라*마다 일어납니다 |

---

## 🎬 Demo 프로젝트 — Tri_World

> 위치: [`Games/Release_Game/Tri_World`](Games/Release_Game/Tri_World) · 엔진의 **메인 Demo 프로젝트**입니다. 지금은 솔루션에서 빠져 있고 엔진 참조도 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)이므로, 실행하려면 프로젝트를 솔루션에 다시 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)).

SpringArm 카메라, Possess 전환, Socket 부착, 계층 트랜스폼을 한 장면에서 확인하는 데모입니다.

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `Tri_World`를 솔루션에 추가하고 엔진의 `ProjectReference`를 바꾼 뒤 `Release\|x64` 빌드 → `x64/Release/Tri_World.exe` |
| 디버그 실행 | 위와 같이 참조를 바꾼 뒤 `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> [!NOTE]
> `Assets/GameProject.json`의 `StartLevel`은 **`"TriWorld"`**입니다 (`Levels`에는 `ToonLink`도 등록되어 있음). ToonLink 캐릭터 단독 데모(`Assets/Level/ToonLink.json` — `Terrain` · `Axis` · `Grid` · `UI` · `ADirectionalLight` + `Link`)를 보려면 `StartLevel`을 `"ToonLink"`로 바꾸면 됩니다. `Player`는 `BodyAndHat` · `Hair` · `Face` · `Eye` · `EyeBrow` · `Mouth` · `Hand` · `Buckle` · `MasterSword_*`(4개) · `Shield_*`(2개) 등 StaticMeshComponent 15개로 구성되며, 각 서브메시는 [FBX 변환 도구](#fbx-변환-도구-fbxtostaticmeshjsontranslator)가 만든 StaticMesh + Material Instance + Texture JSON을 사용합니다 ([Material JSON](#material-json), [Alpha Blend](#alpha-blend--blendstate) 참고).

### 씬 구성 (`Assets/Level/TriWorld.json`, 액터 319개)

| 클래스 | 수 | 베이스 | 구성 | 설명 |
|---|:-:|---|---|---|
| `Terrain` | 1 | `FPActor` | StaticMesh | 128×128 지형. `Terrain_Material`(Two Sided, `Field_micro02_dds` Wrap, 전용 `TerrainVertexShader`로 UV ×20 타일링) **`SetCastShadow(false)`** — Shadow Map에는 그리지 않고 그림자를 받기만 함 |
| `Tree` | 300 | `FPActor` | StaticMesh × 2 (잎 · 줄기) | 나무. `Tree_Material`(Two Sided, `Tree01s_dds`, `TreePixelShader`) |
| `ABox` | 1 | `FPActor` | StaticMesh | [계절 전환](#계절-전환-season) 테스트용 상자. `Box_Material`(`TexDiff` + `TexGrass`/`TexGrassMask` + `TexSnowMask`, `BoxPixelShader`) |
| `Grid` | 1 | `FPActor` | Gizmo | 128×128 그리드 |
| `Axis` | 1 | `FPActor` | Gizmo | 월드 축 |
| `ADirectionalLight` | 1 | `FPActor` | DirectionalLight | 씬 전체를 비추는 Directional Light. Direction `(0.43, -0.64, 0.64)`(`SetDirection`이 정규화. 이전에 `(0, -0.64, 0.64)`로 덮어쓰던 줄이 삭제됨). 그림자 설정은 모두 기본값(Cascade 4장 · 2048² · 거리 150)으로 [Cascade Shadow Map](#cascade-shadow-map-csm)을 만듦. <kbd>F7</kbd>로 `LightColor`를 4색(흰색 · 주황 · 짙은 파랑 · 연한 남색) 순환 |
| `UI` | 1 | `FPActor` | Text × 22 | FPS, 도움말, GPU / 해상도 / 렌더 상태, 조명 색(F7) · Torch(1) · 계절(F8) 상태 |
| `Player` | 1 | `FPPawn` | StaticMesh + ShieldPivot + SpringArm + Camera | 시작 시 Possess. 제자리에서 계속 회전 `GetPlayerCamera()`로 `PlayerCamera`를 돌려줌(투영 토글에서 사용) |
| `Windmill` | 2 | `FPPawn` | StaticMesh (몸체) | 이동 / 회전 / 크기 조절. `WindmillBody_Material`(`Windmill_jpg` t0 + `Windmill_a_jpg` t1, `WindmillWingBody_PixelShader`) |
| `WindmillWing` | 1 | `FPPawn` | StaticMesh (날개) | `Windmill`의 `WingPoint1` Socket에 부착. Player에게 옮겨 붙일 수 있음. `WindmillWing_Material`(Two Sided) |
| `TripleWindmillWing` | 1 | `FPPawn` | StaticMesh × 3 | 날개 → 날개 → 날개로 이어지는 3단 Socket 체인. `Windmill2`의 `TripleWingPoint`에 부착 |
| `TripleWingWindmill` | 1 | `FPPawn` | StaticMesh × 4 | 몸체 + `UpScaleWingPoint1~3` Socket에 크기·속도가 다른 날개 3개 |
| `ADwaf` | 1 | `FPPawn` | StaticMesh × 6 (Head·Body·Beard·Armor·Pack·Sword1) | Dwarf 캐릭터. [Specular Map](#per-pixel-light--normal-line) · [Bump Mapping](#per-pixel-light--normal-line)(`DwarfPixelShader`, `TexSpec`+`TexBumpMap`) 데모 |
| `AMirror` | 1 | `FPPawn` | StaticMesh(Plane) + SpringArm + `FPSceneCaptureComponent2D` | 거울. 자신의 RenderTarget(`Mirror_RenderTarget`, 512×512)에 씬을 매 프레임 캡처해 `Mirror_Material`(`MirrorPixelShader`)로 그대로 샘플링 ([SceneCapture · RenderTarget](#scenecapture--rendertarget-mirror-데모) 참고) `GetScreenCaptureComponent()`로 캡처 컴포넌트를 돌려줌(투영 토글에서 사용) |
| `AUtaTeapot` | 1 | `FPActor` | StaticMesh × 2 (`UtaTeapot_Up`·`UtaTeapot_Bottom`) | 장식용 티포트. 입력·카메라 없음(Possess 불가) |
| `ASkyLight` | 1 | `FPActor` | `FPSkyLightComponent` | `SetSphereMap("DefaultSphereMap")` + `SetLightIntnesity(0.5f)`. `SetEnvironmentMap(이름)`으로 교체 가능(예전 <kbd>F9</kbd> 토글은 삭제됨) — 씬 전체 메시에 SphereMap 환경맵을 입힘 ([Environment Mapping](#environment-mapping-sky-light--sphere-map) 참고) |
| `ASkyBox` | 1 | `FPActor` | StaticMesh(`SkyBoxQuad_StaticMesh`) | 배경 SphereMap(`DefaultSphereMap`)을 화면 전체에 그림. Material이 `bIsSky: true` · `BS_DEFAULT`라 Sky 서브 패스에서 가장 먼저 그려짐. `SetEnvironmentMap(이름)`으로 배경 교체 가능 ([SkyBox](#skybox)) |
| `AWall` | 1 | `FPActor` | StaticMesh(Plane) | 가림막 역할의 벽. `SetStencilRefValue(1)` + `SetCustomDepthStencil(true)`로 **Wall 전용 스텐실 값**을 BackBuffer에 기록. `PlayerCamera`의 `PostProcessMaterial`이 이 값을 읽어 벽에 가려진 `Player`를 투과 표시 ([PostProcess](#postprocess-camera-단위) 참고) |
| `ALake` | 1 | `FPActor` | StaticMesh(Plane) + `FPPlanarReflectionComponent` | 호수. `Lake_Material`(`bUsePlanarForwardReflections`)이 평면 반사 RT(`Lake_RenderTarget`)를 샘플링. 자신은 반사에서 제외(`AddHiddenActor(this)`) ([Planar Reflection](#planar-reflection-평면-반사)) |

### Tri_World의 텍스처 · Material

색을 코드로 지정하던 Terrain · Tree · Windmill 액터가 **Material JSON + 텍스처**로 바뀌었습니다. 액터 코드에서 `GetMaterial()` 색 지정 호출이 제거되었고, 색은 Material JSON `Parameters`의 `Material.BaseColor`(기본 흰색)와 텍스처가 정합니다. 모든 Tri_World Material JSON(ToonLink 포함)은 `Parameters`(`MaterialConstBuffer`) · `Textures[]` · `Samplers[]` 형식으로 변환되어 있습니다.

| Material | 셰이더 | 텍스처 (슬롯 / 샘플러) | Two Sided |
|---|---|---|:-:|
| `Terrain_Material` | `TerrainVertexShader` + `TerrainPixelShader` | `Field_micro02_dds` (`t0` / `Sampler_Wrap`), `mask2_png`(`TexSnowMask`, `t1`) | ✔ |
| `Tree_Material` | `DefaultVertexShader` + `TreePixelShader` | `Tree01s_dds` (`t0` / `Sampler_CLAMP`), `TreeMask2_png`(`TexSnowMask`, `t1`) | ✔ |
| `WindmillBody_Material` | `DefaultVertexShader` + `WindmillWingBody_PixelShader` | `Windmill_jpg`(`t0`), `Windmill_a_jpg`(`t1`) / `Sampler_CLAMP`, `Windmill_mask3_png`(`TexSnowMask`, `t2`) | — |
| `WindmillWing_Material` | `DefaultVertexShader` + `WindmillWingBody_PixelShader` | `Windmill_jpg`(`t0`), `Windmill_a_jpg`(`t1`) / `Sampler_CLAMP`, `Windmill_mask3_png`(`TexSnowMask`, `t2`) | ✔ |
| `Box_Material`(`ABox`) | `DefaultVertexShader` + `BoxPixelShader` | `woodbox_bmp`(`TexDiff`,`t0`), `woodbox_Grass_jpg`(`TexGrass`,`t1`), `woodbox_Mask2_bmp`(`TexGrassMask`,`t2`), `woodbox_snow_mask2_png`(`TexSnowMask`,`t3`) / `Filter_Anistropy_Linear_Sampler_CLAMP` | — |

- **Terrain** — 전용 VS가 `uv`에 20을 곱해 하나의 텍스처를 지형 전체에 반복합니다. 반복하려면 샘플러가 Wrap이어야 합니다. Material JSON의 `Samplers[]`에 `Filter_Anistropy_Linear_Sampler_Wrap`(이방성 필터 + Wrap)이 지정되어 있습니다 ([Texture](#texture) 참고).
- **Windmill** — PS가 `t0`(색)과 `t1`(알파 마스크)을 모두 샘플링해 `col * tex * tex2`를 출력하고, 알파를 `t1`에서 가져와 [Alpha Blend](#alpha-blend--blendstate)로 투명 영역을 처리합니다.
- **Masked Material** — `Tree_Material` · `WindmillBody_Material` · `WindmillWing_Material`은 `"Details": "Masked"`이고 나머지 Tri_World Material은 `Opaque`(기본)입니다. 알파 마스크 텍스처를 쓰는 메시를 불투명 메시 뒤에 그리기 위한 분류입니다 ([Mesh 서브 패스](#mesh-서브-패스)).
- **Tree** — 잎과 줄기가 서로 다른 StaticMesh(`Tree_StaticMesh`, `Tree_Trunk_StaticMesh`)이며 같은 텍스처를 사용합니다.
- 이 셰이더들은 `Assets/Shader/*.json`으로 등록하고 `LoadAssets()`에서 `LoadVertexShader` / `LoadPixelShader`로 로드합니다 ([셰이더 JSON](#셰이더-json)). `LoadAssets()`의 등록 순서는 **셰이더 → 텍스처 → Material → StaticMesh**입니다.
- 에셋은 모델별 폴더(`Terrain/` · `Tree/` · `Windmill/` · `ToonLink/`)로 정리되었고, 로더 호출도 `"Terrain/Terrain_Material.json"`처럼 하위 폴더 경로를 포함합니다.
- `Windmill_Body.fbx` / `Windmill_Wing.fbx`는 `Windmill.fbx` 하나로 합쳐졌고 StaticMesh JSON의 `NodeName`(`Windmill_Body` · `Windmill_Wing`)으로 각각 찾습니다.
- `Player`의 SpringArm 길이는 `50`으로 복원되었습니다.
- 모든 텍스처는 필터가 `Filter_Tri_Linear`(기본값)이고 주소 모드만 위 표의 값을 씁니다. 그래픽 옵션은 `Assets/GameProject.json`의 `GameSetting`에서 `MSAA: 8`, `AnisotropicFiltering: 16`, `Resolution: 960×600`으로 설정되어 있습니다 ([GameSetting](#gamesetting) 참고).

> `ATorchLight`는 Level JSON에는 없고, `Player`가 <kbd>1</kbd> 키를 처음 누를 때 `SpawnActor`로 생성해 손의 `TorchPoint` Socket에 붙입니다 ([Light](#light-directional--point) 참고). 배경색은 라이트 색에 따라 바뀌지 않습니다 (논리적으로 맞지 않는다는 판단 — 커밋 메모).

### 계절 전환 (Season)

<kbd>F8</kbd>로 **봄/여름 → 가을 → 겨울**을 순환하는 데모입니다. 색을 코드로 바꾸는 대신 각 메시 Material의 **PS 상수 버퍼**(`SeasonConstBuffer`)와 마스크 텍스처만으로 구현되어 있어, [Shader Reflection](#shader-reflection-동작-구조)의 `SetParameter` 하나로 셰이더 분기를 넘나드는 예시를 보여줍니다.

```mermaid
flowchart LR
    F8["F8"] --> GC["GameController::ChangeSeason<br/>SeasonCnt = (SeasonCnt + 1) % 3"]
    GC -->|"ChangeSeason(SeasonCnt)"| ACTORS["Terrain · Tree · ABox<br/>Windmill · WindmillWing<br/>TripleWingWindmill · TripleWindmillWing"]
    GC -->|"ChangeSeason(SeasonCnt)"| UI["UI - 화면 텍스트"]
    ACTORS -->|"GetMaterial.SetParameter(PS, SeasonConstBuffer, SeasonCnt, 값)"| M["Material Instance<br/>SeasonConstBuffer.SeasonCnt"]
    M -->|"다음 프레임 MeshRenderPass"| PS["PS의 if (SeasonCnt == …) 분기"]
```

| `SeasonCnt` | 의미 | PS 처리 |
|:-:|---|---|
| `0` | 봄 / 여름 (기본값) | 기본 텍스처만 출력 (`Box_Material`은 항상 `TexGrass × TexGrassMask`도 더함) |
| `1` | 가을 | 출력 색에 `AutumnColor`를 곱해 틴트 (Windmill 계열은 `AutumnColor`가 없어 봄/여름과 동일) |
| `2` | 겨울 | `TexSnowMask`를 `WinterColor`와 곱해 기존 색에 더함 |

| 대상 | `SeasonConstBuffer`(PS `b1`, `Box_Material`은 `BoxPixelShader` 기준) | 추가 텍스처 |
|---|---|---|
| `Terrain_Material` / `Tree_Material` | `AutumnColor` · `WinterColor` · `SeasonCnt` | `TexSnowMask`(`t1`) |
| `WindmillBody_Material` / `WindmillWing_Material` | `WinterColor` · `SeasonCnt`(`AutumnColor` 없음) | `TexSnowMask`(`t2`) |
| `Box_Material` | `AutumnColor` · `WinterColor` · `SeasonCnt` | `TexGrass`(`t1`) · `TexGrassMask`(`t2`) · `TexSnowMask`(`t3`) |

`GameController::ChangeSeason`은 <kbd>F8</kbd>을 누를 때마다 `SeasonCnt`를 0 → 1 → 2 → 0으로 순환시키고, `FPGameplayStatics::GetAllActorsOfClass`로 `Terrain` · `Tree` · `ABox` · `Windmill` · `WindmillWing` · `TripleWingWindmill` · `TripleWindmillWing` · `UI`를 찾아 각 액터의 `ChangeSeason(SeasonCnt)`를 호출합니다. 각 액터는 자신이 가진 메시의 Material에 `SetParameter(FPShaderType::PS, "SeasonConstBuffer", "SeasonCnt", (float)SeasonCnt)`만 호출할 뿐, 실제 색 전환은 PS의 `if (SeasonCnt == …)` 분기가 맡습니다. `UI::ChangeSeason(float)`는 값을 멤버에 저장해 두고, `SystemInfo`가 매 프레임 "계절 전환:F8 (봄/가을/겨울)" 텍스트로 표시합니다.

> [!NOTE]
> `ABox`(Level JSON의 `Box_1`)는 이 기능만을 위한 **테스트용 상자**입니다. `BoxPixelShader`가 `TexDiff`(나무) 위에 `TexGrass × TexGrassMask`를 계절과 무관하게 항상 더하고, 겨울에만 `TexSnowMask × WinterColor`를 더해 — 한 Material에서 텍스처 4장(`TexDiff`/`TexGrass`/`TexGrassMask`/`TexSnowMask`)을 조합하는 예시이기도 합니다.

`WindmillWing` · `TripleWindmillWing` · `TripleWingWindmill`은 텍스처 전환과 별개로, 겨울(`isWinter = (SeasonCnt == 2)`)에는 `Tick()`마다 `SpeedOffset`을 `deltaSpeed`(0.05)만큼 줄여 `0`까지, 다른 계절에는 다시 `1`까지 늘립니다. 날개 회전 속도(`Wing*Speed * SpeedOffset * DeltaTime`)에 곱해지므로, 겨울이 되면 날개가 서서히 멈추고 계절이 바뀌면 서서히 다시 돌기 시작합니다.

**Socket 정의**

| StaticMesh | Socket |
|---|---|
| `Windmill_Body_StaticMesh` | `WingPoint1`, `UpScaleWingPoint1`, `UpScaleWingPoint2`, `UpScaleWingPoint3`, `TripleWingPoint` |
| `Windmill_Wing_StaticMesh` | `WingPoint1` |
| `ToonLink_StaticMesh`, `ToonLinkTriangle_StaticMesh` | `ShieldPivot`, `HeadPivot` |

### 조작법

조작 대상은 **현재 Possess 중인 Pawn**입니다. Possess 순서는 `Player → Windmill → Windmill2 → TripleWingWindmill`이며 시작 대상은 `Player`입니다.

#### ⌨️ 키보드 · 마우스

| 키 | 동작 | 대상 |
|:-:|---|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | 이동 (전 / 좌 / 후 / 우) | Possess 중인 Pawn |
| <kbd>I</kbd> <kbd>K</kbd> | 카메라 Pitch 회전 | Player |
| <kbd>J</kbd> <kbd>L</kbd> | 카메라 Yaw 회전 | Player |
| <kbd>Q</kbd> <kbd>E</kbd> | Y축 회전 (+ / −) | Windmill, TripleWingWindmill |
| <kbd>R</kbd> <kbd>F</kbd> | 크기 확대 / 축소 | Windmill, TripleWingWindmill |
| <kbd>.</kbd> <kbd>,</kbd> | 날개 크기 확대 / 축소 | Player, Windmill |
| <kbd>Z</kbd> | 날개를 Player 머리(`HeadPivot`)에 부착 / 풍차로 복귀 | Player |
| <kbd>X</kbd> | 날개를 Player 주위를 도는 쉴드(`ShieldPivot`)로 부착 / 풍차로 복귀 | Player |
| <kbd>Space</kbd> | 채우기 전환 (Solid ↔ Wireframe) | 전체 |
| <kbd>F1</kbd> | 도움말 UI 표시 전환 | 전체 |
| <kbd>F2</kbd> | Grid 표시 전환 | 전체 |
| <kbd>F3</kbd> | Axis 표시 전환 | 전체 |
| <kbd>F4</kbd> | 뒷면 제거 전환 | 전체 |
| <kbd>F5</kbd> | 깊이 테스트 전환 | 전체 |
| <kbd>F6</kbd> | Normal Line 표시 전환 | 전체 |
| <kbd>F7</kbd> | Directional Light 색 순환 (4색) | `ADirectionalLight`, `UI` |
| <kbd>F8</kbd> | [계절](#계절-전환-season) 순환 (봄/여름 → 가을 → 겨울) | `Terrain`, `Tree`, `ABox`, `Windmill`, `WindmillWing`, `TripleWingWindmill`, `TripleWindmillWing`, `UI` |
| <kbd>]</kbd> | **메인 카메라** 투영 전환 (Perspective ↔ Orthographic) ([투영 모드](#투영-모드-perspective--orthographic)) | `Player`의 `PlayerCamera` |
| <kbd>[</kbd> | **거울(`AMirror`) 캡처 카메라** 투영 전환 (Perspective ↔ Orthographic) | `AMirror`의 `FPSceneCaptureComponent2D` |
| <kbd>1</kbd> | 손에 토치(Point Light) 생성 · 켜기 / 끄기 | Player, `UI` |
| **마우스 휠** | 카메라 줌 (SpringArm 길이 증감) | Player |
| <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | `IA_SetMoveWindmill`에 매핑만 되어 있음 (바인딩된 동작 없음) | — |

- **마우스** — 엔진은 좌 / 우 / 휠 버튼과 휠 · 이동 입력을 수집합니다. Tri_World는 **세로 휠만** `IA_ZoomCamera`로 매핑해 `Player::CameraZoom`을 호출합니다 (`TargetArmLength += 휠값 × 30 × DeltaTime`).
- **Possess 전환** — 키보드에는 매핑되어 있지 않습니다. 게임패드 D-Pad를 사용합니다.

#### 🎮 게임패드 (Xbox / XInput)

| 입력 | 동작 | 대상 |
|:-:|---|---|
| **L-Stick** | 이동 | Possess 중인 Pawn |
| **R-Stick** | 카메라 회전 (좌우 Yaw / 상하 Pitch) | Player |
| **D-Pad →** | 다음 Pawn으로 Possess 전환 | 전체 |
| **D-Pad ←** | 이전 Pawn으로 Possess 전환 | 전체 |
| **L-Stick 클릭** / **R-Stick 클릭** | Y축 회전 (− / +) | Windmill, TripleWingWindmill |
| **LT** / **RT** | 크기 축소 / 확대 (누른 정도에 비례) | Windmill, TripleWingWindmill |
| **LB** / **RB** | 날개 크기 축소 / 확대 | Player, Windmill |
| **A** | 날개를 Player 머리에 부착 / 복귀 | Player |
| **B** | 날개를 Player 쉴드로 부착 / 복귀 | Player |

<details>
<summary><b>Input Action 매핑 전체 (GameController.cpp)</b></summary>

| Input Action | 키보드 | 게임패드 | 호출 조건 | 바인딩 |
|---|---|---|:-:|---|
| `IA_SetMoveTriangel` | W / A / S / D | L-Stick | Pressed | `Player::Move`, `Windmill::Move`, `TripleWingWindmill::Move` |
| `IA_SetMoveCamera` | I / J / K / L | R-Stick | Pressed | `Player::CameraMove` |
| `IA_SetMoveWindmill` | ↑ / ← / ↓ / → | — | — | 없음 |
| `IA_SetRotateWindmill` | Q(+) / E(−) | R-Stick 클릭(+) / L-Stick 클릭(−) | Pressed | `Windmill::Rotate`, `TripleWingWindmill::Rotate` |
| `IA_SetScaleWindmill` | R(+) / F(−) | RT(+) / LT(−) | Pressed | `Windmill::Scaling`, `TripleWingWindmill::Scaling` |
| `IA_SetScaleWing` | .(+) / ,(−) | RB(+) / LB(−) | Pressed | `Player::SetScaleWing`, `Windmill::SetScaleWing`, `WindmillWing::SetScaleWing`, `TripleWindmillWing::SetScaleWing` |
| `IA_AttachHead` | Z | A | Down | `Player::AttachHead` |
| `IA_AttachShield` | X | B | Down | `Player::AttachShield` |
| `IA_NextActor` | — | D-Pad → | Down | `GameController::NextPawn` |
| `IA_PrevActor` | — | D-Pad ← | Down | `GameController::PrevPawn` |
| `IA_SetFillTriangel` | Space | — | Down | `GameController::SetFillTriangel` |
| `IA_SetCullTriangel` | F4 | — | Down | `GameController::SetCullTriangle` |
| `IA_SetUITriangel` | F1 | — | Down | `GameController::SetActiveViewHelp` |
| `IA_SetGrid` | F2 | — | Down | `GameController::SetGridOn` |
| `IA_SetAxis` | F3 | — | Down | `GameController::SetAxisOn` |
| `IA_SetDepthStencilBuffer` | F5 | — | Down | `GameController::SetActiveDepthStencilBuffer` |
| `IA_SetNormalLine` | F6 | — | Down | `GameController::SetNormalLine` |
| `IA_SetDirectionLightColor` | F7 | — | Down | `GameController::SetDirectionalLight` (`ADirectionalLight`와 `UI` 갱신) |
| `IA_SetSeason` | F8 | — | Down | `GameController::ChangeSeason` (`Terrain`/`Tree`/`ABox`/`Windmill`/`WindmillWing`/`TripleWingWindmill`/`TripleWindmillWing`/`UI` 갱신) |
| `IA_ToggleMainCameraProjection` | ] | — | Down | `GameController::ToggleMainCameraProjection` (`Player::GetPlayerCamera()`의 `SetProjectionMode`) |
| `IA_ToggleSceneCaptureProjection` | [ | — | Down | `GameController::ToggleSceneCaptureProjection` (`AMirror::GetScreenCaptureComponent()`의 `SetProjectionMode`) |
| `IA_OnTorchLight` | 1 | — | Down | `GameController::OnTorch`, `Player::OnTorch` |
| `IA_ZoomCamera` | 마우스 휠 | — | Pressed | `Player::CameraZoom` |

</details>

---

## 🎬 Demo 프로젝트 — DEMO_UI

> 위치: [`Games/Release_Game/DEMO_UI`](Games/Release_Game/DEMO_UI) · [UI 시스템](#ui-시스템-widget)(Screen Space · World Space · 중첩 Canvas · Anchor 레이아웃)을 한 장면에서 확인하는 데모입니다. **지금은 솔루션과 엔진 참조에서 빠져 있어**(엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 실행하려면 프로젝트를 솔루션에 다시 추가하고 `ForestPearlEngine`의 참조를 `DEMO_UI`로 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)).

### 씬 구성 (`Assets/Level/UIDemo.json`)

| 클래스 | 설명 |
|---|---|
| `ASkyLight` · `ASkySphere` · `ADirectionalLight` | 환경맵 · 하늘 · 태양광 |
| `AFreeCam` | 자유 비행 카메라 Pawn (위치 0, 3, −6). <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> 이동, <kbd>I</kbd><kbd>J</kbd><kbd>K</kbd><kbd>L</kbd> 회전 |
| `AUIReferenceCube` | 기준 Cube 위 `(0, 3.2, 0)`에 **World Space 라벨**(`FPWidgetComponent`, `DrawSize` 320×140 · `WidgetSize` 3.2×1.4 · `Pivot` (0.5, 1.0))을 띄움. Root로 등록하지 않은 자체 Canvas에 Image + TextBlock |
| `AUIHud` | **Screen Space HUD** — Root Canvas 아래에 아래 요소를 배치 |

`AUIHud`의 구성:

| 요소 | 배치 | 확인하는 기능 |
|---|---|---|
| 좌상단 패널 (중첩 Canvas, 400×100 @ 20, 20) | Anchor (0,0) 고정 | 배경 Image는 전체 Stretch, 제목 · 부제 · 단축키 안내 TextBlock |
| 우상단 `FPS: n` | Anchor (1,0) + `Position.x = −230` | Root에 직접 붙은 TextBlock, 매 프레임 갱신 |
| 하단 바 (중첩 Canvas, 높이 70) | Anchor (0,1)~(1,1) 가로 Stretch + 하단 고정, `Alignment` (0,1) | 중첩 Canvas 합성, `RenderOpacity` Fade |
| 중앙 로고 160×160 | Anchor (0.5,0.5), `Alignment` (0.5,0.5) | 매 Tick `RenderTransform`(Scale 맥동 ±15% · Angle 30°/s)과 `TintColor` 순환 |
| 중앙 붉은 사각형 90×90 | 로고와 같은 중심 | `ZOrder` 교체로 앞/뒤 겹침 확인 |

### 조작

| 키 | 동작 |
|---|---|
| <kbd>F1</kbd> | HUD On/Off (`UnregisterAsRootCanvas` / `RegisterAsRootCanvas`) |
| <kbd>F2</kbd> | 하단 바 `RenderOpacity` 1.0 ↔ 0.15 (중첩 Canvas Fade) |
| <kbd>F3</kbd> | 붉은 사각형 `ZOrder` 2 ↔ 0 (로고보다 앞/뒤) |
| <kbd>F4</kbd> | World Space 라벨 On/Off (`FPWidgetComponent::SetActive`) |

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `GameName: DEMO_UI`, `MSAA: 4`, `Resolution: 1280×800`. 이 데모는 소스를 읽고 정리한 것이며 실행으로 확인하지는 못했습니다.

---

## 🎬 Demo 프로젝트 — DEMO_Audio

> 위치: [`Games/Release_Game/DEMO_Audio`](Games/Release_Game/DEMO_Audio) · [Audio 시스템](#-audio-시스템-fmod)(2D 배경음 · 3D 공간음 · 거리 감쇠)을 확인하는 데모입니다. **지금은 솔루션과 엔진 참조에서 빠져 있어**(엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 실행하려면 프로젝트를 솔루션에 다시 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)).

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `DEMO_Audio`를 솔루션에 추가하고 엔진의 `ProjectReference`를 바꾼 뒤([실행할 게임 바꾸기](#실행할-게임-바꾸기)) `Release\|x64` 빌드 → `x64/Release/DEMO_Audio.exe` (`fmod.dll`이 exe 옆에 복사됨) |
| 디버그 실행 | 위와 같이 참조를 바꾼 뒤 `Debug\|x64`, 시작 프로젝트 **Runner** → F5 (`fmodL.dll` 사용) |

### 씬 구성 (`Assets/Level/AudioDemo.json`)

| 클래스 | 설명 |
|---|---|
| `ASkyLight` · `ADirectionalLight` | 환경맵 · 태양광 |
| `AAudioListener` | 원점의 `FPCameraComponent` 하나 — 활성 카메라가 곧 **오디오 리스너**가 됨 |
| `ACannon` (`Cannon_1`, 위치 −10, 0, 30) | 좌우로 움직이는 대포. 발사 소리 · 지나가는 소리 · 위치 텍스트 |
| `ABGMPlayer` | 배경음 `Small_Ocean` — `SetSpatial(false)`(2D) · `SetLoop(true)` · `SetVolume(0.7)`로 시작 시 재생 |

Sound 에셋은 `GameAssets.json`의 `Sound` 목록(DEMO_Audio)으로 4개(`Small_Ocean` · `Cannon1` · `Cannon2` · `Cannon_Whoosh`)를 등록하며, 원본은 `Assets/SoundResource/*.mp3`입니다.

### 조작

| 키 | 동작 |
|---|---|
| <kbd>←</kbd> <kbd>→</kbd> | Cannon을 x축으로 이동 (속도 15, 범위 −20 ~ 20) |
| <kbd>Space</kbd> | `Fire()` — `Cannon1` / `Cannon2` 중 하나를 **랜덤** 재생(`AudioRadius` 10)하고, 발사 방향으로 날아가는 가상 발사체 위치(속도 40, 최대 40 거리)에서 `Cannon_Whoosh`(`Volume` 5)를 재생해 **지나가는 소리**를 냄 |

발사 방향은 Cannon이 원점(x = 0) 기준 어느 쪽에 있는지로 정해지며(x ≥ 0이면 음의 방향, x < 0이면 양의 방향), 원점을 지나면 자동으로 반대가 됩니다. 소리가 좌우 스피커에서 어떻게 들리는지로 3D 공간음을 확인합니다.

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `GameName: DEMO_Audio`, `MSAA: 4`, `Resolution: 1280×800`. 이 데모는 소스를 읽고 정리한 것이며 실행 · 청취로 확인하지는 못했습니다.

---

## 🎬 Demo 프로젝트 — PROTO2

> 위치: [`Games/Release_Game/PROTO2`](Games/Release_Game/PROTO2) · **지금은 솔루션과 엔진 참조에서 빠져 있어**(엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 실행하려면 프로젝트를 솔루션에 다시 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)). 외부 개발자의 대포 게임(`KM_Cannon`)을 엔진 규칙에 맞게 포팅해 `KMCannon/` 모듈로 두고, 그 위에 DEMO_WATER의 [Ocean](#ocean-gerstner-wave)과 평면 물(`AWater`)을 올린 프로토타입입니다. 이전 [DEMO_WATER_SHIP](#-demo-프로젝트--demo_water_ship)의 `Frigate` · `Cannon` 코드는 `ShipModel`(+ 배 종류별 자식 Actor)로 통합됐습니다.

플레이어 배(`Ship`)를 조종해 항해하며 적 배와 포격전을 벌이는 한 판(**Lobby → 항해 → 전투 → 결과**)이 `KMGameMode`의 상태 머신으로 진행됩니다. 배 종류 · 전투 구성은 코드가 아니라 **JSON 데이터**로 정합니다.

### 실행

> PROTO2는 지금 솔루션에서 빠져 있으므로 아래 절차 전에 프로젝트를 솔루션에 다시 추가하고 엔진 참조를 `PROTO2.vcxproj`로 바꿔야 합니다.

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `Release\|x64` 빌드 → `x64/Release/PROTO2.exe` |
| 디버그 실행 | `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`, `Hz: 60`, `FullScreen: false` ([GameSetting](#gamesetting) 참고).

### 씬 구성 (`Assets/Level/Proto2.json`, `"gamemode": "KMGameMode"`)

| 클래스 | 수 | 베이스 | 설명 |
|---|:-:|---|---|
| `AWater` | 1 | `FPActor` | `y = 2.5`, Scale 250의 평면 물. `Water_Material`(`WaterPixelShader`) + `FPPlanarReflectionComponent`. **시작할 때 보이는 쪽** (`SetWaterVisible`) |
| `AOcean` | 1 | `FPActor` | `FPOceanComponent`(Cells 1000 · `OceanPlaneSize` 1000, Gerstner Wave 2개 — 파장 30 · 진폭 1.0/0.5 · 방향 +X / −Z) + `FPPlanarReflectionComponent`(`Ocean_RenderTarget`, `ReflectionWeight 0.8`, `FresnelBias 0.0`). `BumpWaterMaterial`(`BumpWaterPixelShader`). **시작할 때 숨김**(`SetOceanVisible(false)`, 숨긴 동안은 반사 캡처도 멈춤) |
| `ADirectionalLight` · `ASkyLight` · `ASkyBox` | 1 | `FPActor` | 빛 방향 `(-0.43, -0.64, -0.64)`, `SetShadowBias(0.45f)`, `SetStrength(3.0f)`. `ASkyBox`는 <kbd>F8</kbd>로 기본 하늘(`DefaultSkyBoxMaterial` · `DefaultSphereMap`) ↔ **Trapdoor 360° 이미지**(`Sky_Trapdoor_Material` · `Sky_Trapdoor_jpg`)를 바꾸며 `ASkyLight`의 SphereMap도 함께 교체 |
| `Ship` (`DEMO_Ship`) | 1 | `FPPawn` | 플레이어 배의 **몸통**(이동 · 회전 · 카메라). SpringArm + Camera + `CameraPivot`. BeginPlay에서 `Ship`이 직접(`InitializeShipModels`) 등록한 모든 종류의 `ShipModel` 자식을 `SpawnActor`로 미리 만들어 `RootComponent`에 붙여 두고(`Models` + `CurrentModelIndex`), 종류를 바꿀 때(`SetShipType` · `NextShipType`)는 메쉬 `Active`만 켜고 끄며 카메라 위치표와 부력 설정을 새 모델 것으로 갱신함 |
| `EnemyShip_<배 종류>` × 3 | 3 | `FPActor` | 적 배 **몸통**(`EnemyShip_Frigate` · `_Turtleship` · `_ShipPinnacePBR` · `_TurtleshipHD` · `_Panokseon` 중 레벨에 `EnemyShip01~03`으로 배치). 공통 부모 `EnemyShip`이 자기 종류의 `ShipModel` **하나만** BeginPlay에서 만들어 붙이고(바꾸지 않음), 자식은 모델 종류와 설정값(영역 · 속도 · 사거리 · 사격 간격)만 줌. 레벨 `location` · `rotation.y` = 처음 자리(`SpawnLocation`) · 항해 방향이며 이후 **플레이어와 상관없이 독립 항해**. `EnemyAI`(State Tree : `Patrol` → `Chase` → `OrbitAttack` ↔ `KeepDistance`, `Return`)가 방향 · 속도를 정하고 `EnemyShip::UpdateMovement`가 `TurnSpeed`로 회전하며 항해. 영역은 `MoveArea`(순찰, `SpawnLocation` 중심) · `SearchArea`(탐색, 내 위치 중심) · `LimitArea`(추적 한계, `SpawnLocation` 중심). Debug 빌드에서 오른 <kbd>Shift</kbd> + <kbd>N</kbd>으로 영역 원 표시 |
| `Cannon` · `CannonSocket` · `CannonFireFX` · `CannonBall` | 각 1 | `FPActor` | 별도 대포 1정과 소켓(`Cannon01_Muzzle`), 점광원 풀, 포탄 풀. DEMO_WATER_SHIP과 같은 구조 — 연기 · 섬광은 `CannonFireEffectSystem`([Effect System](#effect-system-fpeffectsystem)) |
| `UI` · `Grid` · `Axis` | 각 1 | `FPActor` | 화면 텍스트(FPS · 카메라 숫자 · 상태 · 전투 시간 · 결과 점수) 와 디버그용 Grid · Axis |

### 배 · 전투 데이터 (`Assets/Model/KM/`)

| 파일 | 내용 |
|---|---|
| `KMCannon/ShipModel_<Id>.h/.cpp` (`ShipModel_Turtleship` · `_Frigate` · `_ShipPinnacePBR` · `_TurtleshipHD` · `_Panokseon`) | `ShipModel`을 상속한 **배 종류(ID)별 Actor**. 종류마다 에셋 폴더 하나(`Model/KM/<id>/`, `StaticMesh/KM/<id>/`, `Material/KM/<id>/`, `Texture/KM/<id>/`)와 **코드에 적은 메쉬 이름 목록** · 포구 위치 · 회전 · 카메라 프리셋 · 뱃머리 물결 값을 `Type()`으로 가짐. **json은 읽지 않음**. 배를 추가하려면 폴더를 넣고 `ShipModel_Frigate`를 본떠 한 쌍을 만든 뒤 `GameProjectLoader.cpp`에 등록 한 줄과 에셋 로드 함수를 추가 |
| `<id>/Cannon_Muzzles.json` | Blender에서 내보낸 포구 원본(참고용). 실제 값은 `ShipModel_<Id>.cpp`의 `<id>_Muzzles`에 엔진 축으로 옮겨 적어 둠 |

`GameProjectLoader.cpp`가 **배 모델의 클래스 등록**을, `Assets/GameAssets.json`이 **에셋 등록**을 맡습니다. `RegisterShipModels()`가 `ShipModel_<Id>` 클래스를 등록하며 `ShipModel::RegisterType()`으로 종류를 등록(등록 순서 = 선택 순서)하고, `GameAssets.json`에 배 PBR 셰이더와 종류 폴더(`Texture` · `Material` · `StaticMesh` / `KM/<id>/`)의 **모든 json 경로가 전부 적혀** 있습니다(코드에 이름 표 없음). 레벨에는 배 모델을 놓지 않고, `Ship`이 직접 모든 종류의 `ShipModel_<Id>`를 `SpawnActor`로 미리 만들어 `RootComponent`에 붙여 두고(`Ship::NextShipType`은 새로 만들지 않고 모델의 메쉬 `Active`만 켜고 끔), 적은 `EnemyShip_<Id>`가 자기 종류 하나만 만듭니다. `ShipModel`은 자기 종류의 메쉬 · 포구 · 카메라만 들고 있습니다. `ShipModel::Fire(Side, bLight)`는 뱃전 일제 사격, `FireAt(Target)`은 목표 쪽을 볼 수 있는 포만(수평 ±반각) 발사합니다. 그 밖의 대포 모듈 클래스 등록은 `Loader_KMCannon::RegisterClasses()`(`Cannon` · `CannonSocket` · `CannonFireFX` · `CannonBall` · `Ship` · `EnemyShip_<배 종류>` 5개 · `KMGameMode` + `CannonFireEffectSystem`)가 맡습니다.

### 게임 흐름 — `KMGameMode`

`EPhase`(`Lobby` · `LobbyToSail` · `Sail` · `SailToBattle` · `Battle` · `Result` · `ResultToLobby`)를 표(`PHASE[]`)로 정의하고, 상태마다 카메라 프리셋 · 이동 시간 · 요 회전 속도 · 항해 속도 · 적 표시 여부 · 적 AI 여부를 정합니다. 레벨의 `GameMode`는 액터보다 먼저 `BeginPlay`하므로 **첫 `Tick`에서 `Start()`**(플레이어 · 적 수집, `Lobby` 진입)가 실행됩니다.

| 상태 | 키 | 카메라 | 배 | 적 |
|---|:-:|---|---|---|
| `Lobby` | P+1 | V+4 위치로 2초 이동 후 요 회전 10°/초 | 정지 | 숨김 |
| `LobbyToSail` | P+2 | V+2 위치로 2초 이동, 2초 뒤 `Sail` | 정지 | 숨김 |
| `Sail` | P+3 | V+2 | 5 m/s 항해 | 보임 + AI(순찰 · 탐색 · 추적, 사거리 안이면 사격) |
| `SailToBattle` | P+4 | V+2 | 5 m/s | 보임 + AI(카메라만 이동, 4초 후 `Battle`) |
| `Battle` | P+5 | V+2 | 5 m/s | 보임 + AI 사격, **120초** 뒤 `Result`(현재 판정은 **무승부**만) |
| `Result` | P+6 | V+2 | 정지 | 보임, 결과 화면(점수 · 쏜 수 · 맞힌 수 · 크리티컬 · 명중률) |
| `ResultToLobby` | P+7 | V+3 위치로 1초 이동 | 정지 | 숨김 |

- <kbd>Enter</kbd>만: `Lobby` → `LobbyToSail`, `Result` → `ResultToLobby`(= P+7과 같음). <kbd>P</kbd>를 누른 채 <kbd>1</kbd>~<kbd>7</kbd>은 **그 상태로 강제 이동**(초기값으로), 적 배는 상태가 바뀔 때 위치를 건드리지 않고, 처음부터 하기(`Lobby` 진입)에서만 처음 자리로 되돌립니다(`ResetToSpawn`).
- 카메라 이동은 **지금 보이는 카메라(사용자가 돌리고 옮긴 그대로)에서 목표 프리셋까지** smoothstep(`t²(3−2t)`)으로 보간(`Ship::BlendCamera`)하고, <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd>로 돌린 화살표 회전량도 0으로 되돌립니다.
- 점수는 `OnHit(Shooter, bCritical)`에서 **명중 100점, 크리티컬은 +200점**이며 플레이어가 `Battle` 중에 맞힌 것만 셉니다. 격침 판정이 아직 없어 `Win` / `Lose`는 쓰이지 않고(코드에 `ponytail` 주석), 시간이 끝나면 `Draw`입니다.
- 표의 `ResultToLobby`는 `Duration`이 `0`이라 코드상 시간이 지나도 자동으로 `Lobby`로 넘어가지 않습니다(주석은 "시간 끝 = 로비"). P+1로 돌아가야 합니다.

### 체력 바

- 체력은 `ShipHealth`(최대 · 현재)로 `Ship`(플레이어, 기본 100)과 `EnemyShip`(배 종류별 `MaxHealth`)이 같은 방식으로 가집니다. 포탄이 배에 맞으면 `CannonBall::Impact` → `KMGameMode::ApplyHitDamage`가 **적 AI가 켜진 상태**(`Sail` · `SailToBattle` · `Battle`)에서 한 발당 10을 깎습니다(초기 테스트 값). 0이 돼도 침몰 · 승패 판정은 아직 없습니다.
- 위젯은 `HealthBarWidget`(배경 + 채움, 비율만 받음) → `PlayerHealthBarWidget` · `EnemyHealthBarWidget`(이름 글자 포함, 이름 = **Actor 이름**)로 나뉘고, `HealthHud`가 둘을 화면에 놓습니다.
- 플레이어 바 : 시작(`LobbyToSail`)부터 `Battle`까지 화면 왼쪽 아래. 적 바 : 그 적이 **전투 상태**(`Chase` · `OrbitAttack` · `KeepDistance`)인 동안만 화면 위 가운데(여럿이면 위에서부터 쌓음). 복귀 · 순찰 · AI 꺼짐이 되면 사라집니다.
- 적은 `Return`에서 처음 자리에 돌아와 나갈 때(`ReturnState::Exit`) 체력이 가득 차고, 처음부터 하기(`ResetToSpawn`)에서도 가득 찹니다.
- 적 체력이 0이 되면 `EnemyShip`이 AI를 끄고 **침몰**합니다. 몸체 상자 안 무작위 7곳에서 검은 연기(`CannonFireEffectSystem::SinkSmoke`)를 뿜으며 14초 동안 모델을 수면 아래로 내린 뒤(`ShipModel::SetDepthOffset`, 시작은 느리고 점점 빠르게) 모델과 자신을 `DestroyActor`로 지웁니다. 수면 밑으로 잠긴 자리는 연기를 내지 않고, 진행 60% 이후 연기가 잦아듭니다. 침몰해서 지워진 적은 처음부터 하기(로비 진입)에서 `KMGameMode::RespawnEnemies`가 시작 때 기억해 둔 클래스 · 이름 · 처음 자리로 다시 만듭니다.

### 조작법

| 키 | 동작 |
|:-:|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | 배 조작(`GameController` 등록, `Ship::Move`): <kbd>A</kbd> <kbd>D</kbd> = 배 요 회전(45°/초, 누르는 동안 최대 8° 기울어짐), <kbd>W</kbd> = 앞으로(10 m/s, 정지 상태 해제), <kbd>S</kbd> = 카메라를 빠르게 배 정면으로(배는 뒤로 가지 않음). 왼쪽 스틱도 같은 동작 |
| <kbd>X</kbd> / <kbd>W</kbd> | 항해 정지 / 다시 항해 |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>↑</kbd> <kbd>↓</kbd> · 마우스 | 카메라 회전(Yaw · Pitch). 마우스는 기본적으로 **움직이면 항상 회전**하고 <kbd>;</kbd>로 "오른쪽 버튼 누른 동안만" ↔ "항상" 토글. 오른쪽 스틱도 회전 |
| 마우스 휠 | 카메라 줌(SpringArm 길이, 최소 1 ~ 최대 42) |
| <kbd>Tab</kbd> | 3인칭 ↔ 1인칭(화살표 회전 방향 부호만 바뀌고 위치는 그대로) |
| <kbd>V</kbd> + <kbd>1</kbd>~<kbd>6</kbd> | 카메라 프리셋 위치로 이동(현재 4개: V+1 ~ V+4, 배 종류의 `Camera` 프리셋이 우선) |
| 왼 <kbd>Shift</kbd> + <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd><kbd>Q</kbd><kbd>E</kbd> / + <kbd>↑</kbd><kbd>↓</kbd> | 카메라 회전 중심(`CameraPivot`) 이동 / 스프링암 길이 조절(UI 숫자를 보며 프리셋 값을 찾는 용도). 이 동안엔 배가 움직이지 않음 |
| 오른 <kbd>Shift</kbd> + <kbd>V</kbd> | 지금 카메라를 마지막으로 고른 프리셋 자리에 덮어쓰고, 콘솔에 `ShipModel_<Id>.cpp`의 `<id>_Camera`에 붙여넣을 코드를 출력(파일은 쓰지 않음) |
| 왼 <kbd>Shift</kbd> + <kbd>←</kbd> <kbd>→</kbd> | 플레이어 배 종류 이전 / 다음(**`Lobby`에서만**) |
| <kbd>Enter</kbd> + <kbd>1</kbd>~<kbd>6</kbd> | 사격(`Sail` · `Battle`에서만): 1 = 전체, 2 = 왼쪽 뱃전, 3 = 오른쪽 뱃전(**빛 켬**), 4 · 5 · 6 = 같은 뱃전을 빛 없이 |
| <kbd>Space</kbd> | 카메라가 보는 쪽을 볼 수 있는 포만 발사(빛 없음, `FireAt`) |
| <kbd>F8</kbd> | 하늘(스카이박스 + 스카이라이트) 교체 |
| <kbd>F9</kbd> | 배 · 카메라를 처음 상태로(`ResetView`) |
| <kbd>F10</kbd> | Ocean을 평평하게(Bump · Wave 끔) ↔ 원래대로 (`AOcean::SetBumpEnabled`). 단, Bump 텍스처를 `OceanBump` ↔ `Default_Texture512`로 바꾸는 코드(`SetBumpTextureEnabled`)는 주석 처리돼 있어 지금은 **텍스처 교체 없이** Bump 파라미터 · Wave 설정만 바뀜 |
| **Debug 빌드 전용** <kbd>F1</kbd>~<kbd>F7</kbd> · <kbd>F12</kbd> | F1 도움말 UI · F2 Grid · F3 Axis · F4 Cull · F5 DepthStencil 확인 · F6 노멀 선 · F7 빛 색 변경 · F12 와이어프레임(F10을 물 토글에 쓰면서 F12로 이동). Release(전시) 빌드에는 등록되지 않음 |
| 게임패드 D-PAD ← → | `ControllPawn` 전환(`Possess`, 지금은 `Ship` 하나뿐) |

### 물 셰이더 — `WaterPixelShader` · `BumpWaterPixelShader`

두 PS 모두 PBR · IBL · Planar Reflection · CSM을 같이 쓰며(`PBR.hlsli` → `IBL.hlsli` → `PlanarReflection.hlsli` → `CascadeShadow.hlsli` 순으로 include) 같은 방식으로 다시 정리됐습니다.

| 항목 | 내용 |
|---|---|
| 노멀 세기 | 높이 기울기 `(right − center, down − center)`를 **`Texel` 크기로 나눈 도함수**(`NormalDerivative = NormalSlope / Texel`)로 Tangent Space 노멀을 만들어 **텍스처 해상도와 무관**하게 함. 반사 왜곡에 쓰는 raw 기울기는 `ReflectionDistortionScale`(0.8) 등이 이 스케일 기준이라 그대로 둠. 세기는 Material의 `NormalStrength`로(`BumpWaterMaterial` · `Water_Material` 모두 현재 `0.05`) |
| 그림자 | `CalculateNormalDistortedShadowPosition(WorldPos, WorldNormal, ShadowDistortionStrength)`로 `WorldPos`를 미리 밀고(`WaterPixelShader` `0.5`, `BumpWaterPixelShader` `1.5`), `CalculateShadow`의 Slope-Scaled Bias는 정점 노멀이 아니라 **Bump 노멀**로 계산. ② · ③ · `CalculateHeightMapSelfShadow`는 주석으로 남음 ([셰이더 — CascadeShadow.hlsli](#셰이더--cascadeshadowhlsli)) |
| 반사 | `CalculatePBRPlanarReflection(..., DistortedReflectionClip)` — `ReflectionClip.xy`에 `2 · w · (Offset.x, −Offset.y)`를 더해 반사 UV를 흔든 뒤 IBL과 `ReflectionWeight`로 섞음([PBR 연동](#pbr-연동--planarreflectionhlsli--reflectionweight)) |

---

## 🎬 Demo 프로젝트 — DEMO_WATER_SHIP

> 위치: [`Games/Release_Game/DEMO_WATER_SHIP`](Games/Release_Game/DEMO_WATER_SHIP) · 메인 Demo([Tri_World](#-demo-프로젝트--tri_world))와 별도로 추가된 데모입니다. **지금은 솔루션과 엔진 참조에서 빠져 있어**(엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 실행하려면 프로젝트를 솔루션에 다시 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)). 범선(Frigate)은 [PBR](#pbr-metallic--roughness) Material로 그려집니다.

[Water 평면 반사 셰이더](#water-material--planar-reflection), 다른 FBX 소스의 외부 모델(범선 `frigate.fbx`)을 엔진 파이프라인에 올리는 과정, 포탄 발사 이펙트([Effect System](#effect-system-fpeffectsystem)의 빌보드 파티클 + 점광원)를 한 장면에서 보여주는 데모입니다. 3인칭 카메라 하나로 조작하며 Possess 전환은 없습니다.

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `DEMO_WATER_SHIP`을 솔루션에 추가하고 엔진의 `ProjectReference`를 바꾼 뒤([실행할 게임 바꾸기](#실행할-게임-바꾸기)) `Release\|x64` 빌드 → `x64/Release/DEMO_WATER_SHIP.exe` |
| 디버그 실행 | 위와 같이 참조를 바꾼 뒤 `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> 그래픽 옵션은 `Assets/GameProject.json`의 `GameSetting`에서 `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`로 설정되어 있습니다 ([GameSetting](#gamesetting) 참고).

### 씬 구성 (`Assets/Level/DemoWaterShip.json`)

| 클래스 | 수 | 베이스 | 구성 | 설명 |
|---|:-:|---|---|---|
| `Player` | 1 | `FPPawn` | StaticMesh(`Cube_StaticMesh`, 표식용) + SpringArm + Camera | 시작 시 Possess. WASD로 이동, IJKL/오른쪽 마우스로 카메라 회전, 마우스 휠로 줌(`TargetArmLength` 4~60 클램프) |
| `AWater` | 1 | `FPActor` | StaticMesh(`Plane_StaticMesh`, Scale 250) + `FPPlanarReflectionComponent` | 흐르는 물 표면. [Water Material · Planar Reflection](#water-material--planar-reflection) 참고 |
| `ADirectionalLight` | 1 | `FPActor` | DirectionalLight | Direction `(-0.43, -0.64, -0.64)`, `SetShadowBias(0.45f)`로 CSM 그림자 Bias를 기본값보다 키우고, `SetStrength(3.0f)`로 세기를 3배로 함(PBR뿐 아니라 Blinn-Phong 메시에도 적용) ([Cascade Shadow Map](#cascade-shadow-map-csm) 참고) |
| `ASkyLight` | 1 | `FPActor` | `FPSkyLightComponent` | 컴포넌트 기본 SphereMap(`DefaultSphereMap`, 생성자의 `SetSphereMap` 호출은 삭제됨) + `SetLightIntnesity(1.0f)`(이전 `0.5f`). 환경 반사와 PBR의 IBL 간접광에 사용 ([Environment Mapping](#environment-mapping-sky-light--sphere-map) 참고) |
| `ASkyBox` | 1 | `FPActor` | StaticMesh(`SkyBoxQuad_StaticMesh`) | 배경 SphereMap(`DefaultSphereMap`). Material의 `bIsSky`로 Sky 서브 패스에서 가장 먼저 그려짐 (예전 `SetPriority(-999)`는 삭제됨, [SkyBox](#skybox)) |
| `AColorBox` × 4 | 4 | `FPActor` | StaticMesh | `Box_Red` · `Box_Green` · `Box_Blue` · `Box_Orange`. 액터 이름에 포함된 색 문자열로 `ColorBox_<색>_StaticMesh`를 고르고, 물 평면 반사가 비추는 테스트용 오브젝트로 물 주위에 배치됨 |
| `Frigate` | 1 | `FPActor` | StaticMesh × 41 (`Object_2`~`Object_42_StaticMesh`, `frigate.fbx`) | 범선 모델. [Frigate · Cannon · 발사 이펙트](#frigate--cannon--발사-이펙트) 참고 |
| `Cannon` | 1 | `FPActor` | StaticMesh(`Canon_1_StaticMesh`, Scale 0.33) | 별도 대포(`Canon_T2.fbx`) 1정. 레벨의 `CannonSocket` 액터를 자기 총구로 붙여 씀 |
| `CannonSocket` | 1 | `FPActor` | (메시 없음) | `Cannon01`의 총구 위치 · 방향(레벨 JSON의 월드 transform)만 제공하는 소켓 액터. 이름이 `"<Cannon 이름>_Muzzle"`이어야 짝이 맞음 |
| `CannonFireFX` | 1 | `FPActor` | `FPPointLightComponent` 풀 | **점광원(동적 광원)만** 담당하는 월드 액터. 레벨에 1개만 두고 모든 `Frigate` · `Cannon`이 공유. 연기 · 섬광 Billboard는 더 이상 이 액터가 아니라 `CannonFireEffectSystem`([Effect System](#effect-system-fpeffectsystem))이 그리며, `FPStaticMeshComponent` · `MakeQuad` · `SetCastShadow(false)` 같은 판 관리 코드는 삭제됨 |
| `CannonBall` | 1 | `FPActor` | StaticMesh(`Sphere_StaticMesh`) 풀 | 포탄(중력 낙하) 오브젝트 풀. `Frigate` · `Cannon`이 공유 |

### Water Material · Planar Reflection

`AWater`는 `Plane_StaticMesh`에 `Water_Material`(`WaterVertexShader` + `WaterPixelShader`)을 입히고, 물 표면과 분리된 `FPPlanarReflectionComponent`(Forward가 평면 법선이라 `-90°` 회전해 둠, [Planar Reflection](#planar-reflection-평면-반사) 공유 구현)로 주변(`AColorBox` 등)을 비춥니다.

| 항목 | 내용 |
|---|---|
| `WaterSettings`(`AWater.h`) | `FlowSpeed`(0.3) · `DistortionStrength`(0.8) · `Tiling`(20) · `ReflectionAmount`(0.8) · `WaterColor`(짙은 청록) — 기본값. `Tick()`마다 `FlowPhase`를 `[0,1)`로 누적해 UV를 흘려보냄 |
| 전달 | `AWater::ApplyWaterParameters()`가 매 프레임 `Material.SetParameter(PS, "WaterSettings", ...)`로 위 값을 Water Material의 PS 상수 버퍼에 그대로 올림 |
| 반사 제외 | `Reflection->AddHiddenActor(this)`로 물 자신은 자기 반사 목록에서 빠짐(무한 반사 방지) |
| 에셋 | `WaterPixelShader.psh` / `WaterVertexShader.vsh`(신규), `Water_RenderTarget.json` / `Water_DepthStencil.json`(반사 전용 RT), `Water/WaterBump.json`(흐름 왜곡용 범프 텍스처) |

### Frigate · Cannon · 발사 이펙트

`frigate.fbx`는 Blender에서 만든 외부 모델로, [FBX 변환 도구](#fbx-변환-도구-fbxtostaticmeshjsontranslator)가 노드(`Object_2`~`Object_42`, 41개) · 텍스처(`Image_0`~`Image_63`, 64장) · Material Instance 전체를 JSON으로 뽑아낸 뒤 `GameAssets.json`에 경로가 전부 풀어서 적혀 있어 한꺼번에 로드됩니다. `Frigate::Initialize()`는 같은 번호 범위로 StaticMeshComponent 41개를 만들어 한 루트(`FPSceneComponent`)에 붙입니다.

| 항목 | 내용 |
|---|---|
| 좌표계 변환 | Blender(Z-Up, 오른손) → 엔진(Y-Up, 왼손)은 **y · z를 맞바꿈**(위치 `(x,y,z)→(x,z,y)`, 쿼터니언 `(w,x,y,z)→(w,-x,-z,-y)`). `Frigate.cpp` 상단 주석에 공식이 정리되어 있음 |
| 포구(Muzzle) | 소켓 컴포넌트를 쓰지 않고, Blender에서 내보낸 `Assets/Model/KM/frigate/Cannon_Muzzles.json`(배 모델 기준 로컬 좌표)을 `Frigate::LoadMuzzles()`가 읽어 포구 34개의 위치 · 회전을 보관. 발사 때마다 배의 **그 순간 월드 transform**을 곱해 월드 포구 위치 · 방향을 구하므로, 배가 움직이거나 돌아도 포구가 따라감 |
| `Frigate::Fire(ESide)` | `ESide::All` / `Left`(모델 x < 0) / `Right`로 포구를 걸러 쏨. 쏠 때마다 `CannonFireFX::Fire(위치, 방향)` + `CannonBall::Launch(위치, 방향)`를 포구마다 호출하고 쏜 개수를 반환 |
| `Cannon`(별도 대포) | `Canon_T2.fbx` 1정. `BeginPlay()`에서 이름이 `"<자기 이름>_Muzzle"`인 `CannonSocket`을 찾아 **지금 월드 위치를 유지한 채** 대포 메시에 붙이고(`AttachKeepWorld`), `Fire()` 시 그 소켓의 월드 transform만 읽어 같은 FireFX · Ball 풀을 씀 |
| `Ship` 부착 | 둘 다 `BeginPlay()`에서 `"Ship"` 클래스 액터를 찾아 있으면 자신을 붙이지만, 이 데모의 레벨 JSON에는 `Ship` 액터가 없어 **둘 다 레벨에 놓인 위치에 고정**됨(조종 가능한 배가 있는 프로젝트로 그대로 포팅 가능하게 남겨 둔 경로) |
| `CannonFireFX` | 점광원(최대 40개)만 고정 배열로 돌려씀. `Fire(Pos, Dir, bLight)`는 **연기 · 섬광을 `FPEffectSystemManager::GetOrCreate<CannonFireEffectSystem>()->Fire(Pos, Dir)`에 위임**하고, `bLight`이면 총구 1m 앞에 점광원 1개(0.3초, 세기 15 → 0)를 배정 |
| `CannonFireEffectSystem` *(신규)* | `FPEffectSystem` 상속. 연기(`Puff`, 최대 448칸) · 섬광(`Flash`, 최대 40쌍)을 고정 배열 Pool로 돌려씀. `Fire(Pos, Dir)` 한 번에 연기 12개 + 섬광 1쌍을 비어 있는 칸(섬광은 빈 칸이 없으면 남은 시간이 가장 짧은 칸을 덮어씀)에 배정. `Update`는 위치 · 공기 저항 · 바람 · 수명, `CollectRenderData`는 크기 · 색(주황 → 회색, 빠르게 나타나 천천히 사라짐)을 계산해 Submit. 정면 별은 보통 빌보드, 옆 불꽃은 `Axis`를 포신 방향으로 고정한 늘인 빌보드. `Smoke` · `MuzzleFront` · `MuzzleSide` Material(`FX_Smoke_Material` 등)은 `Initialize()`에서 **System당 하나씩만** 만들어 모든 Puff · Flash가 공유. `GameProjectLoader`가 `RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem")`로 등록 |
| `CannonBall` | 포탄도 고정 배열 풀(`Ball[]`). `Launch`로 발사(속도 20m/s, 중력 9.8m/s² 낙하 적용), 수면(`GROUND_Y = 0`, `AWater`의 y) 아래로 내려가거나 10초가 지나면 비활성화돼 재사용됨. 포탄마다 `AssetManager->MakeMaterial("DefaultMaterial")`로 **자신만의 Material 인스턴스**를 만들어 색(짙은 쇠색)을 입힘 — 엔진 `DefaultMaterial`을 직접 고치면 그걸 쓰는 다른 메시도 같이 바뀌기 때문 |
| PBR Material | `Assets/Material/KM/frigate/`의 77개(기본 36 + Instance 41)가 PBR 파라미터로 바뀜. 기본 Material은 모두 `DefaultPBRPixelShader`, Instance는 39개가 `FrigatePBRPixelShader`(Albedo · Normal 텍스처), 텍스처가 없는 `CannonRope`(Object_9) · `Glass`(Object_17) 2개는 `DefaultPBRPixelShader`. 기본 Material의 값은 `Metallic 0` · `Specular 0.25` · `NormalStrength 2.0`. 깃발 · 돛(`Flag_01` · `Flag_02` · `Sail.002`)은 `TwoSided: true`. `LoadAssets()`는 `KM/FrigatePixelShader` 대신 `KM/FrigatePBRPixelShader`를 로드 |

### 조작법

| 키 | 동작 |
|:-:|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | 이동 (카메라가 보는 방향 기준: 전/후는 Pitch 포함 Forward, 좌/우는 수평 Right) |
| <kbd>I</kbd> <kbd>J</kbd> <kbd>K</kbd> <kbd>L</kbd> | 카메라 Pitch / Yaw 회전 |
| **마우스 휠** | 카메라 줌 (SpringArm 길이 4~60) |
| <kbd>Enter</kbd> | 모든 `Frigate` · `Cannon`에서 전체(All) 포구 발사 |
| <kbd>Enter</kbd> + <kbd>2</kbd> | `Frigate`의 **왼쪽 뱃전**만 발사 (`Cannon`은 그대로 전체 발사) |
| <kbd>Enter</kbd> + <kbd>3</kbd> | `Frigate`의 **오른쪽 뱃전**만 발사 |
| **게임패드** L-Stick / R-Stick | 이동 / 카메라 회전, LT·RT로 줌 |

> 숫자 키(<kbd>1</kbd>~<kbd>3</kbd>)는 <kbd>Enter</kbd>와 함께 눌러야 효과가 있습니다. `GameController::FireCannon`이 `IsDown(VK_RETURN)`을 먼저 확인하고, 숫자 키 상태로 `Frigate::ESide`만 바꿉니다 — 숫자 키 단독 입력은 아무 동작도 하지 않습니다.

---

## 🎬 Demo 프로젝트 — DEMO_WATER

> 위치: [`Games/Release_Game/DEMO_WATER`](Games/Release_Game/DEMO_WATER) · [Ocean](#ocean-gerstner-wave) 기능을 보여주는 새 데모입니다. **지금은 솔루션과 엔진 참조에서 빠져 있고 엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)** 이므로, 실행하려면 프로젝트를 솔루션에 다시 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)).

하늘(SkyBox Quad) · 태양광 · Gerstner Wave 바다를 놓고 자유 비행 카메라로 둘러보는 장면입니다.

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `DEMO_WATER`를 솔루션에 추가하고 엔진의 `ProjectReference`를 `DEMO_WATER`로 바꾼 뒤([실행할 게임 바꾸기](#실행할-게임-바꾸기)) `Release\|x64` 빌드 → `x64/Release/DEMO_WATER.exe` |
| 디버그 실행 | 위와 같이 참조를 바꾼 뒤 `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`.

### 씬 구성 (`Assets/Level/DemoWater.json`)

| 클래스 | 수 | 베이스 | 설명 |
|---|:-:|---|---|
| `ASkyLight` | 1 | `FPActor` | `FPSkyLightComponent`, `SetLightIntnesity(1.0f)`. 시작 SphereMap은 **커스텀(`DemoWaterSphereMap`)** — <kbd>F1</kbd>로 `DefaultSphereMap`과 토글 |
| `ASkySphere` | 1 | `FPActor` | 엔진의 `SkyBoxQuad_StaticMesh`로 그리는 배경 ([SkyBox](#skybox)). 배경 텍스처도 `ASkyLight`와 함께 <kbd>F1</kbd>로 토글 |
| `ADirectionalLight` | 1 | `FPActor` | Direction `(-0.43, -0.64, -0.64)`, `SetShadowBias(0.45f)`, `SetStrength(3.0f)` |
| `AOcean` | 1 | `FPActor` | `FPOceanComponent`(`BumpWaterMaterial`) + 수면 위 작은 `FloatingPlane`(`DefaultPBRMaterial`, Bump 영향 없는 참고용 평면) + `FPPlanarReflectionComponent`(`Ocean_RenderTarget`/`DepthStencil`). <kbd>F2</kbd>~<kbd>F4</kbd>로 Bump · 그림자를 토글 |
| `AFreeCam` | 1 | `FPPawn` | SpringArm(길이 `0`) + Camera. 시작 시 스스로 Possess. 시작 위치 `(0, 15, -40)` |

### Ocean 설정 (`AOcean::Initialize`)

격자는 `Cells 100` · `OceanPlaneSize 1000`. 시작 상태는 Bump + Wave가 켜진 상태(`SetBumpEnabled(true)`)이며, 파도는 3개입니다.

| 파도 | 방향 `(dx, dz)` | `Amplitude` | `Wavelength` | `Steepness` | `Phase` |
|:-:|---|---|---|---|---|
| 0 | `(0.958, 0.287)` | 0.6 | 25 | 0.6 | 0 |
| 1 | `(0.371, -0.928)` | 0.35 | 14 | 0.5 | 1 |
| 2 | `(-0.651, 0.759)` | 0.2 | 7 | 0.4 | 2 |

<kbd>F2</kbd>(`AOcean::SetBumpEnabled`)를 끄면 Wave가 1개(`Amplitude 0`)로 줄고 `WaterBumpParameter`도 흐름 없는 값으로 바뀌어 **완전히 평평한 바다**가 됩니다. `FloatingPlane`(수면 위 `y = 2`, `100× Scale`의 작은 `Plane_StaticMesh`)은 Bump · Wave와 무관하게 항상 평평한 채로 남아, Ocean의 변위를 비교하는 기준 역할을 합니다.

### `AOcean`의 Planar Reflection + 디버그 토글

`AOcean`은 `ALake`와 같은 패턴으로 `FPPlanarReflectionComponent`(법선이 수면 위를 향하도록 `-90°` 회전, `Ocean_RenderTarget`/`Ocean_DepthStencil`, `AddHiddenActor(this)`로 자기 자신은 반사에서 제외)를 만들어 **IBL과 평면 반사를 `ReflectionWeight`로 섞는 PBR 경로**를 씁니다 ([PBR 연동 — PlanarReflection.hlsli · ReflectionWeight](#pbr-연동--planarreflectionhlsli--reflectionweight)).

| 키 | 함수 | 동작 |
|:-:|---|---|
| <kbd>F1</kbd> | `GameController::ToggleSkySphere` | `ASkySphere` 배경 텍스처 + `ASkyLight`의 IBL용 SphereMap을 **기본값(`DefaultSphereMap`) ↔ 커스텀 파노라마(`DemoWaterSphereMap`, CFA 복도 사진)**로 토글 |
| <kbd>F2</kbd> | `GameController::ToggleOceanBump` | Ocean을 **Bump + Gerstner Wave가 적용된 상태 ↔ Bump 없이 평평한 상태**로 토글(`AOcean::SetBumpEnabled`, 내부적으로 Bump 텍스처 상태도 함께 바뀜) |
| <kbd>F3</kbd> | `GameController::ToggleOceanBumpTexture` | Wave/Tiling 등 파라미터는 그대로 두고 **Bump 텍스처만** `OceanBump` ↔ `Default_Texture512`(범프 영향 없음)로 On/Off(`AOcean::SetBumpTextureEnabled`) |
| <kbd>F4</kbd> | `GameController::ToggleOceanShadow` | Ocean이 Shadow Map에 그려지는지(그림자를 드리우는지)를 On/Off(`AOcean::SetCastShadow`) |

> `DebugBRDFLUTMaterial`/`DebugBRDFLUTPixelShader`(`PBR.hlsli::UE_SchlickFresnel`을 그대로 화면에 출력하는 디버그 전용 PS, Ocean과 같은 F0)도 `GameProjectLoader::LoadAssets()`가 로드해 두었지만, **아직 어떤 액터에도 자동으로 적용되지 않습니다** — 필요하면 코드에서 직접 `SetMaterial(AssetManager->MakeMaterial("DebugBRDFLUTMaterial"))`로 테스트용으로 붙여야 합니다.

### `BumpWaterMaterial` · `BumpWaterPixelShader`

VS는 엔진의 `DefaultOceanVertexShader`를 그대로 쓰고 PS만 교체합니다. 높이 텍스처 `OceanBump.png`(256×256, R 채널)를 `BumpTex`(`t0`, `Filter_Bi_Linear_Sampler_Wrap`)로 받고, `PlanarReflectionTex`(`t122`, `Ocean_RenderTarget`)를 추가로 선언합니다. `bUsePlanarForwardReflections: true` · `Material.Metallic: 0.0` · `Material.Specular: 1.0`.

| 단계 | 내용 |
|---|---|
| 두 겹의 Bump | 큰 결(가중치 0.68, Tiling `RepeatCount = 20`, 속도 `(0.03, 0.02)`)과 잔물결(가중치 0.32, Tiling 3배, 약 53° 회전, 다른 방향으로 흐름)의 높이 기울기를 합침. 겹마다 4번 샘플하는 중앙 차분 |
| PBR 직접광 | 기울기를 Tangent Space 노멀로 바꿔 `PBRSurfaceData.Normal`에 넣고 `CalculatePBR` 호출 — Shadow가 곱해진 직접광만 돌려받음 |
| IBL · Planar Reflection | VS가 `ReflectionViewProj`로 계산한 `ReflectionClip`(TEXCOORD4)을 받아 `CalculatePBRIBL`과 `CalculatePBRPlanarReflection`을 각각 호출하고, `lerp(IBL, PlanarReflection, saturate(ReflectionWeight))`로 섞은 뒤 `LightColor × LightIntensity`를 곱해 간접광으로 씀(예전의 Fresnel 림 덧셈 연출은 삭제됨) |

### 조작법

| 키 | 동작 |
|:-:|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | 비행 이동 (전/후는 Pitch까지 포함한 시선 방향, 좌/우는 수평) |
| <kbd>I</kbd> <kbd>J</kbd> <kbd>K</kbd> <kbd>L</kbd> | 카메라 Pitch / Yaw 회전 |
| <kbd>F1</kbd> | 배경 · 환경광(IBL) SphereMap 토글 (`DefaultSphereMap` ↔ `DemoWaterSphereMap`) |
| <kbd>F2</kbd> | Ocean Bump + Wave 전체 On/Off |
| <kbd>F3</kbd> | Ocean Bump **텍스처만** On/Off (Wave는 유지) |
| <kbd>F4</kbd> | Ocean이 그림자를 드리우는지(Shadow Map에 그려지는지) On/Off |

게임패드 · 마우스 입력은 매핑하지 않았습니다.

---

## 🧪 Dev 테스트 프로젝트 — TEST_PBR

> 위치: [`Games/Release_Game/TEST_PBR`](Games/Release_Game/TEST_PBR) · 예전에는 `.sln`의 **`Dev` 솔루션 폴더**에 속했으나 지금은 솔루션에서 빠져 있는, PBR Material 수치와 텍스처 기반 PBR 모델을 눈으로 바로 확인하기 위한 작은 테스트 프로젝트입니다. 다른 Demo처럼 스토리나 조작 체험용이 아니라, **엔진을 고치면서 PBR 결과를 빠르게 들여다보는 용도**입니다.

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | 엔진의 `ProjectReference`를 `TEST_PBR`로 바꾼 뒤([실행할 게임 바꾸기](#실행할-게임-바꾸기)) `Release\|x64` 빌드 → `x64/Release/TEST_PBR.exe` |
| 디버그 실행 | 위와 같이 참조를 바꾼 뒤 `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`.

### 씬 구성 (`Assets/Level/TestPBR.json`)

| 클래스 | 수 | 베이스 | 설명 |
|---|:-:|---|---|
| `ASkyLight` | 1 | `FPActor` | 엔진 기본 `DefaultSphereMap`으로 IBL 제공 |
| `ASkySphere` | 1 | `FPActor` | 배경 ([SkyBox](#skybox)) |
| `ASphere` | 1 | `FPActor` | PBR 재질을 확인하는 메인 오브젝트. <kbd>F1</kbd>로 모델 전체를 교체([모델/머티리얼 전환](#모델머티리얼-전환) 참고), <kbd>T</kbd>/<kbd>F</kbd>/<kbd>G</kbd>/<kbd>H</kbd>로 제자리 회전 |
| `ADirectionalLight` | 1 | `FPActor` | Direction `(-1, -1, -1)`, `SetShadowBias(0.45f)`, `SetStrength(1.0f)` |
| `ALightColorSphere` | 1 | `FPActor` | 빛의 방향 · 색을 눈으로 확인하는 **디버그 마커 구**(아래) |
| `Axis` | 1 | `FPActor` | 월드 축 Gizmo |
| `AFreeCam` | 1 | `FPPawn` | SpringArm(길이 `0`, `TargetArmLength`는 자유 비행이라 항상 `0`) + Camera. 시작 시 스스로 Possess. 시작 위치 `(0, 15, -40)` |

### 모델/머티리얼 전환 — `ASphere::ToggleModel`

<kbd>F1</kbd>(`GameController::ToggleSphereModel`)을 누르면 `ASphere`의 메시 · Material · 스케일이 통째로 바뀝니다.

| 상태 | StaticMesh | Material | 설명 |
|:-:|---|---|---|
| 기본(`bUsingSubstanceModel = true`) | `SubstanceSphere_StaticMesh`(`sphere_sampleScene_1cm.fbx`) | `SubstanceSphereMaterial` + `TexturedPBRPixelShader` | Substance Painter로 만든 BaseColor · Metallic · Roughness · AO · Normal 텍스처 5장을 그대로 샘플하는 **텍스처 기반 PBR** |
| 토글 후 | 엔진 기본 `Sphere_StaticMesh`(FBX에 100배가 구워져 있어 반지름 50) | `PBRTestMaterial` + `DefaultPBRPixelShader` | 텍스처 없이 **Material 상수만**으로 보는 PBR(Metallic/Roughness/Specular를 JSON에서 직접 조정하며 확인하는 용도). 두 모델의 눈에 보이는 크기를 맞추려고 컴포넌트 Relative Scale을 100배 차이(`0.01` vs `1.0`)로 보정 |

### `ALightColorSphere` — 빛 디버그 마커

`ADirectionalLight`를 찾아(`FPGameplayStatics::GetActorOfClass`) 매 Tick마다 자신을 **빛 방향의 반대쪽으로 일정 거리 이동**시키고, Material의 `BaseColor`를 **빛의 현재 색(`LightColor`)** 으로 덮어씁니다 — 즉, 하늘에 떠서 "지금 빛이 이 방향·이 색"이라는 걸 보여주는 구입니다. 이를 위해 `FPLightComponent`에 새 Getter **`GetDirection()`** · **`GetLightColor()`**(둘 다 `const`, 읽기 전용)가 추가됐습니다.

### 조작법

| 키 | 동작 |
|:-:|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | 비행 이동 |
| <kbd>I</kbd> <kbd>J</kbd> <kbd>K</kbd> <kbd>L</kbd> | 카메라 Pitch / Yaw 회전 |
| <kbd>T</kbd> <kbd>G</kbd> | `ASphere` 제자리 Pitch(X축) 회전 (+/−) |
| <kbd>F</kbd> <kbd>H</kbd> | `ASphere` 제자리 Yaw(Y축) 회전 (+/−) |
| <kbd>F1</kbd> | `ASphere` 모델 전환 (텍스처 기반 PBR ↔ Material 상수만) |

게임패드 입력은 매핑하지 않았습니다. `ASphere`는 `FPPawn`이 아니라 `FPActor`라 직접 입력을 받지 못하므로, `GameController::RotateSphere` / `ToggleSphereModel`이 `GetActorOfClass`로 찾아 그대로 전달합니다.

---

## 🧪 Dev 테스트 프로젝트 — TEST_DECAL

> 위치: [`Games/Release_Game/TEST_DECAL`](Games/Release_Game/TEST_DECAL) · 예전 `.sln`의 **`Dev` 솔루션 폴더**에 속했던, **[Screen Space Decal](#screen-space-decal)** 기능을 눈으로 확인하기 위한 작은 테스트 프로젝트입니다. 예전에는 엔진이 이 프로젝트를 참조했지만 **지금은 솔루션과 엔진 참조에서 빠져 있어**(현재 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)) 실행하려면 [실행할 게임 바꾸기](#실행할-게임-바꾸기)대로 다시 추가해야 합니다.

### 실행

| 방법 | 절차 |
|---|---|
| 패키지 실행 | `Release\|x64` 빌드 → `x64/Release/TEST_DECAL.exe` |
| 디버그 실행 | `Debug\|x64`, 시작 프로젝트 **Runner** → F5 |

> 그래픽 옵션(`Assets/GameProject.json`의 `GameSetting`): `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`. **MSAA가 4라서 Decal의 `ResolveDecalSceneDepth` 경로(Scene Depth MSAA 대응)가 실제로 동작하는 것을 확인할 수 있습니다.**

### 씬 구성 (`Assets/Level/TestDecal.json`)

| 클래스 | 수 | 베이스 | 설명 |
|---|:-:|---|---|
| `ASkyLight` · `ASkySphere` | 각 1 | `FPActor` | 환경광(IBL) · 배경. 둘 다 엔진 기본 `DefaultSphereMap`을 그대로 씀 |
| `ADirectionalLight` | 1 | `FPActor` | Direction `(-1,-1,-1)`, `SetShadowBias(0.45f)`, `SetStrength(1.0f)` |
| `APlane`(`Floor_1`) | 1 | `FPActor` | 바닥. `Plane_StaticMesh`(Scale 100)를 회전 없이 그대로 사용 — 이미 +Y를 향해 누워 있음 |
| `ACube`(`Cube_1`) | 1 | `FPActor` | `Cube_StaticMesh`(Scale 3, 위치 `(30, 3, 30)`). Decal이 바닥뿐 아니라 **다른 Geometry와도 교차**할 때의 모습을 보여주는 용도 |
| `ADecal`(`Decal_1`) | 1 | `FPActor` | 테스트 대상. 위치 `(0, 10, 0)`, Pitch `90°`로 돌려 투영 방향(Local `+Z`)이 바닥(월드 `-Y`)을 향하게 함. 방향키로 바닥 위를 이동시키며 확인 |
| `AFreeCam` | 1 | `FPPawn` | SpringArm(길이 `0`) + Camera. 시작 시 스스로 Possess. 시작 위치 `(0, 40, -80)` |

### `ADecal`

| 항목 | 내용 |
|---|---|
| `ADecal::Initialize()` | `FPDecalComponent`를 만들어 `TestDecalMaterial`을 입히고 `DecalSize = (60, 60, 80)`(Width·Height·Depth), `SetProjectionAngleFade(0.5f, 0.9f)`로 Grazing 면(예: Cube 옆면) Fade 아웃을 설정 |
| `TestDecalMaterial` | `DefaultDecalVertexShader` + `DefaultDecalPixelShader`, `BaseColorTexture = TestDecalTexture`(`OctagonDecal.png`), `BlendState: "BS_DECAL_ALPHA"`(Material에 적어도 실제로는 `DecalRenderPass`가 항상 `BS_DECAL_ALPHA`로 덮어씀) |

### 조작법

| 키 | 동작 |
|:-:|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | FreeCam 이동 |
| <kbd>I</kbd> <kbd>J</kbd> <kbd>K</kbd> <kbd>L</kbd> | FreeCam 회전 |
| <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | `ADecal`을 바닥 평면(X-Z) 위에서 이동(`MoveLimit = ±90`으로 바닥을 벗어나지 않게 제한) |

게임패드 입력은 매핑하지 않았습니다. `GameController::MoveDecal`이 `GetActorOfClass`로 `ADecal`을 찾아 `Move()`를 그대로 호출합니다.

---

## 🧪 Dev 테스트 프로젝트 — CubeField

> 위치: [`Games/Release_Game/TEST_CubeField`](Games/Release_Game/TEST_CubeField) · [`Games/Release_Game/TEST_Effect_CubeField`](Games/Release_Game/TEST_Effect_CubeField). **Draw Call 수**와 [Effect System](#effect-system-fpeffectsystem)의 **GPU Instancing**을 확인하는 테스트 프로젝트입니다. 두 프로젝트 모두 **지금 솔루션에 없고** 엔진 참조는 [TEST_Panokseon](#-dev-테스트-프로젝트--panokseon--turtleship--texturecompression)이므로, 실행하려면 `.vcxproj`를 솔루션에 추가하고 참조를 바꿔야 합니다([실행할 게임 바꾸기](#실행할-게임-바꾸기)).

| 프로젝트 | 내용 |
|---|---|
| `TEST_CubeField` | 개별 `ACube` **169개**(13 × 13, 간격 3)와, 같은 배치를 하나로 합친 Mesh(`CubeField169.fbx`, 빨간 Material)를 <kbd>F1</kbd>로 바꿔 보며 Draw Call 수를 비교 |
| `TEST_Effect_CubeField` | 위 장면에 PROTO2의 발사 이펙트(`CannonFireFX` · `CannonFireEffectSystem`)를 옮겨 와, 169개 Cube 윗면에서 한꺼번에 발사해 Instancing 부하를 확인 | 바닥에 `AReflectionFloor`(PlanarReflection 평면)가 추가돼 있고 기본은 **Off**입니다.

### 조작

| 키 | 동작 | 프로젝트 |
|---|---|---|
| <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> · <kbd>I</kbd><kbd>J</kbd><kbd>K</kbd><kbd>L</kbd> | 자유 비행 카메라 이동 · 회전 (시작 위치 0, 65, −37.5) | 둘 다 |
| <kbd>F1</kbd> | 개별 Cube 169개 ↔ 합친 Mesh 1개 | 둘 다 |
| <kbd>Space</kbd> | 169개 Cube에서 위쪽으로 한 번 발사 (발사 1회당 연기 12개 + 총구 섬광) | `TEST_Effect_CubeField` |
| <kbd>F2</kbd> | 1초마다 자동 발사 On/Off | `TEST_Effect_CubeField` |
| <kbd>F3</kbd> | 바닥 PlanarReflection On/Off (`GameController::ToggleReflection`, 시작은 Off) | `TEST_Effect_CubeField` |

결과는 콘솔의 `[RenderingDevice] Frame DrawCall Count = N` 로그로 확인합니다. Effect Pool은 연기 · 섬광 각각 100,000칸입니다(`SMOKE_MAX` · `FLASH_MAX`).

> 그래픽 옵션: `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1280×800`, `VSync: true`. 소스를 읽고 정리한 것이며, 빌드 · 실행과 Draw Call 수 측정은 하지 못했습니다.

---

## 🧪 Dev 테스트 프로젝트 — Panokseon · TurtleShip · TextureCompression

> 위치: [`Games/Release_Game/TEST_Panokseon`](Games/Release_Game/TEST_Panokseon) · [`Games/Release_Game/TEST_TurtleShip`](Games/Release_Game/TEST_TurtleShip) · [`Games/Release_Game/TEST_TextureCompression`](Games/Release_Game/TEST_TextureCompression). 큰 FBX 모델을 [FBXToStaticMeshPBRJsonTranslator](#fbx-변환-도구-fbxtostaticmeshpbrjsontranslator)로 변환해 불러오고, **PBR · IBL · Cascade Shadow · Planar Reflection**과 **DXT 압축 텍스처**를 한 장면에서 확인하는 Dev 테스트 프로젝트입니다. 이 중 **`TEST_Panokseon`만 솔루션(`Release` 솔루션 폴더)에 있고 엔진이 현재 참조**합니다. 나머지 둘은 폴더와 `.vcxproj`만 있어 실행하려면 [실행할 게임 바꾸기](#실행할-게임-바꾸기)대로 추가해야 합니다.

| 프로젝트 | 모델 Actor | 에셋 규모 | 내용 |
|---|---|---|---|
| `TEST_Panokseon` | `APanokseon` (`Panokseon.fbx`) | StaticMesh 367 · Material(Instance) 367 · Texture 399(DXT5 1K) | 판옥선. 전용 PS `PanokseonPBRPixelShader`(`DiffuseColor` · `NormalMap` · `OcclusionRoughnessMetallic`). 바닥 `AReflectionFloor` 포함 |
| `TEST_TurtleShip` | `ATurtleShip` (`TurtleShip.fbx`) | StaticMesh 165 · Texture 227(DXT5 1K, `DefaultTexture_Linear` 포함) | 거북선. 같은 구성에 `AReflectionFloor` 포함. 압축 포맷이 DXT5 하나라 JSON 이름에 접미사가 없음 |
| `TEST_TextureCompression` | `ATestModel` (`shipPinnacePBR.fbx`) | StaticMesh 57 · Material(Instance) 55 · Texture 27 (PNG와 DXT1 ~ DXT5 세트) | **압축 포맷별 비교용**. 전용 PS `ShipPinnacePBRPixelShader`(`DiffuseColor` · `NormalMap` · `ReflectionFactor` · `ShininessExponent`). 반사 바닥 없음 |

### 공통 구성

| 항목 | 내용 |
|---|---|
| 모델 Actor | FBX **노드 하나가 StaticMesh 하나**(변환 도구가 노드마다 JSON을 만듦). Actor가 하드코딩된 이름 배열(`MeshNames`)로 `FPStaticMeshComponent`를 노드 수만큼 만들어 `RootComponent`에 붙임. 각 StaticMesh JSON이 자기 Material을 가지고 있어 `SetMaterial`은 부르지 않음 |
| 로드 순서 | `GameProjectLoader.cpp`가 **Texture → Material(Instance) → StaticMesh** 순으로 JSON 이름 배열(`TextureBaseNames` · `MaterialBaseNames` · `StaticMeshBaseNames`)을 돌며 `LoadTexture` · `LoadMaterial` · `LoadStaticMesh` 호출. 원본 `_Material.json`은 아무도 참조하지 않아 Instance만 로드 |
| 환경 | `ASkyLight` · `ASkySphere` — 엔진 기본 `DefaultSphereMap`(IBL · 배경), `ADirectionalLight`, `AFreeCam`(시작 위치 `(0, 15, −40)` 안팎 · Pitch 15°) |
| 반사 바닥 `AReflectionFloor` | `Plane_StaticMesh`(스케일 150, `y = −1`) + `ReflectionFloor_Material`(`bUsePlanarForwardReflections: true`) + `FPPlanarReflectionComponent`(−90° 회전해 로컬 +Z가 바닥 법선, `ReflectionFloor_RenderTarget` · `ReflectionFloor_DepthStencil`, 바닥 자신은 `AddHiddenActor`로 반사 대상에서 제외). `SetReflectionActive(bool)`로 바닥 Mesh와 반사 컴포넌트를 함께 켜고 끔 |
| 그래픽 옵션 | `MSAA: 4`, `AnisotropicFiltering: 16`, `Resolution: 1920×1080`, `VSync: false`, `Hz: 60`, **`FullScreen: true`**(테두리 없는 창). `TEST_Panokseon` · `TEST_TurtleShip`은 `Input.ShowCursor: false`(커서 숨김), `TEST_TextureCompression`은 `Input` 항목이 없어 커서가 보임 — [GameSetting](#gamesetting) 참고 |

### 조작

| 키 | 동작 | 프로젝트 |
|---|---|---|
| <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> · <kbd>I</kbd><kbd>J</kbd><kbd>K</kbd><kbd>L</kbd> | 자유 비행 카메라 이동 · 회전 | 셋 다 |
| <kbd>F3</kbd> | 바닥 PlanarReflection On/Off (`GameController::ToggleReflection`, **시작은 Off**) | `TEST_Panokseon` · `TEST_TurtleShip` |

### TEST_TextureCompression — 압축 포맷 전환

`ATestModel::AssetSuffix`(`static constexpr const char*`, 현재 `"dxt5"`)를 `"png"` · `"dxt1"` ~ `"dxt5"` 중 하나로 바꾸고 다시 빌드하면, **같은 이름 뒤에 `_<접미사>`가 붙은** Texture · Material · StaticMesh JSON 세트(`Assets/*/ShipPinnacePBR/<이름>_<접미사>.json`)만 로드됩니다. 실제 StaticMesh 이름은 `<MeshNames[i]>_<접미사>`(예: `..._StaticMesh_dxt1`)이고, 로더(`GameProjectLoader.cpp`)도 같은 값을 참조합니다. 이렇게 포맷별 화질 · 메모리 차이를 같은 장면에서 비교합니다. 에셋 폴더에는 `.dds` 135개와 `.png` 27개가 있습니다.

### 이번에 함께 바뀐 엔진 코드

| 변경 | 내용 |
|---|---|
| 텍스처 로드 실패 방어 | 텍스처 파일을 못 찾아 `ShaderResourceView`가 null이면 `GetTextureDesc`를 부르지 않고 건너뜁니다(예전에는 null을 역참조해 죽음) |
| Material fallback | `MakeMaterial`이 등록되지 않은 이름에 쓰는 대체가 `DefaultMaterial` → **`DefaultPBRMaterial`**로 바뀜 (PBR 파이프라인의 StaticMesh가 JSON에서 Material을 못 찾을 때도 PBR로 그려지게 하려는 변경으로 보임) |
| 빌드 설정 | `FPMeshNormalRenderProxyList.cpp`는 Release의 **전체 프로그램 최적화(`/GL`)를 끔**(`WholeProgramOptimization = false`) |

> 소스와 에셋 JSON을 읽고 정리한 것이며, 빌드 · 실행은 하지 못했습니다. 메시 · 텍스처 개수는 각 프로젝트의 소스 주석과 `Assets` 폴더의 파일 수를 기준으로 했습니다.

---

## 🚧 알려진 문제 — 소멸 처리

**[Screen Space Decal](#screen-space-decal) 작업과 함께 런타임 소멸 경로 일부가 새로 생겼습니다** — `FPWorld::DestroyActor()`(액터를 안전하게 런타임에 제거), `FPActor`/`FPSceneComponent`의 소멸자(계층을 재귀적으로 정리), `FPWorld::OpenLevel`의 레벨 전환 누수 수정이 이번에 추가됐습니다(아래 각 항목에 ~~취소선~~ + **해결됨**으로 표시). 다만 **엔진 전체가 일관되게 소멸을 지원하는 것은 아직 아니며**, 아래는 여전히 남아 있거나 이번에 손대지 않은 부분입니다. 대부분의 소멸자가 `= default`이거나 비어 있고, `new`로 만든 객체를 소유자가 `delete`하지 않습니다.
Tri_World처럼 *레벨 하나를 열어 종료할 때까지 유지*하는 흐름에서는 드러나지 않지만, 아래 상황에서는 문제가 됩니다.

| 상황 | 현재 결과 |
|---|---|
| 프로그램 종료 | SubSystem · GPU 리소스 미해제, D3D Device 계열 이중 Release |
| 레벨 전환 (`OpenLevel` 재호출) | ~~이전 레벨의 액터가 모두 누수되고, 메시 · 텍스트 · 카메라가 렌더 목록에 남아 계속 사용됨~~ → **해결됨** (아래 참고) |
| 런타임에 액터 `delete` (또는 `FPWorld::DestroyActor()`) | **`DestroyActor()`를 쓰면 안전합니다** — `GameActorList`에서 제거한 뒤 `delete`하며, `FPActor`/`FPSceneComponent` 소멸자가 RootComponent 이하 컴포넌트 트리를 재귀적으로 정리합니다. **`World->IsTicking()`(= Actor들의 `Tick()` 호출 도중)이면 `delete`를 그 프레임의 순회가 끝날 때까지 미룹니다**(`PendingDestroy` 목록, 자기 자신이든 다른 Actor든 안전) — Tick 도중 자기 자신을 지워도 더 이상 멤버에 접근하는 일이 없습니다. **RootComponent 트리 밖의 포인터**(입력 바인딩, UI 등 아래 3번 항목)는 여전히 정리되지 않습니다 |
| 런타임에 컴포넌트 `delete` (또는 `FPSceneComponent::DestroyComponent()`) | **해결됨.** `FPSceneComponent`의 소멸자가 ① 부모가 있으면 **부모의 `ChildComponent`에서 자신을 빼고**, ② 남은 `ChildComponent`를 재귀적으로 `delete`하며, ③ 그 자식이 **다른 Actor의 RootComponent**였다면(예: 배에 붙은 모델) 그 Actor의 참조도 `ClearRootComponent`로 비웁니다. 컴포넌트 하나만 바로 지우고 싶다면 새로 추가된 **`DestroyComponent()`**(Root였다면 Owner의 RootComponent도 비우고 `delete this`)를 쓰면 됩니다 — `FPDecalComponent::RequestDestroy()`는 LifeTime·RenderList 해제까지 겸하는 자신만의 버전을 여전히 따로 둡니다 |

### 1. 소유한 객체를 해제하지 않는 곳

| 소유자 | 해제되지 않는 대상 | 현재 소멸자 |
|---|---|---|
| `FPGameInstance` | 생성자에서 `new`한 SubSystem 23개 | `= default` |
| `FPOceanComponent` | `MakeMaterial`로 만든 Material(교체 전 것 포함), 격자 Mesh의 데이터 · GPU 버퍼 | Render List 등록만 해제 |
| `FPWorld` | `GameActorList`의 모든 액터 | `= default`. `Finalize()` / `UnLoadData()`를 직접 호출해야만 삭제됨(이 자체는 그대로지만, 아래처럼 이제 `OpenLevel`이 알아서 호출함) |
| ~~`FPGameInstance::OpenLevel`~~ | ~~이전 World의 액터 전부~~ | → **해결됨.** `World.reset()` 전에 `GameWorld.World->UnLoadData()`를 먼저 호출하도록 고쳐져서, 레벨을 다시 열어도 이전 레벨의 액터가 제대로 `delete`됩니다 |
| `FPAGameMode` | `GameController`의 Controller들 | `= default` |
| `FPAController` | `InputComponent` | 비어 있음. `FPInputComponent`의 소멸자는 IMC · Input Action을 해제하지만 호출되지 않음 |
| ~~`FPActor`~~ | ~~기본 `RootComponent`, 액터가 `new`로 만든 모든 컴포넌트~~ | → **부분적으로 해결됨.** `FPActor::~FPActor()`가 `delete RootComponent`를 호출하고, `FPSceneComponent::~FPSceneComponent()`가 `ChildComponent`를 재귀적으로 `delete`하므로 **RootComponent 트리에 `SetupAttachment`로 붙은 컴포넌트는 함께 정리됩니다.** 액터가 Root 트리 밖에서 들고 있는 포인터(예: 입력 바인딩 대상 자기 자신)는 여전히 대상이 아님 |
| `FPStaticMeshComponent` | `StaticMesh`(컴포넌트마다 새로 생성되는 `FPStaticMesh`), `Material` | 비어 있음 |
| `FPStaticMesh` | `Material`. 생성자에서 만든 `FPMaterial`이 곧바로 `SetMaterial()`로 덮어써져 즉시 누수 | 없음 |
| `FPMaterial` | `VBLayout`(InputLayout). `SetVertexShader()`를 호출하면 이전 레이아웃도 해제되지 않음 | 없음 |
| `FPGizmoComponent` | `Material`, 직접 만든 VertexBuffer | 렌더 목록 해제만 수행 |
| `FPDirectionalLightComponent` | `FPCascadeShadowRenderProxyList` 등록(`CascadeShadowRenderItem`)과 Cascade Shadow Map(`CascadeShadowMap_N` DepthStencilArray) | 비어 있음 — 등록 해제도 하지 않아, Light가 삭제되면 목록에 해제된 멤버를 가리키는 포인터가 남음 |
| `FPAssetManager` | `void*`로 보관하는 VertexBuffer(스트림 5종: Position · Normal · Color · UV · Tangent) · IndexBuffer, Shader 객체, Shader 바이트코드, 텍스처 SRV와 `new`로 만든 `D3D11_TEXTURE2D_DESC`(`FPTextureData`) | `= default` |
| `RenderingDevice` | 상수 버퍼 28개(VS 14 · PS 14)(SamplerState · RasterizerState는 이제 `FPAssetManager`가 JSON 에셋으로 만들어 소유 — SamplerState도 해제하는 코드 없음), 열거한 `IDXGIAdapter1`, `IDXGIAdapter4` | 없음 |
| `ForestPearlEngine` | `Renderer` | `Finalize()`만 호출 |
| `FPWorld::CreateClassInstnce<T>` | `dynamic_cast`가 실패한 객체 (`release()` 후 버려짐) | — |
| 게임 코드 (`UI` 등) | 직접 `new`한 `FPTextComponent` | 없음 |

### 2. 잘못 해제하는 곳

| 위치 | 문제 |
|---|---|
| `RenderingDevice::DeviceFinalize()` | `RenderTargetView`, `SwapChain`, `DeviceContext`, `Device`는 `ComPtr`인데 `->Release()`로 직접 해제함. 종료 시 싱글톤이 소멸하면서 `ComPtr`이 한 번 더 Release → **이중 해제** |
| ~~`FPWorld::UnLoadData()`~~ | ~~액터를 `delete`한 뒤 `GameActorList`를 비우지 않음~~ → **해결됨.** `delete` 반복문 다음에 `GameActorList.clear()`를 추가해, 다시 호출되거나 `Tick()`이 돌아도 해제된 포인터를 다시 건드리지 않습니다 |
| ~~`FPGameInstance::UnLoadData()` + `Finalize()`~~ | ~~`Finalize()`가 내부에서 `UnLoadData()`를 다시 호출하므로 둘 다 호출하면 같은 액터를 두 번 `delete`~~ → **사실상 해결됨.** 위 `GameActorList.clear()` 덕분에 `UnLoadData()`를 두 번 불러도(또는 `Finalize()` 뒤에 다시 불러도) 두 번째 호출은 빈 목록을 순회할 뿐이라 이중 `delete`가 일어나지 않습니다 |
| ~~`FPActor::SetRootComponent()`~~ | ~~기본 루트를 `delete`함. 이미 자식이 붙어 있거나 다른 컴포넌트에 Attach된 뒤라면 상대 쪽 포인터가 Dangling~~ → **해결됨.** `RootComponent == Component`(이미 같은 컴포넌트)면 바로 `return`하고, 새 Root가 **기존 기본 Root의 하위(자식)로 이미 Attach돼 있었다면** 지우기 전에 먼저 `DetachFromComponent()`로 떼어내 함께 `delete`되지 않게 합니다 |
| `FPStaticMeshComponent::SetStaticMesh()` | 이전 `FPStaticMesh`를 해제하지 않음 (렌더 항목은 이제 `RegistMeshRenderList()`가 먼저 해제하므로 두 메시가 함께 그려지지는 않음) |

### 3. 소멸자를 구현하기 전에 먼저 고쳐야 하는 구조

소멸자를 채우기만 해서는 해결되지 않는 부분입니다.

**~~렌더 목록이 내준 포인터가 무효화됨~~ → 해결됨**
모든 `FP…RenderProxyList`가 `std::vector<std::unique_ptr<…Proxy>>`(지금은 `FPRenderProxyPool`로 한 번 더 감싸짐 — [RenderList 재사용](#renderlist-재사용-zero-allocation-패턴))로 바뀌어, 등록 · 해제로 벡터가 재할당되거나 당겨져도 컴포넌트가 받은 포인터는 그대로 유효합니다. 소멸자의 `UnregistRenderList`도 `unique_ptr::get()`과 주소를 비교하므로 다른 컴포넌트의 항목을 지우지 않습니다. 남은 문제는 아래 "렌더 항목이 컴포넌트 · 액터 멤버의 주소를 참조함"(Proxy가 가리키는 대상의 수명)입니다.

**~~`FPSceneComponent`에 소멸자가 없음~~ → 해결됨**
소멸자가 ① `ParentComponent`가 있으면 그 `ChildComponent` 목록에서 **자기 자신을 먼저 뺀 뒤**(Transform은 다시 계산하지 않음 — `DetachFromComponent()`와 다름), ② 남은 `ChildComponent`를 (순회 중 목록이 바뀌지 않도록 통째로 `swap`해 복사본으로 꺼낸 뒤) 재귀적으로 `delete`하고, ③ 그 자식이 **다른 Actor의 RootComponent**(예: 배에 붙은 모델처럼 Attach된 쪽과 소유자가 다른 경우)였다면 `ChildOwner->ClearRootComponent(Child)`로 그 Actor의 참조도 비웁니다. 트리 중간의 컴포넌트 하나만 바로 지우고 싶으면 이제 **`DestroyComponent()`**(Owner가 있으면 `ClearRootComponent` 호출 후 `delete this` — 부모 목록 정리와 하위 트리 정리는 소멸자가 그대로 맡음)를 쓰면 됩니다.

**렌더 항목이 컴포넌트 · 액터 멤버의 주소를 참조함**
`RenderProxy`, `CameraProxy`, `UIContextProxy`은 값이 아니라 주소를 담습니다.
특히 `FPTextComponent`의 `active`는 **액터 멤버 `bool`의 주소**라서, 액터만 삭제되고 텍스트 컴포넌트가 남으면 렌더러가 해제된 메모리를 읽습니다.

**입력 바인딩을 해제할 수단이 없음**
`FBindInfo::BindObj`와 바인딩 람다는 객체의 원시 포인터를 보관하고, 바인딩을 제거하는 API가 없습니다.
`FPPawn`은 소멸할 때 `UnPossess`하지 않으므로 Controller와 `FPInputComponent`의 `PossessedPawn`이 Dangling으로 남습니다.

### 4. 현재 버전에서 지켜야 할 사용 규칙

| 규칙 | 이유 |
|---|---|
| 액터를 런타임에 직접 `delete`하지 않고 **`FPWorld::DestroyActor(Actor)`를 쓴다**. 숨길 때는 `SetActive(false)` | `DestroyActor`는 `GameActorList` 제거 + `delete`를 한 번에 안전하게 처리하며, `Tick()` 도중이면 그 프레임이 끝날 때까지 `delete`를 미룸(1번 항목 참고) |
| 트리 중간의 컴포넌트 하나만 지울 때는 **`FPSceneComponent::DestroyComponent()`를 쓴다**(신규). 그냥 `delete`해도 이제 소멸자가 부모 목록 정리·하위 트리 정리를 다 하므로 더 이상 위험하지는 않지만, `DestroyComponent()`가 Owner의 RootComponent 참조도 함께 비워 줌 | `FPDecalComponent::RequestDestroy()`처럼 LifeTime · RenderList 해제까지 겸해야 하면 자신만의 버전을 만들어도 됨(3번) |
| 레벨은 `OpenLevel`로 다시 열어도 된다(이전엔 누수 때문에 한 번만 열도록 권고했음) | `OpenLevel`이 이제 `World.reset()` 전에 `UnLoadData()`를 호출해 이전 레벨 액터를 정리함 |
| `FPGameInstance::UnLoadData()`를 직접 호출해도 이제 안전하다(참고) | `GameActorList.clear()`가 추가돼 `Finalize()`와 함께 호출해도 이중 `delete`가 일어나지 않음(2번 항목 참고). 다만 꼭 직접 호출해야 할 상황이 아니면 피하는 편이 명확함 |
| `GetActorOfClass` 계열은 `BeginPlay()`에서 한 번 호출해 멤버에 보관하는 편이 좋다 | 호출마다 월드의 액터 목록 전체를 순회합니다 (임시 인스턴스를 만들지 않으므로 이전의 누수는 없어졌습니다) |
| `SetRootComponent()`는 `Initialize()`에서 다른 컴포넌트를 붙이기 전에 가장 먼저 호출한다 | 기본 루트가 `delete`됨 |
| `SetMaterial()`은 메시 컴포넌트를 만든 직후에 호출하는 편이 안전하다 | 렌더 목록 포인터 무효화는 `unique_ptr` 보관으로 해결됐지만, 이전 Material은 여전히 해제되지 않음 |
| `SetStaticMesh()` · `SetVertexShader()`를 반복 호출하지 않는다 | 이전 리소스가 해제되지 않음 |

---

## 🙏 Credits

| 항목 | 출처 |
|---|---|
| [DirectXTK](https://github.com/microsoft/DirectXTK) | Microsoft — SpriteBatch / SpriteFont |
| [ufbx](https://github.com/ufbx/ufbx) | FBX 로더 |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON 파서 |
| [FMOD](https://www.fmod.com/) | Firelight Technologies — FMOD Core API (소리 재생) |
| `FPGameTimer` | Frank Luna, *GameTimer* (2011) 기반 |
| Toon Link 모델 | © Nintendo / Sora — The VG Resource (ripped by Mystie). 학습·데모 용도 |

<div align="center">

**ForestPearlEngine** · [teamHUI](https://github.com/teamHUI/ForestPearlEngine)

</div>

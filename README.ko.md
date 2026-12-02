# RasterRay Engine

[English](README.md) | [한국어](README.ko.md)

**래스터라이제이션, 재귀적 레이 트레이싱, 포톤 매핑 및 시네마틱 애니메이션을 지원하는 CPU 기반 3D 소프트웨어 렌더링 엔진**

![C++](https://img.shields.io/badge/C%2B%2B-11-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![SDL2](https://img.shields.io/badge/SDL2-Graphics-1D3557?style=flat-square)
![GLM](https://img.shields.io/badge/GLM-Mathematics-orange?style=flat-square)
![CMake](https://img.shields.io/badge/CMake-Build-064F8C?style=flat-square&logo=cmake&logoColor=white)
![FFmpeg](https://img.shields.io/badge/FFmpeg-Video-007808?style=flat-square&logo=ffmpeg&logoColor=white)
![Platform](https://img.shields.io/badge/Tested%20on-macOS-lightgrey?style=flat-square)
![Status](https://img.shields.io/badge/Status-Completed-success?style=flat-square)

<p>
  <img src="./docs/images/demo.gif" alt="RasterRay Engine Cinematic Preview" width="640">
</p>

*금속 반사, 유리 굴절, 동적 카우스틱 및 텍스처 매핑을 결합한 최종 렌더링 장면*

<a id="cinematic-demo"></a>

<details>
<summary><strong>시네마틱 영상 재생</strong> · <code>35초</code></summary>
<br>

https://github.com/user-attachments/assets/baf4ad7f-06f3-473f-84ea-5139766403a0

</details>

*640 × 480 · 30 FPS · 총 1,050프레임*

---

## 프로젝트 개요

RasterRay Engine은 영국 브리스톨 대학교(University of Bristol)의 Computer Graphics 교과목을 기반으로 개발한 C++ 소프트웨어 렌더링 엔진입니다.

와이어프레임(Wireframe), 래스터라이제이션(Rasterisation), 재귀적 레이 트레이싱(Recursive Ray Tracing)의 세 가지 렌더링 파이프라인을 하나의 애플리케이션으로 통합했습니다.

OpenGL이나 Vulkan과 같은 하드웨어 가속 그래픽 API에 핵심 렌더링 연산을 위임하지 않고, CPU에서 직접 렌더링 알고리즘을 수행합니다. SDL2는 윈도우 관리와 이미지 출력에 활용합니다.

컴퓨터 그래픽스 알고리즘, 공간 자료구조, 광학 시뮬레이션, 병렬 처리 및 시네마틱 애니메이션 구현을 중심으로 진행한 프로젝트입니다.

---

## 렌더링 갤러리

| 래스터라이제이션 | 퐁 셰이딩 |
| :---: | :---: |
| ![Rasterisation](./docs/images/rasterisation.png) | ![Phong Shading](./docs/images/phong.png) |
| 깊이 버퍼 기반 삼각형 렌더링 | 픽셀 단위 조명 연산 |

| 금속 재질 | 동적 카우스틱 |
| :---: | :---: |
| ![Metallic Materials](./docs/images/metals.png) | ![Caustics](./docs/images/caustics.png) |
| 재질별 반사 특성 및 표면 거칠기 | 포톤 기반 굴절광 시뮬레이션 |

| 피사계 심도 | 최종 시네마틱 장면 |
| :---: | :---: |
| ![Depth of Field](./docs/images/depth-of-field.png) | ![Final Scene](./docs/images/finale.png) |
| 유한 조리개 기반 카메라 시뮬레이션 | 복합 렌더링 효과 |

모든 이미지는 최종 렌더링 영상에서 직접 추출했습니다.

---

## 주요 기능

| 분류 | 구현 기능 |
|---|---|
| 렌더링 | Wireframe, Rasterisation, Recursive Ray Tracing |
| 기하 처리 | OBJ/MTL 로딩, 원근 투영, 깊이 버퍼 |
| 조명 | Ambient, Diffuse, Specular, Proximity, Three-Point Lighting |
| 셰이딩 | Flat, Gouraud, Phong Shading |
| 그림자 | Hard Shadow, Soft Shadow |
| 재질 | 확산 표면, 거울, 유리, 금속 |
| 매핑 | 원근 보정 텍스처, 환경 매핑, 포톤 매핑 |
| 광학 효과 | 반사, 굴절, 동적 카우스틱, 간접 조명 |
| 카메라 | 위치 및 방향 제어, Orbit, LookAt, 피사계 심도 |
| 최적화 | BVH 가속 구조, 동적 Refitting, 멀티스레딩 |
| 애니메이션 | 카메라 이동, 객체 변환, 렌더링 모드 전환 |
| 진단 도구 | 포톤 밀도 및 카우스틱 복사휘도 시각화 |

---

## 시스템 아키텍처

```mermaid
flowchart TD
    A[MainApplication] --> B[Scene and Animation]
    A --> C[Camera and Input]
    A --> D[Renderer Interface]

    B --> E[OBJ and MTL Loader]

    D --> F[WireframeRenderer]
    D --> G[RasterisationRenderer]
    D --> H[RayTracingRenderer]

    G --> I[Depth Buffer and Textures]

    H --> J[BVH Acceleration]
    H --> K[Lighting and Optical Materials]
    H --> L[Photon Mapping]
    H --> M[Depth of Field]

    F --> N[DrawingWindow]
    G --> N
    H --> N

    N --> O[Interactive Display]
    N --> P[PPM Frame Export]
    P --> Q[FFmpeg]
    Q --> R[MP4 Animation]
```

| 컴포넌트 | 역할 |
|---|---|
| `MainApplication` | 장면 구성, 카메라 제어, 애니메이션 및 오프라인 렌더링 |
| `Renderer` | 렌더러 공통 인터페이스 |
| `WireframeRenderer` | 기하 투영 및 삼각형 외곽선 렌더링 |
| `RasterisationRenderer` | 삼각형 렌더링, 깊이 버퍼 및 텍스처 매핑 |
| `RayTracingRenderer` | 광선 교차 판정, 조명, 광학 효과 및 포톤 매핑 |
| `OBJLoader` | 외부 기하 모델 및 재질 정보 로딩 |
| `TextureSampling` | 텍스처 좌표 처리 및 이미지 샘플링 |

---

## 핵심 기술 구현

### 래스터라이제이션

월드 좌표계의 기하 데이터를 카메라 좌표계로 변환한 후 이미지 평면에 투영합니다.

깊이 버퍼(Depth Buffer)를 사용해 삼각형 사이의 가려짐을 처리하며, 원근 보정 텍스처 보간(Perspective-Correct Interpolation)을 통해 깊이 차이로 발생하는 텍스처 왜곡을 줄입니다.

### 재귀적 레이 트레이싱

카메라에서 이미지 평면을 향하는 광선을 생성하고 장면 내 기하 객체와의 교차 여부를 계산합니다.

교차 지점의 재질과 조명 정보를 바탕으로 그림자, 반사, 굴절 및 금속 표면의 거칠기를 표현하기 위한 추가 광선을 생성합니다.

재귀 깊이를 제한해 광선 추적에 필요한 연산 비용을 관리합니다.

### BVH 가속 구조

Bounding Volume Hierarchy(BVH)는 광선과 삼각형 사이의 교차 판정을 가속하기 위한 계층적 공간 자료구조입니다.

광선과 교차할 가능성이 없는 공간 영역을 탐색 과정에서 제외해 불필요한 교차 연산을 줄입니다.

동적 객체의 경우 BVH Refitting을 적용해 전체 계층 구조를 재구축하지 않고 경계 볼륨을 갱신합니다.

### 포톤 매핑 및 동적 카우스틱

포톤 매핑(Photon Mapping)은 광원에서 방출된 포톤의 이동과 표면 상호작용을 추적해 집중광 및 간접 조명을 근사하는 기법입니다.

```mermaid
flowchart LR
    A[Light Source] --> B[Photon Emission]
    B --> C[Refractive Geometry]
    C --> D[Photon Deposition]
    D --> E[Spatial Hash]
    E --> F[Photon Gathering]
    F --> G[Radiance Estimation]
```

| 항목 | 설정 |
|---|---:|
| 카우스틱 포톤 | 96,000개 |
| 간접 조명 포톤 | 12,000개 |
| 전체 포톤 방출 설정 | 108,000개 |
| 공간 인덱싱 | Spatial Hash |
| 포톤 수집 | 커널 가중치 기반 추정 |

카우스틱과 간접 조명을 위한 포톤 맵을 별도로 관리합니다.

Spatial Hash를 사용해 주변 포톤 탐색을 가속하고, 커널 가중치를 기반으로 표면의 조명 기여도를 추정합니다.

객체와 조명의 변화에 따라 포톤 맵을 갱신해 동적인 카우스틱 패턴을 표현합니다.

### 광학 재질 및 피사계 심도

거울과 유리 재질은 재귀적인 반사 및 굴절 광선을 통해 표현합니다.

금속 표면은 반사 광선의 방향에 변화를 주어 표면 거칠기를 근사하며, 환경 매핑을 통해 주변 환경의 반사 정보를 추가합니다.

피사계 심도(Depth of Field)는 이미지에 블러 필터를 적용하는 대신 가상 카메라 조리개 내부의 여러 위치에서 광선을 샘플링하는 방식으로 구현합니다.

---

## 성능 최적화

| 최적화 기법 | 적용 목적 |
|---|---|
| BVH Acceleration | 불필요한 광선-삼각형 교차 연산 감소 |
| Dynamic BVH Refitting | 동적 객체의 공간 경계 갱신 |
| Spatial Photon Hashing | 주변 포톤 탐색 가속 |
| Multithreaded Rendering | CPU 스레드 간 픽셀 연산 분산 |
| Bounded Recursion | 재귀적 광선 추적 비용 제한 |
| Effect-Dependent Sampling | 렌더링 품질과 연산 비용의 균형 |
| Frame-Range Rendering | 필요한 애니메이션 구간만 재렌더링 |

고급 광학 효과에서는 실시간 처리 속도보다 렌더링 품질을 우선했습니다.

정량적인 성능 벤치마킹은 향후 개선 과제로 남아 있습니다.

---

## 기술적 문제 해결

### 동적 객체와 가속 구조

객체가 이동하면 기존 공간 경계 정보가 유효하지 않게 됩니다.

BVH Refitting을 통해 전체 계층 구조를 유지하면서 경계 볼륨을 갱신하도록 구성했습니다.

### 카우스틱 가시성 개선

개발 과정에서 포톤이 굴절 객체를 통과하고 표면에 정상적으로 저장되더라도 실제 렌더링 결과에서는 카우스틱이 충분히 드러나지 않는 문제가 발생했습니다.

포톤 밀도 및 복사휘도 진단 모드를 활용해 포톤 저장 위치, 공간 인덱싱 및 수집 과정을 분석했습니다.

이후 광원 위치, 굴절 객체 배치 및 카메라 구도를 조정해 카우스틱의 가시성을 개선했습니다.

### 렌더링 연산 비용

재귀적 광선 추적과 다중 샘플링은 높은 연산 비용을 요구합니다.

공간 가속 구조, 멀티스레딩, 재귀 깊이 제한 및 효과별 샘플링 설정을 조합해 연산 비용을 관리했습니다.

### 재현 가능한 애니메이션

오프라인 애니메이션의 시간은 실제 렌더링 소요 시간이 아닌 프레임 인덱스를 기준으로 계산합니다.

이를 통해 프레임마다 렌더링 시간이 달라도 최종 영상의 재생 속도를 일정하게 유지할 수 있습니다.

---

## 시네마틱 애니메이션

기본적인 렌더링 기법부터 고급 광학 효과까지 단계적으로 보여주는 시네마틱 영상을 제작했습니다.

자동 카메라 이동, 모델 회전, 금속 구체의 순차적 등장, 유리 객체 이동, 동적 조명, 피사계 심도 및 텍스처 로고 애니메이션을 결합했습니다.

| 항목 | 사양 |
|---|---|
| 영상 길이 | 35초 |
| 해상도 | 640 × 480 |
| 프레임 레이트 | 30 FPS |
| 전체 프레임 | 1,050개 |
| 비디오 코덱 | H.264 |
| 파일 형식 | MP4 |
| 제작 방식 | 오프라인 소프트웨어 렌더링 |

화면 녹화 방식이 아닌 렌더링 엔진에서 직접 생성한 이미지 프레임을 FFmpeg로 인코딩했습니다.

**[최종 애니메이션 보기](#cinematic-demo)** · [MP4 원본 파일](./RasterRay.mp4)

---

## 기술 스택

| 기술 | 활용 목적 |
|---|---|
| C++11 | 렌더링 알고리즘 및 애플리케이션 로직 |
| SDL2 | 윈도우 관리 및 이미지 출력 |
| GLM 0.9.7.2 | 벡터 및 행렬 연산 |
| SDW | 그래픽스 지원 유틸리티 |
| C++ Standard Library | 자료구조 및 멀티스레딩 |
| Make / CMake | 빌드 자동화 |
| FFmpeg | 영상 인코딩 및 이미지 추출 |
| Git | 버전 관리 |

---

## 설치 및 실행

### 요구 사항

- C++11 호환 컴파일러
- Clang
- SDL2 개발 라이브러리
- GNU Make 또는 CMake
- FFmpeg (영상 생성 시 필요)

GLM과 SDW는 저장소에 포함되어 있습니다.

### macOS

```bash
brew install sdl2 cmake ffmpeg
```

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install clang make cmake libsdl2-dev ffmpeg
```

Linux 환경의 호환성은 별도로 검증되지 않았습니다.

### 빌드 및 실행

프로젝트 루트 디렉터리에서 실행합니다.

```bash
make
```

Makefile은 컴파일 완료 후 애플리케이션을 자동 실행합니다.

이미 빌드된 프로그램을 실행하려면 다음 명령어를 사용합니다.

```bash
./build/MainApplication
```

### CMake 빌드

```bash
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake
./build-cmake/RenderProject
```

모델과 텍스처의 상대 경로를 정상적으로 참조할 수 있도록 프로젝트 루트에서 실행해야 합니다.

---

## 키보드 조작

| 키 | 기능 |
|---|---|
| `1` | 와이어프레임 |
| `2` | 래스터라이제이션 |
| `3` | 레이 트레이싱 — Flat Shading |
| `4` | 레이 트레이싱 — Gouraud Shading |
| `5` | 레이 트레이싱 — Phong Shading |
| `S` | 하드 섀도우 및 소프트 섀도우 전환 |
| `R` | 거울 반사 활성화 및 비활성화 |
| `G` | 유리 재질 및 카우스틱 전환 |
| `M` | 금속 재질 전환 |
| `E` | 환경 매핑 전환 |
| `F` | 피사계 심도 전환 |
| 방향키 | 카메라 위치 이동 |
| `=` / `-` | 카메라 전진 및 후진 |
| `A` / `D` | 카메라 좌우 회전 |
| `W` / `Shift + S` | 카메라 상하 회전 |
| `,` / `.` | 카메라 공전 |
| `L` | LookAt 모드 전환 |
| `Space` | 애니메이션 정지 및 재개 |
| `Tab` | 프레임 저장 전환 |
| `Enter` | 전체 화면 전환 |
| `Esc` | 프로그램 종료 |

고급 광학 효과는 레이 트레이싱 모드에서 사용할 수 있습니다.

---

## 오프라인 렌더링

### 프리뷰 생성

```bash
mkdir -p output/preview
./build/MainApplication --preview-video
```

특정 구간만 프리뷰로 생성할 수 있습니다.

```bash
./build/MainApplication --preview-video 22 25
```

### 전체 영상 렌더링

```bash
mkdir -p output/frames output/video
unset RASTERRAY_CAUSTICS_DEBUG
./build/MainApplication --render-video
```

macOS에서 렌더링 중 시스템 절전을 방지하려면 다음 명령어를 사용합니다.

```bash
caffeinate -i ./build/MainApplication --render-video
```

특정 프레임 구간만 렌더링할 수도 있습니다.

```bash
./build/MainApplication --render-video 660 750
```

### 영상 인코딩

```bash
ffmpeg -y \
    -framerate 30 \
    -start_number 0 \
    -i output/frames/%06d.ppm \
    -frames:v 1050 \
    -c:v libx264 \
    -preset slow \
    -crf 18 \
    -pix_fmt yuv420p \
    -movflags +faststart \
    output/video/RasterRay.mp4
```

---

## 진단 도구

표면에 저장된 포톤의 공간적 밀도를 시각화합니다.

```bash
RASTERRAY_CAUSTICS_DEBUG=density \
./build/MainApplication --preview-video 22 25
```

카우스틱 조명 기여도를 시각화합니다.

```bash
RASTERRAY_CAUSTICS_DEBUG=radiance \
./build/MainApplication --preview-video 22 25
```

포톤 방출, 굴절 객체 통과, 표면 저장, 공간 분포 및 포톤 수집 관련 통계도 출력합니다.

---

## 프로젝트 구조

```text
.
├── README.md
├── README.ko.md
├── CMakeLists.txt
├── Makefile
├── RasterRay.mp4
├── assets/
│   └── studio.ppm
├── bunny/
├── sphere/
├── hackspace/
├── docs/
│   └── images/
├── libs/
│   ├── glm-0.9.7.2/
│   └── sdw/
└── src/
    ├── MainApplication.cpp
    ├── Renderer.cpp
    ├── Renderer.h
    ├── WireframeRenderer.cpp
    ├── WireframeRenderer.h
    ├── RasterisationRenderer.cpp
    ├── RasterisationRenderer.h
    ├── RayTracingRenderer.cpp
    ├── RayTracingRenderer.h
    ├── OBJLoader.cpp
    ├── OBJLoader.h
    ├── TextureSampling.h
    └── ...
```

컴파일된 바이너리, 중간 렌더링 프레임 및 진단 로그는 저장소에서 제외합니다.

---

## 검증 및 향후 개선 방향

macOS 환경에서 인터랙티브 렌더링, 개별 효과 프리뷰, 포톤 진단 및 전체 애니메이션 렌더링을 수행했습니다.

최종 영상은 640 × 480 해상도, 30 FPS, 총 1,050프레임, 35초 길이로 생성됐음을 확인했습니다.

향후 개선 방향은 다음과 같습니다.

- 물리 기반 재질 모델(PBR)
- 몬테카를로 패스 트레이싱
- 중요도 샘플링 및 노이즈 제거
- SAH 기반 BVH 구축
- HDR 환경 매핑
- GPU 가속 렌더링
- 자동 이미지 회귀 테스트
- 정량적 성능 벤치마킹
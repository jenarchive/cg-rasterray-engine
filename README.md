# RasterRay Engine

[English](README.md) | [한국어](README.ko.md)

**A CPU-based 3D software rendering engine featuring rasterisation, recursive ray tracing, photon mapping and cinematic animation.**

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

*Final cinematic composition featuring reflective metals, refractive glass, dynamic caustics and textured geometry.*

<a id="cinematic-demo"></a>

<details>
<summary><strong>CINEMATIC DEMO</strong> · <code>35s</code></summary>
<br>

https://github.com/user-attachments/assets/baf4ad7f-06f3-473f-84ea-5139766403a0

</details>

*640 × 480 · 30 FPS · 1,050 rendered frames*

---

## Overview

RasterRay Engine is a C++ software renderer developed as part of the Computer Graphics coursework at the University of Bristol.

The engine integrates wireframe rendering, depth-buffered rasterisation and recursive ray tracing within a unified application.

Core rendering calculations are performed on the CPU rather than delegated to hardware-accelerated graphics APIs such as OpenGL or Vulkan. SDL2 is used for window management and image presentation.

The project explores computer graphics algorithms, spatial data structures, optical simulation, parallel processing and cinematic animation.

---

## Rendering Gallery

| Rasterisation | Phong Shading |
| :---: | :---: |
| ![Rasterisation](./docs/images/rasterisation.png) | ![Phong Shading](./docs/images/phong.png) |
| Depth-buffered triangle rendering | Per-pixel surface lighting |

| Metallic Materials | Dynamic Caustics |
| :---: | :---: |
| ![Metallic Materials](./docs/images/metals.png) | ![Caustics](./docs/images/caustics.png) |
| Material-dependent reflections | Photon-based refractive illumination |

| Depth of Field | Cinematic Finale |
| :---: | :---: |
| ![Depth of Field](./docs/images/depth-of-field.png) | ![Final Scene](./docs/images/finale.png) |
| Finite-aperture camera simulation | Combined rendering effects |

All images are extracted directly from the final rendered animation.

---

## Key Features

| Category | Implemented Features |
|---|---|
| Rendering | Wireframe, rasterisation, recursive ray tracing |
| Geometry | OBJ/MTL loading, perspective projection, depth buffering |
| Lighting | Ambient, diffuse, specular, proximity and three-point lighting |
| Shading | Flat, Gouraud and Phong shading |
| Shadows | Hard and soft shadows |
| Materials | Diffuse, mirror, glass and rough metallic surfaces |
| Mapping | Perspective-correct textures, environment maps and photon maps |
| Optical Effects | Reflection, refraction, dynamic caustics and indirect illumination |
| Camera | Interactive navigation, orbit, LookAt and depth of field |
| Optimisation | BVH acceleration, dynamic refitting and multithreading |
| Animation | Camera choreography, object transformations and rendering-mode transitions |
| Diagnostics | Photon density and caustic radiance visualisation |

---

## System Architecture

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

| Component | Responsibility |
|---|---|
| `MainApplication` | Scene construction, camera controls, animation and offline rendering |
| `Renderer` | Common rendering interface |
| `WireframeRenderer` | Geometry projection and edge rendering |
| `RasterisationRenderer` | Triangle rendering, depth buffering and texture mapping |
| `RayTracingRenderer` | Ray intersections, lighting, optical effects and photon mapping |
| `OBJLoader` | Geometry and material loading |
| `TextureSampling` | Texture coordinate processing and image sampling |

---

## Technical Implementation

### Rasterisation

World-space geometry is transformed into camera space and projected onto the image plane.

A depth buffer resolves occlusion between overlapping triangles, while perspective-correct texture interpolation reduces texture distortion across surfaces with varying depth.

### Recursive Ray Tracing

Primary rays are generated from the camera and tested against scene geometry.

Surface intersections determine material properties and lighting contributions. Secondary rays simulate shadows, reflections, refraction and rough metallic surfaces.

Recursion depth is bounded to control computational cost.

### Bounding Volume Hierarchy

A Bounding Volume Hierarchy (BVH) accelerates ray–triangle intersection queries by rejecting spatial regions that cannot intersect a ray.

Dynamic BVH refitting updates bounding volumes when objects move, preserving the existing hierarchy instead of rebuilding it after every transformation.

### Photon Mapping and Dynamic Caustics

Photon mapping approximates concentrated and indirect illumination through photon emission, transport, deposition and local radiance estimation.

```mermaid
flowchart LR
    A[Light Source] --> B[Photon Emission]
    B --> C[Refractive Geometry]
    C --> D[Photon Deposition]
    D --> E[Spatial Hash]
    E --> F[Photon Gathering]
    F --> G[Radiance Estimation]
```

| Parameter | Configuration |
|---|---:|
| Caustic photons | 96,000 |
| Indirect photons | 12,000 |
| Combined emission budget | 108,000 |
| Spatial indexing | Spatial hash |
| Gathering | Kernel-weighted estimation |

Separate photon maps are maintained for caustic and indirect illumination.

Photon maps are updated in response to relevant scene changes, allowing caustic patterns to respond to animated geometry and lighting.

### Optical Materials and Depth of Field

Mirror and glass materials use recursive reflection and refraction rays.

Metallic materials incorporate directional perturbations to approximate surface roughness, while environment mapping provides additional reflected detail.

Depth of field is simulated by sampling multiple positions across a virtual lens aperture rather than applying an image-space blur filter.

---

## Performance Optimisation

| Technique | Purpose |
|---|---|
| BVH Acceleration | Reduces unnecessary intersection tests |
| Dynamic BVH Refitting | Updates spatial bounds for animated geometry |
| Spatial Photon Hashing | Accelerates photon neighbourhood queries |
| Multithreaded Rendering | Distributes pixel computations across CPU threads |
| Bounded Recursion | Controls recursive ray tracing costs |
| Effect-Dependent Sampling | Balances rendering quality and computational cost |
| Frame-Range Rendering | Allows selected animation segments to be regenerated |

Advanced optical effects prioritise visual quality over real-time performance.

Formal performance benchmarking remains an area for future work.

---

## Engineering Challenges

### Dynamic Geometry

Animated objects invalidate existing spatial bounds.

BVH refitting addresses this by updating bounding volumes while preserving the acceleration hierarchy.

### Caustic Visibility

During development, successful photon transport did not always produce visible caustics.

Photon density and radiance diagnostics were used to investigate deposition, spatial indexing and gathering behaviour. Light placement, refractive geometry and camera framing were subsequently refined to improve visibility.

### Rendering Cost

Recursive optical effects and distributed sampling introduce significant computational overhead.

Spatial acceleration, multithreading and configurable sampling budgets are used to manage this cost.

### Reproducible Animation

Offline animation timing is derived from frame indices rather than elapsed rendering time, ensuring consistent playback regardless of individual frame rendering times.

---

## Cinematic Animation

The final animation progresses from fundamental rendering techniques to advanced optical effects.

It combines automated camera movement, model rotation, sequential metallic sphere animation, moving refractive geometry, dynamic lighting, depth of field and a textured logo reveal.

| Specification | Value |
|---|---|
| Duration | 35 seconds |
| Resolution | 640 × 480 |
| Frame rate | 30 FPS |
| Total frames | 1,050 |
| Video codec | H.264 |
| Container | MP4 |
| Generation method | Offline software rendering |

Every frame is generated directly by the renderer and encoded using FFmpeg. No screen capture is used.

**[Watch the Complete Animation](#cinematic-demo)** · [MP4 Source File](./RasterRay.mp4)

---

## Technology Stack

| Technology | Purpose |
|---|---|
| C++11 | Rendering algorithms and application logic |
| SDL2 | Window management and image presentation |
| GLM 0.9.7.2 | Vector and matrix mathematics |
| SDW | Supporting graphics utilities |
| C++ Standard Library | Data structures and multithreading |
| Make / CMake | Build automation |
| FFmpeg | Video encoding and frame extraction |
| Git | Version control |

---

## Getting Started

### Prerequisites

- C++11-compatible compiler
- Clang
- SDL2 development libraries
- GNU Make or CMake
- FFmpeg for optional video generation

GLM and SDW are included in the repository.

### macOS

```bash
brew install sdl2 cmake ffmpeg
```

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install clang make cmake libsdl2-dev ffmpeg
```

Linux compatibility has not been independently verified.

### Build and Run

From the repository root:

```bash
make
```

The Makefile builds and launches the application.

To launch an existing build:

```bash
./build/MainApplication
```

### Alternative CMake Build

```bash
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake
./build-cmake/RenderProject
```

Run the executable from the repository root to ensure that relative asset paths resolve correctly.

---

## Keyboard Controls

| Key | Function |
|---|---|
| `1` | Wireframe |
| `2` | Rasterisation |
| `3` | Ray tracing — Flat shading |
| `4` | Ray tracing — Gouraud shading |
| `5` | Ray tracing — Phong shading |
| `S` | Toggle hard and soft shadows |
| `R` | Toggle mirror reflections |
| `G` | Toggle glass materials and caustics |
| `M` | Toggle metallic materials |
| `E` | Toggle environment mapping |
| `F` | Toggle depth of field |
| Arrow Keys | Translate camera |
| `=` / `-` | Move camera forwards or backwards |
| `A` / `D` | Adjust camera yaw |
| `W` / `Shift + S` | Adjust camera pitch |
| `,` / `.` | Orbit camera |
| `L` | Toggle LookAt |
| `Space` | Pause or resume animation |
| `Tab` | Toggle frame saving |
| `Enter` | Toggle fullscreen |
| `Esc` | Exit application |

Advanced optical effects are available in ray tracing modes.

---

## Offline Rendering

### Preview

```bash
mkdir -p output/preview
./build/MainApplication --preview-video
```

Preview a selected sequence:

```bash
./build/MainApplication --preview-video 22 25
```

### Full Animation

```bash
mkdir -p output/frames output/video
unset RASTERRAY_CAUSTICS_DEBUG
./build/MainApplication --render-video
```

On macOS, prevent system sleep during rendering:

```bash
caffeinate -i ./build/MainApplication --render-video
```

Render a selected frame range:

```bash
./build/MainApplication --render-video 660 750
```

### Video Encoding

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

## Diagnostic Tools

Visualise deposited photon density:

```bash
RASTERRAY_CAUSTICS_DEBUG=density \
./build/MainApplication --preview-video 22 25
```

Visualise estimated caustic radiance:

```bash
RASTERRAY_CAUSTICS_DEBUG=radiance \
./build/MainApplication --preview-video 22 25
```

The renderer reports photon emission, transmission, deposition, spatial distribution and gathering statistics.

---

## Repository Structure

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

Generated binaries, intermediate rendering frames and diagnostic logs are excluded from the repository.

---

## Validation and Future Work

The project was developed and tested locally on macOS using interactive rendering, individual effect previews, photon diagnostics and full animation generation.

The final video was verified to contain 1,050 frames at 640 × 480 resolution and 30 FPS, with a duration of 35 seconds.

Potential extensions include:

- Physically based material models
- Monte Carlo path tracing
- Importance sampling and denoising
- Surface Area Heuristic BVH construction
- HDR environment mapping
- GPU-accelerated rendering
- Automated image regression testing
- Quantitative performance benchmarking
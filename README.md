
# vkTracer

A GPU-based path tracer inspired by *Ray Tracing in One Weekend*, implemented in modern C++ and Vulkan compute shaders.

Ray generation, intersection tests, material scattering, and pixel sampling are performed entirely on the GPU using Vulkan compute shaders. The resulting image is presented through a fullscreen triangle.

![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20MacOS-blue)
![Graphics](https://img.shields.io/badge/API-Vulkan-ac162c)
![License](https://img.shields.io/badge/License-BSD%203--Clause-green)
## Features
- GPU-based path tracing using Vulkan compute shaders
- Tiled rendering using 8×8 workgroups
- Progressive sample accumulation
- Sphere, quad, triangle, and volume intersections
- Lambertian, metallic, and dielectric materials
- Reflection and refraction
- Bounding Volume Hierarchy (BVH)
- Monte Carlo integration
- Multiple Importance Sampling (MIS)
- PDF-based importance sampling
- Light sampling and mixture PDFs
- Anti-aliasing
- Texture mapping
- Gamma correction
- Intel Open Image Denoise (OIDN) integration

## Architecture

vkTracer uses a compute-driven rendering architecture built around Vulkan, separating GPU path tracing, image accumulation, denoising, and final presentation.

### GPU Path Tracing
- Ray generation and pixel sampling are performed in compute shaders.
- BVH-based intersection testing supports spheres, quads, triangles, and volumes.
- Material scattering handles Lambertian, metallic, and dielectric surfaces.
- Monte Carlo integration and importance sampling drive light transport.

### Progressive Accumulation
- Samples are accumulated in a floating-point storage image.
- Tile-based dispatch distributes workloads across 8×8 compute workgroups.
- Progressive accumulation improves image convergence over successive iterations.

### Denoising
- Intel Open Image Denoise (OIDN) provides optional image denoising.
- The accumulated GPU image is transferred for CPU-side denoising.

### Synchronization and Presentation
- Timeline semaphores coordinate compute and graphics workloads.
- Vulkan dynamic rendering handles final image presentation.
- A fullscreen triangle displays the rendered image through the swapchain.

## Tech Stack

| | |
  |-|-|
  | **Graphics API** | Vulkan 1.4 via Vulkan-Hpp|
  | **Shaders** | [Slang](https://shader-slang.com/) → SPIR-V 1.4 |
  | **Windowing** | SDL2 |
  | **Math** | GLM |
| **Denoiser** | Intel Open Image Denoise (OIDN) |
| **Model loading** | tiny_obj_loader|
  | **Texture loading** | stb_image (JPG/PNG, HDR) |
  | **Build system** | CMake 3.23 |
  | **Compiler** | Clang C++23 |

## Screenshots

<img src="assets/screenshot1.png" alt="Cornell box without denoising" width="400">
<img src="assets/screenshot.png" alt="Cornell box with denoising" width="400">

**3000** spp without denoising vs **256** spp with denoising

<img src="assets/screenshot2.png" alt="Suzanne" width="450">

**128** spp with denoising

<img src="assets/screenshot4.png" alt="Utah teapot" width="400">
<img src="assets/screenshot3.png" alt="Utah teapot" width="400">

**16** spp before and after denoising

## License

This project is licensed under the BSD 3-Clause License. See the LICENSE file for details.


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
## Tech Stack
- **C++23** — Core rendering architecture
- **Vulkan 1.4** — GPU compute and image presentation
- **Vulkan-Hpp** — RAII-based Vulkan resource management
- **Slang** — GPU shader programming
- **SDL2** — Window management
- **GLM** — Mathematics and linear algebra
- **Intel Open Image Denoise (OIDN)** — Image denoising
- **CMake** — Build system

## Screenshots

<img src="assets/screenshot1.png" alt="Cornell box without denoising" width="450">

*3000 samples without denoising*

<img src="assets/screenshot.png" alt="Cornell box with denoising" width="450">

*256 samples with denoising*

<img src="assets/screenshot2.png" alt="Suzanne" width="450">

*128 samples with denoising*

<img src="assets/screenshot3.png" alt="Utah teapot" width="450">

*16 samples with denoising*

## License

This project is licensed under the BSD 3-Clause License. See the LICENSE file for details.

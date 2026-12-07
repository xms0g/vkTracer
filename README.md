# vkTracer
A GPU-based path tracer inspired by Ray Tracing in One Weekend, implemented with modern C++ and Vulkan compute shaders.
 
Ray generation, intersection tests, material scattering, and pixel sampling are performed in a Vulkan compute shader, with the resulting image presented through a fullscreen triangle.

![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20MacOS-blue)
![Graphics](https://img.shields.io/badge/API-Vulkan-ac162c)
![License](https://img.shields.io/badge/License-BSD%203--Clause-green)
## Features
- Tiled rendering using 8×8 workgroups
- Sphere, quad, triangle and volume intersection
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
## Screenshots
<img src="assets/screenshot.png" alt="dielectric" width="450" height="auto">

2048 samples, 50 bounce

<img src="assets/screenshot1.png" alt="isotropic" width="450" height="auto">

3000 samples, 50 bounce

<img src="assets/screenshot2.png" alt="suzanne" width="450" height="auto">

1000 samples, 50 bounce

<img src="assets/screenshot3.png" alt="suzanne" width="450" height="auto">

300 samples, 50 bounce
## License
This project is licensed under the BSD 3-Clause License. See the LICENSE file for details.

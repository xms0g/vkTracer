# vkTracer
A GPU-based path tracer inspired by Ray Tracing in One Weekend, implemented with modern C++ and Vulkan compute shaders.
 
Ray generation, intersection tests, material scattering, and pixel sampling are performed in a Vulkan compute shader, with the resulting image presented through a fullscreen triangle.

![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20MacOS-blue)
![Graphics](https://img.shields.io/badge/API-Vulkan-ac162c)
![License](https://img.shields.io/badge/License-BSD%203--Clause-green)

<img src="assets/screenshot.png" alt="image" width="700" height="auto">

## Features
- Tiled rendering using 8×8 workgroups
- Sphere, quad, and volume intersection
- Lambertian, metallic, and dielectric materials
- Reflection and refraction
- Bounding Volume Hierarchy (BVH)
- Monte Carlo path integration
- Multiple Importance Sampling (MIS)
- PDF-based importance sampling
- Light sampling and mixture PDFs
- Anti-aliasing
- Texture mapping
- Gamma correction
## License
This project is licensed under the BSD 3-Clause License. See the LICENSE file for details.

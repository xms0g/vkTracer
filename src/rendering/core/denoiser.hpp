#pragma once
#include <OpenImageDenoise/oidn.hpp>
#include <vector>

class Denoiser {
public:
	Denoiser() = default;
	Denoiser(uint32_t width, uint32_t height);

	std::vector<float> denoise(const std::vector<float>& pixels);

private:
	void checkError();

	uint32_t mWidth{};
	uint32_t mHeight{};

	oidn::DeviceRef mDevice;
	oidn::FilterRef mFilter;

	oidn::BufferRef mInput;
	oidn::BufferRef mOutput;
};
#include "denoiser.hpp"
#include <stdexcept>

Denoiser::Denoiser(const uint32_t width, const uint32_t height)
	: mWidth(width),
	  mHeight(height) {
	mDevice = oidn::newDevice(oidn::DeviceType::CPU);
	mDevice.commit();

	checkError();

	const size_t size = static_cast<size_t>(width) * height * 3 * sizeof(float);

	mInput = mDevice.newBuffer(size);
	mOutput = mDevice.newBuffer(size);

	mFilter = mDevice.newFilter("RT");

	mFilter.setImage("color", mInput, oidn::Format::Float3, width, height);
	mFilter.setImage("output", mOutput, oidn::Format::Float3, width, height);
	mFilter.set("hdr", true);

	mFilter.commit();

	checkError();
}

std::vector<float> Denoiser::denoise(const std::vector<float>& pixels) {
	const size_t count = static_cast<size_t>(mWidth) * mHeight * 3;

	if (pixels.size() != count)
		throw std::runtime_error("Invalid image size");

	std::memcpy(mInput.getData(), pixels.data(), count * sizeof(float));

	mFilter.execute();

	checkError();

	std::vector<float> result(count);

	std::memcpy(result.data(), mOutput.getData(), count * sizeof(float));

	return result;
}

void Denoiser::checkError() {
	const char* message = nullptr;

	if (mDevice.getError(message) != oidn::Error::None)
		throw std::runtime_error(message ? message : "OIDN error");
}

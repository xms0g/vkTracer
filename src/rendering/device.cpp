#include "device.hpp"
#include "denoise/denoisePass.hpp"
#include "vulkan/device/device.hpp"

Device::Device(Window& window)
	: mVkDevice(std::make_unique<Vulkan::Device>(window)) {
}

void Device::init() {
	mVkDevice->init();
	mDenoisePass = std::make_unique<DenoisePass>(*mVkDevice);
}

Device::~Device() = default;

void Device::submit() {
	mVkDevice->prepareFrame();
	mVkDevice->submit<QueueType::Compute>();

	if (mVkDevice->frameIsReady() && !mDenoised) {
		mDenoisePass->execute(*mVkDevice);
		mDenoised = true;
	}

	mVkDevice->submit<QueueType::Graphics>();
	mVkDevice->presentFrame();
}

void Device::waitIdle() const {
	mVkDevice->waitIdle();
}

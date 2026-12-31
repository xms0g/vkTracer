#pragma once
#include <memory>
#include <vector>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include "../../config/config.hpp"

class Buffer;
class Denoiser;

namespace Vulkan {
    class Device;
}

class DenoisePass {
public:
	explicit DenoisePass(Vulkan::Device& vkDevice);

	~DenoisePass();

	void execute(Vulkan::Device& vkDevice);

private:
	void download(Vulkan::Device& vkDevice);

	void upload(Vulkan::Device& vkDevice) const;

	std::unique_ptr<Denoiser> mDenoiser;
	std::unique_ptr<Buffer> mBuffer;
	std::vector<float> mPixels;
	vk::BufferImageCopy mRegion;

	static constexpr size_t PIXEL_COUNT = static_cast<size_t>(WIDTH) * HEIGHT;
	static constexpr vk::DeviceSize SIZE = PIXEL_COUNT * 4 * sizeof(float);
};
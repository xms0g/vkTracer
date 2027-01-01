#include "denoisePass.hpp"
#include "denoiser.hpp"
#include "../vulkan/resource/buffer.hpp"
#include "../vulkan/device/device.hpp"

DenoisePass::DenoisePass(Vulkan::Device& vkDevice) {
	mDenoiser = std::make_unique<Denoiser>(WIDTH, HEIGHT);

	mBuffer = std::make_unique<Buffer>(
		SIZE,
		vkDevice.device(),
		vkDevice.physicalDevice(),
		vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eTransferDst,
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
	);

	mRegion = {
		.bufferOffset = 0,
		.bufferRowLength = 0,
		.bufferImageHeight = 0,
		.imageSubresource = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = 1
		},
		.imageOffset = {.x = 0, .y = 0, .z = 0},
		.imageExtent = {.width = WIDTH, .height = HEIGHT, .depth = 1}
	};
}

DenoisePass::~DenoisePass() = default;

void DenoisePass::execute(Vulkan::Device& vkDevice) {
	download(vkDevice);
	mPixels = mDenoiser->denoise(mPixels);
	upload(vkDevice);
}

void DenoisePass::download(Vulkan::Device& vkDevice) {
	// GPU -> CPU
	{
		const auto cmd = vkDevice.beginSingleTimeCommands();

		Image::transitionImageLayout(
			**vkDevice.image(),
			vk::PipelineStageFlagBits2::eAllCommands,
			vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead,
			vk::PipelineStageFlagBits2::eTransfer,
			vk::AccessFlagBits2::eTransferRead,
			vk::ImageLayout::eShaderReadOnlyOptimal,
			vk::ImageLayout::eTransferSrcOptimal,
			cmd
		);

		(*cmd).copyImageToBuffer(
			**vkDevice.image(),
			vk::ImageLayout::eTransferSrcOptimal,
			***mBuffer,
			mRegion
		);

		vkDevice.endSingleTimeCommands(cmd);
	}

	// RGBA -> RGB
	mPixels.resize(PIXEL_COUNT * 3);
	{
		const auto* src = static_cast<const float*>(mBuffer->map(SIZE));

		for (size_t i = 0; i < PIXEL_COUNT; ++i) {
			mPixels[i * 3 + 0] = src[i * 4 + 0];
			mPixels[i * 3 + 1] = src[i * 4 + 1];
			mPixels[i * 3 + 2] = src[i * 4 + 2];
		}

		mBuffer->unmap();
	}
}

void DenoisePass::upload(Vulkan::Device& vkDevice) const {
	// RGB -> RGBA
	{
		auto* dst = static_cast<float*>(mBuffer->map(SIZE));

		for (size_t i = 0; i < PIXEL_COUNT; ++i) {
			dst[i * 4 + 0] = mPixels[i * 3 + 0];
			dst[i * 4 + 1] = mPixels[i * 3 + 1];
			dst[i * 4 + 2] = mPixels[i * 3 + 2];
			dst[i * 4 + 3] = 1.0f;
		}

		mBuffer->unmap();
	}

	// CPU -> GPU
	{
		const auto cmd = vkDevice.beginSingleTimeCommands();

		Image::transitionImageLayout(
			**vkDevice.image(),
			vk::PipelineStageFlagBits2::eTransfer,
			vk::AccessFlagBits2::eTransferRead,
			vk::PipelineStageFlagBits2::eTransfer,
			vk::AccessFlagBits2::eTransferWrite,
			vk::ImageLayout::eTransferSrcOptimal,
			vk::ImageLayout::eTransferDstOptimal,
			cmd
		);

		(*cmd).copyBufferToImage(
			***mBuffer,
			**vkDevice.image(),
			vk::ImageLayout::eTransferDstOptimal,
			mRegion
		);

		Image::transitionImageLayout(
			**vkDevice.image(),
			vk::PipelineStageFlagBits2::eTransfer,
			vk::AccessFlagBits2::eTransferWrite,
			vk::PipelineStageFlagBits2::eFragmentShader,
			vk::AccessFlagBits2::eShaderSampledRead,
			vk::ImageLayout::eTransferDstOptimal,
			vk::ImageLayout::eShaderReadOnlyOptimal,
			cmd
		);

		vkDevice.endSingleTimeCommands(cmd);
	}
}

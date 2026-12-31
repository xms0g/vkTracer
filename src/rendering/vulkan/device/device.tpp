#pragma once
#include "../../../config/config.hpp"

template<QueueType T>
void Device::submit() {
	const CommandBuffer* commandBuffer;
	uint64_t waitValue;
	uint64_t signalValue;
	vk::PipelineStageFlagBits2 stage;

	if constexpr (T == QueueType::Compute) {
		if (mRenderComplete)
			return;

		recordComputeCommandBuffer();

		commandBuffer = &mComputeCommandBuffer;
		waitValue = mComputeWaitValue;
		signalValue = mComputeSignalValue;
		stage = vk::PipelineStageFlagBits2::eComputeShader;

		mCurrentTile += std::min(TILES_PER_FRAME, TILE_COUNT - mCurrentTile);

		if (mCurrentTile == TILE_COUNT) {
			mRenderComplete = true;
		}
	} else {
		recordGraphicsCommandBuffer(mImageIndex);

		commandBuffer = &mGraphicsCommandBuffer;
		waitValue = mGraphicsWaitValue;
		signalValue = mGraphicsSignalValue;
		stage = vk::PipelineStageFlagBits2::eFragmentShader;
	}

	const vk::SemaphoreSubmitInfo wait{
		.semaphore = *mSemaphore,
		.value = waitValue,
		.stageMask = stage
	};

	const vk::CommandBufferSubmitInfo command{
		.commandBuffer = ***commandBuffer
	};

	const vk::SemaphoreSubmitInfo signal{
		.semaphore = *mSemaphore,
		.value = signalValue,
		.stageMask = vk::PipelineStageFlagBits2::eAllCommands
	};

	const vk::SubmitInfo2 submitInfo{
		.waitSemaphoreInfoCount = 1,
		.pWaitSemaphoreInfos = &wait,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos = &command,
		.signalSemaphoreInfoCount = 1,
		.pSignalSemaphoreInfos = &signal
	};

	mQueue.submit2(submitInfo);
}
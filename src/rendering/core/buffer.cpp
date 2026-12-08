#include "buffer.hpp"

Buffer::Buffer(const vk::DeviceSize size,
               const vk::raii::Device& device,
               const vk::raii::PhysicalDevice& phyDev,
               const vk::BufferUsageFlags usage,
               const vk::MemoryPropertyFlags properties,
               const vk::MemoryAllocateFlagsInfo& allocFlagsInfo)
	: mSize(size) {
	const vk::BufferCreateInfo bufferInfo{
		.size = size, .usage = usage, .sharingMode = vk::SharingMode::eExclusive
	};

	mBuffer = vk::raii::Buffer(device, bufferInfo);

	const vk::MemoryRequirements memRequirements = mBuffer.getMemoryRequirements();

	mBufferMemory = DeviceMemory{device, phyDev, size, memRequirements.memoryTypeBits, properties, allocFlagsInfo};
	mBuffer.bindMemory(**mBufferMemory, 0);
}

vk::DeviceSize Buffer::size() const {
	return mSize;
}

void* Buffer::mappedMemory() const {
	return mMappedMemory;
}

void* Buffer::map(const size_t size) {
	mMappedMemory = (*mBufferMemory).mapMemory(0, size);
	return mMappedMemory;
}

void Buffer::unmap() const {
	(*mBufferMemory).unmapMemory();
}

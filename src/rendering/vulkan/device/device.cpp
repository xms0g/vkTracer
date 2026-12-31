#include "device.hpp"
#include <set>
#include <iostream>
#include <stdexcept>
#include <unordered_set>
#include <SDL_vulkan.h>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include "image/stb_image.h"
#include "deviceExtension.hpp"
#include "validation.hpp"
#include "../swapchain/swapchain.hpp"
#include "../command/commandPool.hpp"
#include "../descriptor/descriptorPool.hpp"
#include "../descriptor/descriptorSet.hpp"
#include "../pipeline/pipelineBuilder.hpp"
#include "../../scene/acceleration/bvh.hpp"
#include "../../scene/geometry/sphere.hpp"
#include "../../scene/geometry/quad.hpp"
#include "../../scene/scene.hpp"
#include "../../scene/geometry/triangle.hpp"
#include "../../scene/geometry/volume.hpp"
#include "../../../core/window.hpp"
#include "../../../io/filesystem.hpp"

Device::Device(Window& window)
	: mWindow(window) {
}

Device::~Device() = default;

void Device::init() {
	try {
		createInstance();
		setupDebugMessenger();
		createSurface();
		getPhysicalDevice();
		createLogicalDevice();
		createSwapchain();
		createDescriptorSetLayout();
		createPipelines();
		createCommandPool();
		createShaderStorageImage();
		createDenoiser();
		createShaderStorageBuffers();
		createTextureImage(TEXTURE_PATH);
		createSamplers();
		createDescriptorPool();
		createDescriptorSets();
		createCommandBuffers();
		createSyncObjects();
	} catch (const std::runtime_error& e) {
		throw std::runtime_error(e.what());
	}
}

void Device::prepareFrame() {
	mImageIndex = mSwapchain.acquireNextImage(mImageAvaliableFence);

	auto fenceResult = mDevice.waitForFences(*mImageAvaliableFence, vk::True, UINT64_MAX);
	if (fenceResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to wait for fence!");
	}

	mDevice.resetFences(*mImageAvaliableFence);

	if (!mRenderComplete) {
		mComputeWaitValue = mTimelineValue;
		mComputeSignalValue = ++mTimelineValue;
		mGraphicsWaitValue = mComputeSignalValue;
	} else {
		// No compute submission this frame.
		mGraphicsWaitValue = mTimelineValue;
	}

	mGraphicsSignalValue = ++mTimelineValue;
}

void Device::presentFrame() {
	// Present the image (wait for graphics to finish)
	const vk::SemaphoreWaitInfo waitInfo{
		.semaphoreCount = 1,
		.pSemaphores = &*mSemaphore,
		.pValues = &mGraphicsSignalValue
	};

	// Wait for graphics to complete before presenting
	auto result = mDevice.waitSemaphores(waitInfo, UINT64_MAX);
	if (result != vk::Result::eSuccess) {
		throw std::runtime_error("failed to wait for semaphore!");
	}

	const vk::PresentInfoKHR presentInfo{
		.waitSemaphoreCount = 0, // No binary semaphores needed
		.pWaitSemaphores = nullptr,
		.swapchainCount = 1,
		.pSwapchains = &**mSwapchain,
		.pImageIndices = &mImageIndex
	};

	result = mQueue.presentKHR(presentInfo);
	// Due to VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS being defined, eErrorOutOfDateKHR can be checked as a result
	// here and does not need to be caught by an exception.
	if (result == vk::Result::eSuboptimalKHR || result == vk::Result::eErrorOutOfDateKHR) {
		mSwapchain.recreate(mSurface, mDevice, mPhysicalDevice, *mWindow);
	} else {
		// There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
		assert(result == vk::Result::eSuccess);
	}
}

void Device::denoise() {
	constexpr size_t pixelCount = static_cast<size_t>(WIDTH) * HEIGHT;
    constexpr vk::DeviceSize size = pixelCount * 4 * sizeof(float);

	constexpr vk::BufferImageCopy region{
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .imageOffset = {0, 0, 0},
        .imageExtent = {WIDTH, HEIGHT, 1}
    };

    // GPU -> CPU
    {
        const auto cmd = beginSingleTimeCommands();

        Image::transitionImageLayout(
            **mShaderStorageImage,
            vk::PipelineStageFlagBits2::eAllCommands,
            vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead,
            vk::PipelineStageFlagBits2::eTransfer,
            vk::AccessFlagBits2::eTransferRead,
            vk::ImageLayout::eShaderReadOnlyOptimal,
            vk::ImageLayout::eTransferSrcOptimal,
            cmd
        );

        (*cmd).copyImageToBuffer(
            **mShaderStorageImage,
            vk::ImageLayout::eTransferSrcOptimal,
            **mDenoiseBuffer,
            region
        );

        endSingleTimeCommands(cmd);
    }

    // RGBA -> RGB
    std::vector<float> pixels(pixelCount * 3);

    {
        const auto* src = static_cast<const float*>(mDenoiseBuffer.map(size));

        for (size_t i = 0; i < pixelCount; ++i) {
            pixels[i * 3 + 0] = src[i * 4 + 0];
            pixels[i * 3 + 1] = src[i * 4 + 1];
            pixels[i * 3 + 2] = src[i * 4 + 2];
        }

        mDenoiseBuffer.unmap();
    }

    // CPU denoising
    const auto result = mDenoiser.denoise(pixels);

    // RGB -> RGBA
    {
        auto* dst = static_cast<float*>(mDenoiseBuffer.map(size));

        for (size_t i = 0; i < pixelCount; ++i) {
            dst[i * 4 + 0] = result[i * 3 + 0];
            dst[i * 4 + 1] = result[i * 3 + 1];
            dst[i * 4 + 2] = result[i * 3 + 2];
            dst[i * 4 + 3] = 1.0f;
        }

        mDenoiseBuffer.unmap();
    }

    // CPU -> GPU
    {
        const auto cmd = beginSingleTimeCommands();

        Image::transitionImageLayout(
            **mShaderStorageImage,
            vk::PipelineStageFlagBits2::eTransfer,
            vk::AccessFlagBits2::eTransferRead,
            vk::PipelineStageFlagBits2::eTransfer,
            vk::AccessFlagBits2::eTransferWrite,
            vk::ImageLayout::eTransferSrcOptimal,
            vk::ImageLayout::eTransferDstOptimal,
            cmd
        );

        (*cmd).copyBufferToImage(
            **mDenoiseBuffer,
            **mShaderStorageImage,
            vk::ImageLayout::eTransferDstOptimal,
            region
        );

        Image::transitionImageLayout(
            **mShaderStorageImage,
            vk::PipelineStageFlagBits2::eTransfer,
            vk::AccessFlagBits2::eTransferWrite,
            vk::PipelineStageFlagBits2::eFragmentShader,
            vk::AccessFlagBits2::eShaderSampledRead,
            vk::ImageLayout::eTransferDstOptimal,
            vk::ImageLayout::eShaderReadOnlyOptimal,
            cmd
        );

        endSingleTimeCommands(cmd);
    }

    mDenoised = true;
}

bool Device::frameIsReady() const {
	return mRenderComplete && !mDenoised;
}

void Device::waitIdle() const {
	mDevice.waitIdle();
}

void Device::getPhysicalDevice() {
	const auto physicalDevices = mInstance.enumeratePhysicalDevices();

	if (physicalDevices.empty()) {
		throw std::runtime_error("Failed to find GPUs with Vulkan support!");
	}

	const auto deviceIt = std::ranges::find_if(
		physicalDevices, [&](const auto& phyDevice) { return checkDeviceSuitable(phyDevice); });

	if (deviceIt != physicalDevices.end()) {
		mPhysicalDevice = *deviceIt;
	}
}

void Device::createInstance() {
	constexpr vk::ApplicationInfo appInfo{
		.pApplicationName = "Vk Tracer",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "No Engine",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14
	};

	vk::ValidationFeaturesEXT syncValidationFeature = {};
	if (enableValidationLayers) {
		std::unordered_set<std::string> supportedValidationLayers;
		for (const auto& layer: mContext.enumerateInstanceLayerProperties()) {
			supportedValidationLayers.insert(layer.layerName);
		}

		bool supportedRequiredValidationLayers = std::ranges::all_of(validationLayers, [&](const auto& layer) {
			return supportedValidationLayers.contains(layer);
		});

		if (!supportedRequiredValidationLayers) {
			throw std::runtime_error("Required Validation Layers not supported");
		}

		syncValidationFeature.enabledValidationFeatureCount = static_cast<uint32_t>(syncValidationFeatures.size());
		syncValidationFeature.pEnabledValidationFeatures = syncValidationFeatures.data();
	}

	const auto sdlExtensions = getRequiredInstanceExtensions();

	std::unordered_set<std::string> supportedExtensions;
	for (const auto& [extensionName, specVersion]: mContext.enumerateInstanceExtensionProperties()) {
		supportedExtensions.insert(extensionName);
	}

	std::vector<const char*> requiredExtensions;
	for (const auto& extension: sdlExtensions) {
		if (!supportedExtensions.contains(extension)) {
			throw std::runtime_error("Required SDL extension not supported: " + std::string(extension));
		}
		requiredExtensions.emplace_back(extension);
	}

	vk::InstanceCreateFlagBits flags{0};
#ifdef __APPLE__
	requiredExtensions.emplace_back(vk::KHRPortabilityEnumerationExtensionName);
	flags = vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
#endif

	const vk::InstanceCreateInfo createInfo{
		.pNext = &syncValidationFeature,
		.flags = flags,
		.pApplicationInfo = &appInfo,
		.enabledLayerCount = static_cast<uint32_t>(validationLayers.size()),
		.ppEnabledLayerNames = validationLayers.data(),
		.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
		.ppEnabledExtensionNames = requiredExtensions.data()
	};

	mInstance = vk::raii::Instance(mContext, createInfo);
}

void Device::setupDebugMessenger() {
	if constexpr (!enableValidationLayers) {
		return;
	}

	constexpr vk::DebugUtilsMessageSeverityFlagsEXT severityFlags{
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
	};

	constexpr vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags{
		vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
		vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
		vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
	};

	constexpr vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
		.messageSeverity = severityFlags,
		.messageType = messageTypeFlags,
		.pfnUserCallback = &debugCallback
	};

	mDebugMessenger = mInstance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
}

void Device::createSurface() {
	VkSurfaceKHR surface;

	if (!SDL_Vulkan_CreateSurface(&*mWindow, *mInstance, &surface)) {
		throw std::runtime_error(std::format("SDL_Vulkan_CreateSurface failed: {}", SDL_GetError()));
	}

	mSurface = vk::raii::SurfaceKHR(mInstance, surface);
}

void Device::createLogicalDevice() {
	const std::vector<vk::QueueFamilyProperties> queueFamilyProperties = mPhysicalDevice.getQueueFamilyProperties();

	for (uint32_t i = 0; i < queueFamilyProperties.size(); ++i) {
		if (queueFamilyProperties[i].queueFlags & vk::QueueFlagBits::eGraphics &&
		    queueFamilyProperties[i].queueFlags & vk::QueueFlagBits::eCompute &&
		    mPhysicalDevice.getSurfaceSupportKHR(i, *mSurface)) {
			mQueueIndex = i;
			break;
		}
	}

	if (mQueueIndex == ~0) {
		throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
	}

	// Create a chain of feature structures
	const vk::StructureChain<
		vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceVulkan12Features,
		vk::PhysicalDeviceVulkan13Features,
		vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT> featureChain = {
		{.features = {.samplerAnisotropy = true, .shaderInt64 = true},},
		{.shaderDrawParameters = true},
		{.timelineSemaphore = true, .bufferDeviceAddress = true},
		{.synchronization2 = true, .dynamicRendering = true},
		{.extendedDynamicState = true}
	};

	float queuePriority = 0.5f;
	const vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
		.queueFamilyIndex = mQueueIndex,
		.queueCount = 1,
		.pQueuePriorities = &queuePriority
	};

	const vk::DeviceCreateInfo deviceCreateInfo{
		.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &deviceQueueCreateInfo,
		.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
		.ppEnabledExtensionNames = deviceExtensions.data()
	};

	mDevice = vk::raii::Device(mPhysicalDevice, deviceCreateInfo);
	mQueue = vk::raii::Queue(mDevice, mQueueIndex, 0);
}

void Device::createSwapchain() {
	mSwapchain = Swapchain(mSurface, mDevice, mPhysicalDevice, *mWindow);
}

void Device::createDescriptorSetLayout() {
	mComputeDescriptorSetLayout = DescriptorSetLayout(mDevice);
	mComputeDescriptorSetLayout
			.addBinding(
				0,
				vk::DescriptorType::eStorageImage,
				1,
				vk::ShaderStageFlagBits::eCompute)
			.addBinding(
				2,
				vk::DescriptorType::eCombinedImageSampler,
				1,
				vk::ShaderStageFlagBits::eCompute)
			.build();

	mGraphicsDescriptorSetLayout = DescriptorSetLayout(mDevice);
	mGraphicsDescriptorSetLayout
			.addBinding(
				1,
				vk::DescriptorType::eCombinedImageSampler,
				1,
				vk::ShaderStageFlagBits::eFragment)
			.build();
}

void Device::createPipelines() {
	PipelineBuilder builder{mDevice};
	Shader shader{mDevice, std::string(SHADER_BINARY_DIR) + SHADER_NAME};

	mGraphicsPipeline = GraphicsPipeline(
		builder,
		shader,
		mSwapchain.surfaceFormat(),
		mGraphicsDescriptorSetLayout,
		1,
		0);

	mComputePipeline = ComputePipeline(
		builder,
		shader,
		mComputeDescriptorSetLayout,
		1,
		sizeof(ComputePushConstants));
}

void Device::createCommandPool() {
	mCommandPool = CommandPool(
		mDevice,
		mQueueIndex,
		vk::CommandPoolCreateFlagBits::eResetCommandBuffer);
}

void Device::createDescriptorPool() {
	mDescriptorPool = DescriptorPool(mDevice);
	mDescriptorPool
			.addMaxSets(3)
			.addPoolFlags(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet)
			.addPoolSize(vk::DescriptorType::eStorageImage, 1)
			.addPoolSize(vk::DescriptorType::eCombinedImageSampler, 2)
			.build();
}

void Device::createShaderStorageBuffers() {
	std::vector<GPUSphere> gpuSpheres;
	std::vector<GPUQuad> gpuQuads;
	std::vector<GPUVolume> gpuVolumes;
	std::vector<GPUTriangle> gpuTriangles;

	const auto& [bvh, sphereCount, quadCount, volumeCount, triangleCount] = Scene::teapot();

	const std::vector<vk::DeviceSize> bufferSizes = {
		sizeof(GPUSphere) * sphereCount,
		sizeof(GPUQuad) * quadCount,
		sizeof(GPUVolume) * volumeCount,
		sizeof(GPUTriangle) * triangleCount,
		sizeof(GPUBVHNode) * bvh->count()
	};

	std::vector<Buffer> stagingBuffers;
	stagingBuffers.reserve(bufferSizes.size());

	for (const auto bufferSize: bufferSizes) {
		stagingBuffers.emplace_back(
			bufferSize,
			mDevice,
			mPhysicalDevice,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);
	}

	mShaderStorageBuffers.clear();

	// Copy initial sphere data to all storage buffers
	for (auto bufferSize: bufferSizes) {
		mShaderStorageBuffers.emplace_back(
			bufferSize,
			mDevice,
			mPhysicalDevice,
			vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst |
			vk::BufferUsageFlagBits::eShaderDeviceAddress,
			vk::MemoryPropertyFlagBits::eDeviceLocal,
			vk::MemoryAllocateFlagsInfo{.flags = vk::MemoryAllocateFlagBits::eDeviceAddress});
	}

	auto getBufferAddress = [&](Buffer& buffer) -> uint64_t {
		const vk::BufferDeviceAddressInfo info{
			.buffer = **buffer
		};

		return mDevice.getBufferAddress(info);
	};


	std::vector<uint64_t> ssboAddresses{};
	ssboAddresses.reserve(bufferSizes.size());

	for (auto& buffer: mShaderStorageBuffers) {
		ssboAddresses.push_back(getBufferAddress(buffer));
	}

	const auto gpuBVH = BVHNode::flatten(
		*bvh,
		gpuSpheres,
		gpuQuads,
		gpuVolumes,
		gpuTriangles,
		ssboAddresses);

	std::vector<const void*> ssboData{
		gpuSpheres.data(),
		gpuQuads.data(),
		gpuVolumes.data(),
		gpuTriangles.data(),
		gpuBVH.data()
	};

	auto copyDataToBuffer = [&](const void* data,
	                            Buffer& stagingBuffer,
	                            const Buffer& ssbo,
	                            const size_t bufferSize) {
		void* mem = stagingBuffer.map(bufferSize);
		memcpy(mem, data, bufferSize);
		stagingBuffer.unmap();

		copyBuffer(stagingBuffer, ssbo, bufferSize);
	};


	for (size_t j = 0; j < bufferSizes.size(); ++j) {
		copyDataToBuffer(ssboData[j], stagingBuffers[j], mShaderStorageBuffers[j], bufferSizes[j]);
	}

	mBVHAddress = ssboAddresses[4];
	mLightAddress = BVHNode::getLightAddress();
}

void Device::createShaderStorageImage() {
	mShaderStorageImage = Image(
		mDevice,
		mPhysicalDevice,
		ImageConfig{
			.width = WIDTH,
			.height = HEIGHT,
			.mipLevels = 1,
			.numSamples = vk::SampleCountFlagBits::e1,
			.format = vk::Format::eR32G32B32A32Sfloat,
			.tiling = vk::ImageTiling::eOptimal,
			.usage = vk::ImageUsageFlagBits::eStorage |
			         vk::ImageUsageFlagBits::eSampled |
			         vk::ImageUsageFlagBits::eTransferSrc |
			         vk::ImageUsageFlagBits::eTransferDst,
			.properties = vk::MemoryPropertyFlagBits::eDeviceLocal
		});
}

void Device::createTextureImage(const std::string_view path) {
	int32_t texWidth, texHeight, texChannels;
	void* pixels = stbi_load(fs::path(path.data()).c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);

	const vk::DeviceSize imageSize = texWidth * texHeight * 4;

	if (!pixels) {
		throw std::runtime_error("Failed to load texture image!");
	}

	Buffer stagingBuffer{
		imageSize,
		mDevice,
		mPhysicalDevice,
		vk::BufferUsageFlagBits::eTransferSrc,
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
	};

	void* mem = stagingBuffer.map(imageSize);
	memcpy(mem, pixels, imageSize);
	stagingBuffer.unmap();

	stbi_image_free(pixels);

	mTextureImages.emplace_back(
		mDevice,
		mPhysicalDevice,
		ImageConfig{
			.width = static_cast<uint32_t>(texWidth),
			.height = static_cast<uint32_t>(texHeight),
			.mipLevels = 1,
			.numSamples = vk::SampleCountFlagBits::e1,
			.format = vk::Format::eR8G8B8A8Srgb,
			.tiling = vk::ImageTiling::eOptimal,
			.usage = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
			.properties = vk::MemoryPropertyFlagBits::eDeviceLocal
		});

	copyBufferToImage(
		stagingBuffer,
		mTextureImages.back(),
		static_cast<uint32_t>(texWidth),
		static_cast<uint32_t>(texHeight));
}

void Device::createSamplers() {
	const vk::PhysicalDeviceProperties properties = mPhysicalDevice.getProperties();
	const vk::SamplerCreateInfo textureSamplerInfo{
		.magFilter = vk::Filter::eLinear,
		.minFilter = vk::Filter::eLinear,
		.mipmapMode = vk::SamplerMipmapMode::eLinear,
		.addressModeU = vk::SamplerAddressMode::eRepeat,
		.addressModeV = vk::SamplerAddressMode::eRepeat,
		.addressModeW = vk::SamplerAddressMode::eRepeat,
		.mipLodBias = 0.0f,
		.anisotropyEnable = vk::True,
		.maxAnisotropy = properties.limits.maxSamplerAnisotropy,
		.compareEnable = vk::False,
		.compareOp = vk::CompareOp::eAlways,
		.minLod = 0.0f,
		.maxLod = vk::LodClampNone
	};

	constexpr vk::SamplerCreateInfo samplerInfo{
		.magFilter = vk::Filter::eNearest,
		.minFilter = vk::Filter::eNearest,
		.mipmapMode = vk::SamplerMipmapMode::eNearest,
		.addressModeU = vk::SamplerAddressMode::eClampToEdge,
		.addressModeV = vk::SamplerAddressMode::eClampToEdge,
		.addressModeW = vk::SamplerAddressMode::eClampToEdge,
		.mipLodBias = 0.0f,
		.anisotropyEnable = vk::False,
		.maxAnisotropy = 1.0f,
		.compareEnable = vk::False,
		.compareOp = vk::CompareOp::eAlways,
		.minLod = 0.0f,
		.maxLod = 0.0f
	};

	mSamplers.emplace_back(mDevice, samplerInfo);
	mSamplers.emplace_back(mDevice, textureSamplerInfo);
}

void Device::createDescriptorSets() {
	const DescriptorSetAllocator allocator(mDevice, mDescriptorPool);
	mComputeDescriptorSets = allocator.allocate(1, **mComputeDescriptorSetLayout);
	mGraphicsDescriptorSets = allocator.allocate(1, **mGraphicsDescriptorSetLayout);

	DescriptorSetWriter writer(mDevice);
	writer.reserve(3);

	writer.writeImage(
				*mComputeDescriptorSets[0],
				0,
				vk::DescriptorType::eStorageImage,
				mShaderStorageImage.view(),
				vk::ImageLayout::eGeneral)
			.writeImage(
				*mGraphicsDescriptorSets[0],
				1,
				vk::DescriptorType::eCombinedImageSampler,
				mShaderStorageImage.view(),
				vk::ImageLayout::eShaderReadOnlyOptimal,
				mSamplers.front())
			.writeImage(
				*mComputeDescriptorSets[0],
				2,
				vk::DescriptorType::eCombinedImageSampler,
				mTextureImages.back().view(),
				vk::ImageLayout::eShaderReadOnlyOptimal,
				mSamplers.back());

	writer.update();
}

void Device::createCommandBuffers() {
	mGraphicsCommandBuffer = CommandBuffer(mDevice, mCommandPool, vk::CommandBufferLevel::ePrimary);
	mComputeCommandBuffer = CommandBuffer(mDevice, mCommandPool, vk::CommandBufferLevel::ePrimary);
}

void Device::createDenoiser() {
	mDenoiser = Denoiser(WIDTH, HEIGHT);

	constexpr vk::DeviceSize size = static_cast<vk::DeviceSize>(WIDTH) * HEIGHT * 4 * sizeof(float);

	mDenoiseBuffer = Buffer{
		size,
		mDevice,
		mPhysicalDevice,
		vk::BufferUsageFlagBits::eTransferSrc |
		vk::BufferUsageFlagBits::eTransferDst,
		vk::MemoryPropertyFlagBits::eHostVisible |
		vk::MemoryPropertyFlagBits::eHostCoherent
	};
}

void Device::recordGraphicsCommandBuffer(const uint32_t imageIndex) {
	const auto& cmd = mGraphicsCommandBuffer;
	(*cmd).reset();
	(*cmd).begin({});

	const auto& image = mSwapchain.image(imageIndex);
	// Before starting rendering, transition the swapchain image to COLOR_ATTACHMENT_OPTIMAL
	Image::transitionImageLayout(
		image,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::AccessFlagBits2::eNone,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		cmd
	);

	vk::RenderingAttachmentInfo attachmentInfo = {
		.imageView = mSwapchain.imageView(imageIndex),
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eStore,
		.clearValue = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f)
	};

	const vk::RenderingInfo renderingInfo = {
		.renderArea = {.offset = {.x = 0, .y = 0}, .extent = mSwapchain.extent()},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &attachmentInfo
	};

	(*cmd).beginRendering(renderingInfo);
	(*cmd).bindPipeline(vk::PipelineBindPoint::eGraphics, **mGraphicsPipeline);
	(*cmd).bindDescriptorSets(
		vk::PipelineBindPoint::eGraphics,
		mGraphicsPipeline.layout(),
		0,
		{mGraphicsDescriptorSets[0]},
		{});
	(*cmd).setViewport(
		0,
		vk::Viewport(
			0.0f,
			0.0f,
			static_cast<float>(mSwapchain.extent().width),
			static_cast<float>(mSwapchain.extent().height),
			0.0f,
			1.0f));
	(*cmd).setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), mSwapchain.extent()));
	(*cmd).draw(3, 1, 0, 0);
	(*cmd).endRendering();
	// After rendering, transition the swapchain image to PRESENT_SRC
	Image::transitionImageLayout(
		image,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eNone,
		vk::AccessFlagBits2::eNone,
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::ImageLayout::ePresentSrcKHR,
		cmd
	);
	(*cmd).end();
}

void Device::recordComputeCommandBuffer() {
	const auto& cmd = mComputeCommandBuffer;
	(*cmd).reset();
	(*cmd).begin({});

	if (!mShaderStorageImageInitialized) {
		Image::transitionImageLayout(
			**mShaderStorageImage,
			vk::PipelineStageFlagBits2::eTopOfPipe,
			vk::AccessFlagBits2::eNone,
			vk::PipelineStageFlagBits2::eComputeShader,
			vk::AccessFlagBits2::eShaderWrite,
			vk::ImageLayout::eUndefined,
			vk::ImageLayout::eGeneral,
			cmd
		);

		mShaderStorageImageInitialized = true;
	} else {
		Image::transitionImageLayout(
			**mShaderStorageImage,
			vk::PipelineStageFlagBits2::eFragmentShader,
			vk::AccessFlagBits2::eShaderSampledRead,
			vk::PipelineStageFlagBits2::eComputeShader,
			vk::AccessFlagBits2::eShaderWrite,
			vk::ImageLayout::eShaderReadOnlyOptimal,
			vk::ImageLayout::eGeneral,
			cmd
		);
	}

	(*cmd).bindPipeline(vk::PipelineBindPoint::eCompute, **mComputePipeline);
	(*cmd).bindDescriptorSets(
		vk::PipelineBindPoint::eCompute,
		mComputePipeline.layout(),
		0,
		{mComputeDescriptorSets[0]}, {});

	(*cmd).pushConstants<ComputePushConstants>(
		mComputePipeline.layout(),
		vk::ShaderStageFlagBits::eCompute,
		0,
		ComputePushConstants{
			.bvhAddress = mBVHAddress,
			.lightAddress = mLightAddress,
			.currentTile = mCurrentTile,
			.resolution = glm::vec4(WIDTH, HEIGHT, 0, 0)
		});

	const uint32_t tileCount = std::min(TILES_PER_FRAME, TILE_COUNT - mCurrentTile);
	(*cmd).dispatch(tileCount, 1, 1);

	Image::transitionImageLayout(
		**mShaderStorageImage,
		vk::PipelineStageFlagBits2::eComputeShader,
		vk::AccessFlagBits2::eShaderWrite,
		vk::PipelineStageFlagBits2::eFragmentShader,
		vk::AccessFlagBits2::eShaderSampledRead,
		vk::ImageLayout::eGeneral,
		vk::ImageLayout::eShaderReadOnlyOptimal,
		cmd
	);

	(*cmd).end();
}

void Device::createSyncObjects() {
	constexpr vk::SemaphoreTypeCreateInfo semaphoreType{
		.semaphoreType = vk::SemaphoreType::eTimeline,
		.initialValue = 0
	};
	mSemaphore = vk::raii::Semaphore(mDevice, {.pNext = &semaphoreType});
	mTimelineValue = 0;

	constexpr vk::FenceCreateInfo fenceInfo{};
	mImageAvaliableFence = vk::raii::Fence(mDevice, fenceInfo);
}

void Device::copyBuffer(const Buffer& srcBuffer, const Buffer& dstBuffer, const vk::DeviceSize size) const {
	const auto cmd = beginSingleTimeCommands();
	(*cmd).copyBuffer(
		**srcBuffer,
		**dstBuffer,
		vk::BufferCopy{.srcOffset = 0, .dstOffset = 0, .size = size});
	endSingleTimeCommands(cmd);
}

void Device::copyBufferToImage(const Buffer& srcBuffer,
                               const Image& dstImage,
                               const uint32_t width,
                               const uint32_t height) const {
	const auto cmd = beginSingleTimeCommands();

	Image::transitionImageLayout(
		**dstImage,
		vk::PipelineStageFlagBits2::eTopOfPipe,
		vk::AccessFlagBits2::eNone,
		vk::PipelineStageFlagBits2::eTransfer,
		vk::AccessFlagBits2::eTransferWrite,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eTransferDstOptimal,
		cmd
	);

	(*cmd).copyBufferToImage(
		**srcBuffer,
		**dstImage,
		vk::ImageLayout::eTransferDstOptimal,
		vk::BufferImageCopy{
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
			.imageExtent = {.width = width, .height = height, .depth = 1}
		});

	Image::transitionImageLayout(
		**dstImage,
		vk::PipelineStageFlagBits2::eTransfer,
		vk::AccessFlagBits2::eTransferWrite,
		vk::PipelineStageFlagBits2::eFragmentShader,
		vk::AccessFlagBits2::eShaderSampledRead,
		vk::ImageLayout::eTransferDstOptimal,
		vk::ImageLayout::eShaderReadOnlyOptimal,
		cmd
	);

	endSingleTimeCommands(cmd);
}

CommandBuffer Device::beginSingleTimeCommands() const {
	auto commandBuffer = CommandBuffer(mDevice, mCommandPool, vk::CommandBufferLevel::ePrimary);

	constexpr vk::CommandBufferBeginInfo beginInfo{.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit};
	(*commandBuffer).begin(beginInfo);

	return commandBuffer;
}

void Device::endSingleTimeCommands(const CommandBuffer& commandBuffer) const {
	(*commandBuffer).end();

	const vk::SubmitInfo submitInfo{.commandBufferCount = 1, .pCommandBuffers = &**commandBuffer};

	mQueue.submit(submitInfo, nullptr);
	mQueue.waitIdle();
}

std::vector<const char*> Device::getRequiredInstanceExtensions() const {
	uint32_t extensionCount = 0;

	if (!SDL_Vulkan_GetInstanceExtensions(&*mWindow, &extensionCount, nullptr)) {
		throw std::runtime_error(SDL_GetError());
	}

	std::vector<const char*> extensions(extensionCount);

	if (!SDL_Vulkan_GetInstanceExtensions(&*mWindow, &extensionCount, extensions.data())) {
		throw std::runtime_error(SDL_GetError());
	}

	if (enableValidationLayers) {
		extensions.push_back(vk::EXTDebugUtilsExtensionName);
	}

	return extensions;
}

vk::Bool32 Device::debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
                                 const vk::DebugUtilsMessageTypeFlagsEXT type,
                                 const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
                                 void* pUserData) {
	std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;

	return vk::False;
}

bool Device::checkDeviceSuitable(const vk::raii::PhysicalDevice& phyDevice) {
	// Check if the physicalDevice supports the Vulkan 1.3 API version
	bool supportsVulkan1_3 = phyDevice.getProperties().apiVersion >= vk::ApiVersion13;

	// Check if any of the queue families support graphics operations
	bool supportsGraphics = std::ranges::any_of(phyDevice.getQueueFamilyProperties(), [&](const auto& qfp) {
		return static_cast<bool>(qfp.queueFlags & vk::QueueFlagBits::eGraphics);
	});

	// Check if all required physicalDevice extensions are available
	std::unordered_set<std::string_view> availableSet;
	for (const auto& [extensionName, specVersion]: phyDevice.enumerateDeviceExtensionProperties()) {
		availableSet.insert(extensionName);
	}

	bool supportsAllRequiredExtensions = std::ranges::all_of(deviceExtensions, [&](const char* required) {
		return availableSet.contains(required);
	});

	// Check if the physicalDevice supports the required features (dynamic rendering and extended dynamic state)
	auto features2 = phyDevice.getFeatures2<
		vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceVulkan12Features,
		vk::PhysicalDeviceVulkan13Features,
		vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

	// Perform the checks with clear boolean logic
	bool supportsSamplerAnisotropy = features2.get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy;
	bool supportsShaderDrawParameters = features2.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters;
	bool supportBufferDeviceAddress = features2.get<vk::PhysicalDeviceVulkan12Features>().bufferDeviceAddress;
	bool supportsDynamicRendering = features2.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering;
	bool supportsSynchronization2 = features2.get<vk::PhysicalDeviceVulkan13Features>().synchronization2;
	bool supportsExtendedDynamicState = features2.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().
			extendedDynamicState;
	bool supportsRequiredFeatures =
			supportsSamplerAnisotropy &&
			supportsShaderDrawParameters &&
			supportBufferDeviceAddress &&
			supportsDynamicRendering &&
			supportsSynchronization2 &&
			supportsExtendedDynamicState;

	return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
}

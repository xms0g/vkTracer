#pragma once
#include <array>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

constexpr std::array deviceExtensions = {
	vk::KHRSwapchainExtensionName,
	vk::KHRPortabilitySubsetExtensionName
};

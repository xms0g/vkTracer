#pragma once
#include <memory>

namespace Vulkan {
class Device;
}

class DenoisePass;
class Window;

class Device {
public:
	explicit Device(Window& window);

	void init();

	~Device();

	void submit();

	void waitIdle() const;

private:
	std::unique_ptr<Vulkan::Device> mVkDevice;
	std::unique_ptr<DenoisePass> mDenoisePass;
	bool mDenoised{false};
};

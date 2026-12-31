#include "engine.hpp"
#include "window.hpp"
#include "input.hpp"
#include "../rendering/vulkan/device/device.hpp"
#include "../config/config.hpp"
#include "../event/eventBus.hpp"

Engine::Engine()
	: mWindow(std::make_unique<Window>()),
	  mDevice(std::make_unique<Device>(*mWindow)),
	  mEventBus(std::make_unique<EventBus>()) {
	try {
		mWindow->init("Vk Tracer", WIDTH, HEIGHT);
		mDevice->init();
	} catch (const std::runtime_error& e) {
		throw std::runtime_error(e.what());
	}
}

Engine::~Engine() = default;

void Engine::run() {
	while (isRunning) {
		mDeltaTime = static_cast<float>(SDL_GetTicks() - mMillisecsPreviousFrame) / 1000.0f;
		mMillisecsPreviousFrame = SDL_GetTicks();

		isRunning = Input::process(*mEventBus, &**mWindow, mDeltaTime);

		mWindow->updateFpsCounter(mDeltaTime);

		mDevice->prepareFrame();
		mDevice->submit<QueueType::Compute>();


		if (mDevice->frameIsReady()) {
			mDevice->denoise();
		}

		mDevice->submit<QueueType::Graphics>();
		mDevice->presentFrame();
	}
	mDevice->waitIdle();
}

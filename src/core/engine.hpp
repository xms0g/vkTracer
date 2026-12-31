#pragma once
#include <memory>

class Device;
class Window;
class EventBus;
class Engine {
public:
    Engine();

    ~Engine();

	void init() const;

    void run();

private:
	std::unique_ptr<Window> mWindow;
	std::unique_ptr<Device> mDevice;
	std::unique_ptr<EventBus> mEventBus;

	bool isRunning{true};
    float mDeltaTime{0.0};
	uint32_t mMillisecsPreviousFrame{0};
    double mSecondsPreviousFrame{0};
};

#include <iostream>
#include "core/engine.hpp"
#include "rendering/scene/scene.hpp"

int main(int argc, const char** argv) {
    try {
        Engine engine;

		SceneManager::instance().box();

    	engine.init();
    	engine.run();
    } catch (const std::runtime_error& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
    }
    return 0;
}

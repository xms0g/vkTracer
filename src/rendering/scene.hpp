#pragma once
#include <memory>

struct BVHNode;

struct SceneData {
	std::shared_ptr<BVHNode> bvh;
	size_t sphereCount;
	size_t quadCount;
	size_t volumeCount;
};

namespace Scene {
SceneData buildScene();

}

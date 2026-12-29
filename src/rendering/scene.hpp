#pragma once
#include <memory>
#include <string_view>

struct BVHNode;

struct SceneData {
	std::shared_ptr<BVHNode> bvh;
	size_t sphereCount;
	size_t quadCount;
	size_t volumeCount;
	size_t triangleCount;
};

namespace Scene {
SceneData box();

SceneData teapot();

SceneData suzanne();

}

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

class SceneManager {
public:
	SceneManager(const SceneManager&) = delete;

	SceneManager& operator=(const SceneManager&) = delete;

	static SceneManager& instance();

	SceneData& data();

	void box();

	void teapot();

	void suzanne();

private:
	SceneManager() = default;

	~SceneManager() = default;

	SceneData mData;
};
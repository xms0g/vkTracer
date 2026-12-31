#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "aabb.hpp"
#include "../geometry/hittable.hpp"

struct GPUVolume;
struct GPUQuad;
struct GPUSphere;
struct GPUTriangle;

struct GPUBVHNode {
	HittableRef left{};
	HittableRef right{};
	AABB bounds;
};

struct BVHNode : Hittable {
	AABB bounds;
	std::shared_ptr<Hittable> left{};
	std::shared_ptr<Hittable> right{};

	BVHNode() = default;

	BVHNode(std::vector<std::shared_ptr<Hittable> >& objects, size_t start, size_t end);

	[[nodiscard]]
	AABB boundingBox() const override;

	[[nodiscard]]
	size_t count() const;

	static std::vector<GPUBVHNode> flatten(const BVHNode& root,
	                                       std::vector<GPUSphere>& gpuSpheres,
	                                       std::vector<GPUQuad>& gpuQuads,
	                                       std::vector<GPUVolume>& gpuVolumes,
	                                       std::vector<GPUTriangle>& gpuTriangles,
	                                       const std::vector<uint64_t>& gpuAdresses);

	static uint64_t getLightAddress();
};

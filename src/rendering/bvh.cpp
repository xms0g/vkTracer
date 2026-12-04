#include "bvh.hpp"
#include <algorithm>
#include <cstdint>
#include <random>
#include "sphere.hpp"
#include "quad.hpp"
#include "triangle.hpp"
#include "volume.hpp"

BVHNode::BVHNode(std::vector<std::shared_ptr<Hittable> >& objects, const size_t start, const size_t end) {
	for (size_t objectIndex = start; objectIndex < end; objectIndex++)
		bounds = AABB(bounds, objects[objectIndex]->boundingBox());

	const int axis = bounds.longestAxis();

	if (const size_t objectCount = end - start; objectCount == 1) {
		left = right = objects[start];
	} else if (objectCount == 2) {
		left = objects[start];
		right = objects[start + 1];
	} else {
		std::sort(std::begin(objects) + start, std::begin(objects) + end,
		          [&](const std::shared_ptr<Hittable>& a, const std::shared_ptr<Hittable>& b) {
			          const auto a_axis_interval = a->boundingBox().axis(axis);
			          const auto b_axis_interval = b->boundingBox().axis(axis);
			          return a_axis_interval.x < b_axis_interval.x;
		          });

		const auto mid = start + objectCount / 2;
		left = std::make_shared<BVHNode>(objects, start, mid);
		right = std::make_shared<BVHNode>(objects, mid, end);
	}
}

AABB BVHNode::boundingBox() const {
	return bounds;
}

size_t BVHNode::count() const {
	size_t count = 1;

	if (const auto bv = dynamic_cast<BVHNode*>(left.get()))
		count += bv->count();

	if (const auto bv = dynamic_cast<BVHNode*>(right.get())) {
		count += bv->count();
	}

	return count;
}

static uint64_t lightAddress = 0;

std::vector<GPUBVHNode> BVHNode::flatten(const BVHNode& root,
                                         std::vector<GPUSphere>& gpuSpheres,
                                         std::vector<GPUQuad>& gpuQuads,
                                         std::vector<GPUVolume>& gpuVolumes,
                                         std::vector<GPUTriangle>& gpuTriangles,
                                         const uint64_t bvhBaseAddress,
                                         const uint64_t sphereBaseAddress,
                                         const uint64_t quadBaseAddress,
                                         const uint64_t volumeBaseAddress,
                                         const uint64_t triangleBaseAddress) {
	std::vector<GPUBVHNode> gpuNodes;
	std::unordered_map<const Sphere*, uint64_t> sphereAdresses;
	std::unordered_map<const Quad*, uint64_t> quadAdresses;
	std::unordered_map<const Volume*, uint64_t> volumeAdresses;
	std::unordered_map<const Triangle*, uint64_t> triangleAdresses;
	std::function<uint32_t(const BVHNode&)> visit;
	std::function<HittableRef(const std::shared_ptr<Hittable>&)> makeRef;

	auto getSphereAddress = [&](const Sphere* sphere) -> uint64_t {
		if (const auto it = sphereAdresses.find(sphere); it != sphereAdresses.end()) {
			return it->second;
		}

		const auto index = static_cast<uint32_t>(gpuSpheres.size());
		const uint64_t address = sphereBaseAddress + index * sizeof(GPUSphere);
		sphereAdresses[sphere] = address;

		gpuSpheres.emplace_back(
			glm::vec4(sphere->center, sphere->radius),
			glm::vec4(sphere->center2, 0.0f),
			sphere->mat);

		return address;
	};

	auto getQuadAddress = [&](const Quad* quad) -> uint64_t {
		uint64_t address{0};

		if (const auto it = quadAdresses.find(quad); it != quadAdresses.end()) {
			address = it->second;
		}

		if (address == 0) {
			const auto index = static_cast<uint32_t>(gpuQuads.size());
			address = quadBaseAddress + index * sizeof(GPUQuad);
			quadAdresses[quad] = address;

			gpuQuads.emplace_back(
				glm::vec4(quad->Q, 0.0),
				glm::vec4(quad->u, 0.0),
				glm::vec4(quad->v, 0.0),
				glm::vec4(quad->n, 0.0),
				glm::vec4(quad->w, 0.0),
				glm::vec4(quad->area, quad->D, 0.0, 0.0),
				quad->mat);
		}

		if (quad->mat.type == MaterialType::DiffuseLight) {
			lightAddress = address;
		}

		return address;
	};

	auto getVolumeAddress = [&](const Volume* volume) -> uint64_t {
		if (const auto it = volumeAdresses.find(volume); it != volumeAdresses.end()) {
			return it->second;
		}

		const auto index = static_cast<uint32_t>(gpuVolumes.size());
		const uint64_t address = volumeBaseAddress + index * sizeof(GPUVolume);
		volumeAdresses[volume] = address;

		gpuVolumes.emplace_back(volume->mat, makeRef(volume->boundary), volume->negInvDensity);

		return address;
	};

	auto getTriangleAddress = [&](const Triangle* triangle) -> uint64_t {
		if (const auto it = triangleAdresses.find(triangle); it != triangleAdresses.end()) {
			return it->second;
		}

		const auto index = static_cast<uint32_t>(gpuTriangles.size());
		const uint64_t address = triangleBaseAddress + index * sizeof(GPUTriangle);
		triangleAdresses[triangle] = address;

		gpuTriangles.emplace_back(
						glm::vec4(triangle->v0, 0.0),
						glm::vec4(triangle->v1, 0.0),
						glm::vec4(triangle->v2, 0.0),
						triangle->mat);
		return address;
	};

	makeRef = [&](const std::shared_ptr<Hittable>& obj) -> HittableRef {
		if (const auto* bvh = dynamic_cast<BVHNode*>(obj.get())) {
			const uint32_t index = visit(*bvh);

			return {
				.address = bvhBaseAddress + index * sizeof(GPUBVHNode),
				.type = BVHType
			};
		}

		if (const auto* sphere = dynamic_cast<Sphere*>(obj.get())) {
			return {.address = getSphereAddress(sphere), .type = SphereType};
		}

		if (const auto* quad = dynamic_cast<Quad*>(obj.get())) {
			return {.address = getQuadAddress(quad), .type = QuadType};
		}

		if (const auto* volume = dynamic_cast<Volume*>(obj.get())) {
			return {.address = getVolumeAddress(volume), .type = VolumeType};
		}

		if (const auto* triangle = dynamic_cast<Triangle*>(obj.get())) {
			return {.address = getTriangleAddress(triangle), .type = TriangleType};
		}

		return {};
	};

	visit = [&](const BVHNode& node) -> uint32_t {
		const uint32_t index = gpuNodes.size();

		// Reserve the slot before processing children.
		gpuNodes.emplace_back();

		gpuNodes[index].bounds = node.bounds;
		gpuNodes[index].left = makeRef(node.left);
		gpuNodes[index].right = makeRef(node.right);

		return index;
	};

	visit(root);

	return gpuNodes;
}

uint64_t BVHNode::getLightAddress() {
	return lightAddress;
}

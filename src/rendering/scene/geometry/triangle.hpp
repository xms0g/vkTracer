#pragma once
#include <glm/glm.hpp>
#include "hittable.hpp"
#include "../acceleration/aabb.hpp"
#include "../material/material.hpp"

struct GPUTriangle {
	glm::vec4 v0;
	glm::vec4 v1;
	glm::vec4 v2;
	Material mat;
};

struct Triangle : Hittable {
	glm::vec3 v0;
	glm::vec3 v1;
	glm::vec3 v2;
	Material mat;

	Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, Material mat)
		: v0(v0), v1(v1), v2(v2), mat(mat) {
	}

	~Triangle() override = default;

	[[nodiscard]]
	AABB boundingBox() const override {
		const auto min = glm::min(v0, glm::min(v1, v2));
		const auto max = glm::max(v0, glm::max(v1, v2));

		return {min, max};
	}
};

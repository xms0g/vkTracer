#include "scene.hpp"
#include "quad.hpp"
#include "sphere.hpp"
#include "bvh.hpp"
#include "volume.hpp"

SceneData Scene::buildScene() {
	std::vector<std::shared_ptr<Hittable> > cornellBox;

	// Right
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(1.5f, -1.5f, -5.0f),
		glm::vec3(0.0f, 3.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, 3.0f),
		Material{
			.texture = {.color = glm::vec3(0.12f, 0.45f, 0.15f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian,
		}));
	// Left
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(-1.5f, -1.5f, -5.0f),
		glm::vec3(0.0f, 3.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, 3.0f),
		Material{
			.texture = {.color = glm::vec3(0.65f, 0.05f, 0.05f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian,
		}));
	// Floor
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(-1.5f, -1.5f, -5.0f),
		glm::vec3(3.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, 3.0f),
		Material{
			.texture = {.type = TextureType::Checker},
			.type = MaterialType::Lambertian,
		}));
	// Ceiling
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(1.5f, 1.5f, -2.0f),
		glm::vec3(-3.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, -3.0f),
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian,
		}));
	// Back
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(-1.5f, -1.5f, -5.0f),
		glm::vec3(3.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 3.0f, 0.0f),
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian,
		}));
	// Light
	cornellBox.emplace_back(std::make_shared<Quad>(
		glm::vec3(0.5f, 1.49f, -2.75f),
		glm::vec3(-1.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, -0.5f),
		Material{
			.texture = {.color = glm::vec3(7.0f), .type = TextureType::SolidColor},
			.type = MaterialType::DiffuseLight,
		}));

	// Tall left box resting on the floor (y = -1.5f)
	auto box = Quad::box(
		glm::vec3(-1.1f, -1.5f, -4.4f), // min corner (on floor, back-left)
		glm::vec3(-0.2f,  0.3f, -3.5f), // max corner (0.9 wide x 1.8 tall x 0.9 deep)
		15.0f,
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian});


	std::vector<std::shared_ptr<Hittable> > spheres;

	// Dielectric sphere
	spheres.emplace_back(std::make_shared<Sphere>(
		glm::vec3(0.75f, -0.95f, -2.75f),
		glm::vec3(0.0f),
		0.45f,
		Material{
			.type = MaterialType::Dielectric,
			.refractionIndex = 1.5f
		}));

	std::vector<std::shared_ptr<Hittable> > volumes;

	auto boundary = std::make_shared<Sphere>(
		glm::vec3(1.0f, -0.95f, -2.75f),
		glm::vec3(0.0f),
		0.55f,
		Material{});

	volumes.emplace_back(std::make_shared<Volume>(
		boundary,
		0.0f,
		Material{
			.texture = {.color = glm::vec3(0.8f), .type = TextureType::SolidColor},
			.type = MaterialType::Isotropic
		}));

	std::vector<std::shared_ptr<Hittable> > hittables = spheres;
	hittables.insert(hittables.end(), cornellBox.begin(), cornellBox.end());
	hittables.insert(hittables.end(), box.begin(), box.end());
	hittables.insert(hittables.end(), volumes.begin(), volumes.end());

	const auto bvh = std::make_shared<BVHNode>(hittables, 0, hittables.size());
	return {
		.bvh = bvh,
		.sphereCount = spheres.size() + 1,
		.quadCount = cornellBox.size() + box.size(),
		.volumeCount = volumes.size(),
		.bvhNodeCount = bvh->count(),
	};
}

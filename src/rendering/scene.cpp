#include "scene.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include "quad.hpp"
#include "triangle.hpp"
#include "sphere.hpp"
#include "bvh.hpp"
#include "volume.hpp"
#include "tol/tiny_obj_loader.h"
#include "../io/filesystem.hpp"

static std::vector<std::shared_ptr<Hittable> > loadModel(const std::string_view path,
                                                         const glm::mat4& model,
                                                         const Material& mat) {
	tinyobj::attrib_t attrib;
	std::string warn, err;
	std::vector<tinyobj::shape_t> shapes;
	std::vector<tinyobj::material_t> materials;
	std::vector<std::shared_ptr<Hittable> > triangles;

	if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.data())) {
		throw std::runtime_error(warn + err);
	}

	auto transform = [model](const glm::vec3& p) -> glm::vec3 {
		const glm::vec4 world = model * glm::vec4(p, 1.0f);
		return glm::vec3(world) / world.w;
	};

	for (const auto& shape: shapes) {
		size_t indexOffset = 0;

		for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); ++f) {
			size_t fv = shape.mesh.num_face_vertices[f];

			if (fv != 3) {
				indexOffset += fv;
				continue;
			}

			glm::vec3 vertices[3];

			for (size_t i = 0; i < 3; i++) {
				const auto& index = shape.mesh.indices[indexOffset + i];

				int vi = index.vertex_index;

				vertices[i] = transform(
					glm::vec3(
						attrib.vertices[3 * vi + 0],
						attrib.vertices[3 * vi + 1],
						attrib.vertices[3 * vi + 2]
					));
			}

			triangles.push_back(std::make_shared<Triangle>(vertices[0], vertices[1], vertices[2], mat));
			indexOffset += fv;
		}
	}

	return triangles;
}

SceneData Scene::box() {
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
			.type = MaterialType::Metal,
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
		glm::vec3(0.3f, 1.49f, -3.5f),
		glm::vec3(-0.7f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, -0.5f),
		Material{
			.texture = {.color = glm::vec3(15.0f), .type = TextureType::SolidColor},
			.type = MaterialType::DiffuseLight,
		}));

	// Tall left box resting on the floor (y = -1.5f)
	auto box = Quad::box(
		glm::vec3(-1.1f, -1.5f, -4.4f), // min corner (on floor, back-left)
		glm::vec3(-0.2f, 0.3f, -3.5f), // max corner (0.9 wide x 1.8 tall x 0.9 deep)
		20.0f,
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian
		});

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
		0.0f,
		Material{});

	volumes.emplace_back(std::make_shared<Volume>(
		boundary,
		0.0f,
		Material{
			.texture = {.color = glm::vec3(0.8f), .type = TextureType::SolidColor},
			.type = MaterialType::Isotropic
		}));

	glm::mat4 model(1.0f);
	model = glm::translate(model, glm::vec3(0.2f, -0.9f, -2.5f));
	model = glm::rotate(model, glm::radians(25.0f), glm::vec3(0, 1, 0));
	model = glm::scale(model, glm::vec3(0.3f));

	std::vector<std::shared_ptr<Hittable> > modelVertices = {
		std::make_shared<Triangle>(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f), Material{
			                           .texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			                           .type = MaterialType::Lambertian
		                           })
	};

	std::vector<std::shared_ptr<Hittable> > hittables = spheres;
	hittables.insert(hittables.end(), cornellBox.begin(), cornellBox.end());
	hittables.insert(hittables.end(), box.begin(), box.end());
	hittables.insert(hittables.end(), volumes.begin(), volumes.end());
	hittables.insert(hittables.end(), modelVertices.begin(), modelVertices.end());

	const auto bvh = std::make_shared<BVHNode>(hittables, 0, hittables.size());
	return {
		.bvh = bvh,
		.sphereCount = spheres.size(),
		.quadCount = cornellBox.size() + box.size(),
		.volumeCount = volumes.size(),
		.triangleCount = modelVertices.size(),
	};
}

SceneData Scene::teapot() {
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
		glm::vec3(0.3f, 1.49f, -3.5f),
		glm::vec3(-0.7f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, -0.5f),
		Material{
			.texture = {.color = glm::vec3(15.0f), .type = TextureType::SolidColor},
			.type = MaterialType::DiffuseLight,
		}));

	std::vector<std::shared_ptr<Hittable> > spheres;

	std::vector<std::shared_ptr<Hittable> > volumes;

	auto boundary = std::make_shared<Sphere>(
		glm::vec3(1.0f, -0.95f, -2.75f),
		glm::vec3(0.0f),
		0.0f,
		Material{});

	spheres.emplace_back(boundary);

	volumes.emplace_back(std::make_shared<Volume>(
		boundary,
		0.0f,
		Material{
			.texture = {.color = glm::vec3(0.8f), .type = TextureType::SolidColor},
			.type = MaterialType::Isotropic
		}));

	glm::mat4 model(1.0f);
	model = glm::translate(model, glm::vec3(0.5f, -1.4f, -3.0f));
	model = glm::rotate(model, glm::radians(0.0f), glm::vec3(0, 1, 0));
	model = glm::scale(model, glm::vec3(0.3f));

	std::vector<std::shared_ptr<Hittable> > modelVertices =
			loadModel(
				fs::path("assets/teapot.obj"),
				model,
				Material{
					.texture = {.color = glm::vec3(0.73f, 0.34f, 0.54f), .type = TextureType::SolidColor},
					.type = MaterialType::Lambertian,
				});

	auto box = Quad::box(
		glm::vec3(-1.1f, -1.5f, -4.4f), // min corner (on floor, back-left)
		glm::vec3(-0.2f, 0.3f, -3.5f), // max corner (0.9 wide x 1.8 tall x 0.9 deep)
		20.0f,
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian
		});

	std::vector<std::shared_ptr<Hittable> > hittables = spheres;
	hittables.insert(hittables.end(), cornellBox.begin(), cornellBox.end());
	hittables.insert(hittables.end(), box.begin(), box.end());
	hittables.insert(hittables.end(), volumes.begin(), volumes.end());
	hittables.insert(hittables.end(), modelVertices.begin(), modelVertices.end());

	const auto bvh = std::make_shared<BVHNode>(hittables, 0, hittables.size());
	return {
		.bvh = bvh,
		.sphereCount = spheres.size(),
		.quadCount = cornellBox.size() + box.size(),
		.volumeCount = volumes.size(),
		.triangleCount = modelVertices.size(),
	};
}

SceneData Scene::suzanne() {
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
		glm::vec3(0.3f, 1.49f, -3.5f),
		glm::vec3(-0.7f, 0.0f, 0.0f),
		glm::vec3(0.0f, 0.0f, -0.5f),
		Material{
			.texture = {.color = glm::vec3(15.0f), .type = TextureType::SolidColor},
			.type = MaterialType::DiffuseLight,
		}));

	std::vector<std::shared_ptr<Hittable> > spheres;

	std::vector<std::shared_ptr<Hittable> > volumes;

	auto boundary = std::make_shared<Sphere>(
		glm::vec3(1.0f, -0.95f, -2.75f),
		glm::vec3(0.0f),
		0.0f,
		Material{});

	spheres.emplace_back(boundary);

	volumes.emplace_back(std::make_shared<Volume>(
		boundary,
		0.0f,
		Material{
			.texture = {.color = glm::vec3(0.8f), .type = TextureType::SolidColor},
			.type = MaterialType::Isotropic
		}));

	glm::mat4 model(1.0f);
	model = glm::translate(model, glm::vec3(1.8f, -2.7f, -3.9f));
	model = glm::rotate(model, glm::radians(10.0f), glm::vec3(0, 1, 0));
	model = glm::rotate(model, glm::radians(10.0f), glm::vec3(0, 0, 1));
	model = glm::rotate(model, glm::radians(-45.0f), glm::vec3(1, 0, 0));
	model = glm::scale(model, glm::vec3(0.5f));

	std::vector<std::shared_ptr<Hittable> > modelVertices =
			loadModel(
				fs::path("assets/suzanne.obj"),
				model,
				Material{
					.type = MaterialType::Dielectric,
					.refractionIndex = 1.5f
				});

	auto box = Quad::box(
		glm::vec3(-1.1f, -1.5f, -4.4f), // min corner (on floor, back-left)
		glm::vec3(-0.2f, 0.3f, -3.5f), // max corner (0.9 wide x 1.8 tall x 0.9 deep)
		20.0f,
		Material{
			.texture = {.color = glm::vec3(0.73f), .type = TextureType::SolidColor},
			.type = MaterialType::Lambertian
		});

	std::vector<std::shared_ptr<Hittable> > hittables = spheres;
	hittables.insert(hittables.end(), cornellBox.begin(), cornellBox.end());
	hittables.insert(hittables.end(), box.begin(), box.end());
	hittables.insert(hittables.end(), volumes.begin(), volumes.end());
	hittables.insert(hittables.end(), modelVertices.begin(), modelVertices.end());

	const auto bvh = std::make_shared<BVHNode>(hittables, 0, hittables.size());
	return {
		.bvh = bvh,
		.sphereCount = spheres.size(),
		.quadCount = cornellBox.size() + box.size(),
		.volumeCount = volumes.size(),
		.triangleCount = modelVertices.size(),
	};
}

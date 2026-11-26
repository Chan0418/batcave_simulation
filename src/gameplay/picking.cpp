// picking.cpp
#include "picking.hpp"
#include <glm/gtc/matrix_inverse.hpp>

Ray screenToWorldRay(float mouseX, float mouseY, int windowWidth, int windowHeight,
	const glm::mat4& view, const glm::mat4& projection) {
	// Normalize device coordinates
	float x = (2.0f * mouseX) / windowWidth - 1.0f;
	float y = 1.0f - (2.0f * mouseY) / windowHeight;
	glm::vec4 rayClip(x, y, -1.0f, 1.0f);

	// Eye space
	glm::vec4 rayEye = glm::inverse(projection) * rayClip;
	rayEye.z = -1.0f; rayEye.w = 0.0f;

	// World space
	glm::vec3 rayWorld = glm::vec3(glm::inverse(view) * rayEye);
	rayWorld = glm::normalize(rayWorld);

	return { glm::vec3(0.0f), rayWorld };
}

bool rayIntersectsAABB(const Ray& ray, const BoundingBox& box, float& t) {
	glm::vec3 invDir = 1.0f / ray.direction;
	glm::vec3 t1 = (box.min - ray.origin) * invDir;
	glm::vec3 t2 = (box.max - ray.origin) * invDir;
	glm::vec3 tMin = glm::min(t1, t2);
	glm::vec3 tMax = glm::max(t1, t2);
	float tNear = glm::max(glm::max(tMin.x, tMin.y), tMin.z);
	float tFar = glm::min(glm::min(tMax.x, tMax.y), tMax.z);
	if (tNear <= tFar && tFar >= 0) {
		t = tNear;
		return true;
	}
	return false;
}

BoundingBox transformBounds(const BoundingBox& local, const glm::mat4& transform) {
	const glm::vec3 first(transform * glm::vec4(local.min, 1.0f));
	BoundingBox world(first, first);
	for (unsigned int corner = 1; corner < 8; ++corner) {
		const glm::vec4 point(
			corner & 1 ? local.max.x : local.min.x,
			corner & 2 ? local.max.y : local.min.y,
			corner & 4 ? local.max.z : local.min.z,
			1.0f);
		const glm::vec3 transformed(transform * point);
		world.min = glm::min(world.min, transformed);
		world.max = glm::max(world.max, transformed);
	}
	return world;
}

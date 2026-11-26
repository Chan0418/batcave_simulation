// Reconstructed from recovered implementation and call sites.
#pragma once
#include "cameraCollision.hpp"

struct Ray {
	glm::vec3 origin;
	glm::vec3 direction;
};

Ray screenToWorldRay(float mouseX, float mouseY, int windowWidth, int windowHeight,
	const glm::mat4& view, const glm::mat4& projection);
bool rayIntersectsAABB(const Ray& ray, const BoundingBox& box, float& t);
BoundingBox transformBounds(const BoundingBox& local, const glm::mat4& transform);

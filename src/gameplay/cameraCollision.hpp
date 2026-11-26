// Reconstructed from recovered implementation and call sites.
#pragma once
#include <glm/glm.hpp>
#include <vector>

struct BoundingBox {
	glm::vec3 min{0.0f};
	glm::vec3 max{0.0f};

	BoundingBox() = default;
	BoundingBox(const glm::vec3& minimum, const glm::vec3& maximum)
		: min(minimum), max(maximum) {}

	glm::vec3 center() const { return (min + max) * 0.5f; }
	glm::vec3 size() const { return max - min; }
	bool intersects(const BoundingBox& other) const {
		return min.x <= other.max.x && max.x >= other.min.x
			&& min.y <= other.max.y && max.y >= other.min.y
			&& min.z <= other.max.z && max.z >= other.min.z;
	}
};

bool checkCameraCollision(const glm::vec3& camPos, float radius,
	const std::vector<BoundingBox>& obstacles);

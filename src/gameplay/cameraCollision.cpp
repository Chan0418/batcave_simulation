#include "cameraCollision.hpp"
#include <glm/glm.hpp>

bool checkCameraCollision(const glm::vec3& camPos, float radius, const std::vector<BoundingBox>& obstacles) {
	float radius2 = radius * radius;
	for (const auto& box : obstacles) {
		glm::vec3 closest(
			glm::clamp(camPos.x, box.min.x, box.max.x),
			glm::clamp(camPos.y, box.min.y, box.max.y),
			glm::clamp(camPos.z, box.min.z, box.max.z)
		);
		glm::vec3 diff = camPos - closest;
		float dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
		if (dist2 <= radius2) {
			return true;
		}
	}
	return false;
}

// octree.cpp
#include "octree.hpp"
#include <algorithm>
#include <glm/glm.hpp>

// Construct an octree node with a given bounding box and depth level
Octree::Octree(const BoundingBox& b, int d) : bounds(b), depth(d) {}

// Remove all objects and children, resetting the node to an empty leaf
void Octree::clear() {
	objects.clear();
	objectBounds.clear();
	children.clear();
	isLeaf = true;
}

// Insert an object into the octree using its index and bounding box
void Octree::insert(int objIndex, const BoundingBox& objBounds) {
	// Stop subdividing at maximum depth; store object in current node
	if (depth >= MAX_DEPTH) {
		objects.push_back(objIndex);
		objectBounds.push_back(objBounds);
		return;
	}

	// Subdivide if this leaf is full
	if (isLeaf && objects.size() >= MAX_OBJECTS) {
		subdivide();
		// Move existing objects to children
		std::vector<int> oldObjects = std::move(objects);
		std::vector<BoundingBox> oldBounds = std::move(objectBounds);
		objects.clear();
		objectBounds.clear();

		for (size_t i = 0; i < oldObjects.size(); ++i) {
			insert(oldObjects[i], oldBounds[i]);
		}
	}

	// If still a leaf, store the object here
	if (isLeaf) {
		objects.push_back(objIndex);
		objectBounds.push_back(objBounds);
		return;
	}

	// Attempt to place object in a child node
	int idx = getIndex(objBounds);
	if (idx != -1) {
		children[idx]->insert(objIndex, objBounds);
	}
	else {
		// Object spans multiple children; store in current node
		objects.push_back(objIndex);
		objectBounds.push_back(objBounds);
	}
}

// Determine which child octant fully contains the given bounding box
int Octree::getIndex(const BoundingBox& objBounds) {
	glm::vec3 center = bounds.center();
	glm::vec3 halfSize = bounds.size() * 0.5f;

	bool inLeft = (objBounds.max.x <= center.x);
	bool inRight = (objBounds.min.x >= center.x);
	bool inBottom = (objBounds.max.y <= center.y);
	bool inTop = (objBounds.min.y >= center.y);
	bool inBack = (objBounds.max.z <= center.z);
	bool inFront = (objBounds.min.z >= center.z);

	// If the object crosses any dividing plane, it cannot fit in a single child
	if ((!inLeft && !inRight) || (!inBottom && !inTop) || (!inBack && !inFront)) {
		return -1;
	}

	// Encode octant index from spatial position
	int x = inRight ? 1 : 0;
	int y = inTop ? 1 : 0;
	int z = inFront ? 1 : 0;
	return x + 2 * y + 4 * z;
}

// Subdivide this node into eight octants
void Octree::subdivide() {
	glm::vec3 center = bounds.center();
	glm::vec3 min = bounds.min;
	glm::vec3 max = bounds.max;

	children.clear();
	children.reserve(8);

	// Create children in standard octree order: -x,-y,-z to +x,+y,+z
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(min.x, min.y, min.z), glm::vec3(center.x, center.y, center.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(center.x, min.y, min.z), glm::vec3(max.x, center.y, center.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(min.x, center.y, min.z), glm::vec3(center.x, max.y, center.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(center.x, center.y, min.z), glm::vec3(max.x, max.y, center.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(min.x, min.y, center.z), glm::vec3(center.x, center.y, max.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(center.x, min.y, center.z), glm::vec3(max.x, center.y, max.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(min.x, center.y, center.z), glm::vec3(center.x, max.y, max.z))));
	children.emplace_back(std::make_unique<Octree>(BoundingBox(glm::vec3(center.x, center.y, center.z), glm::vec3(max.x, max.y, max.z))));

	isLeaf = false;
}

// Collect all object indices whose bounding boxes intersect the given view volume
void Octree::queryVisible(const BoundingBox& viewBounds, std::vector<int>& visible) const {
	// Skip this node if it does not intersect the view
	if (!bounds.intersects(viewBounds))
		return;

	if (isLeaf) {
		// Add all objects in this leaf
		visible.insert(visible.end(), objects.begin(), objects.end());
	}
	else {
		// Recurse into children
		for (const auto& child : children) {
			child->queryVisible(viewBounds, visible);
		}
	}
}

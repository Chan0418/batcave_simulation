// Reconstructed from recovered implementation and call sites.
#pragma once
#include <memory>
#include <vector>
#include "cameraCollision.hpp"

class Octree {
public:
	explicit Octree(const BoundingBox& b, int d = 0);
	void clear();
	void insert(int objIndex, const BoundingBox& objBounds);
	void queryVisible(const BoundingBox& viewBounds, std::vector<int>& visible) const;

private:
	int getIndex(const BoundingBox& objBounds);
	void subdivide();

	// The original thresholds were absent from the recovered source.
	static constexpr int MAX_DEPTH = 5;
	static constexpr int MAX_OBJECTS = 8;

	BoundingBox bounds;
	int depth;
	bool isLeaf = true;
	std::vector<int> objects;
	std::vector<BoundingBox> objectBounds;
	std::vector<std::unique_ptr<Octree>> children;
};

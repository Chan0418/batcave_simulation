// Reconstructed from recovered implementation and call sites.
#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>
#include "cameraCollision.hpp"

class Shader;

struct GeometryData {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
};

class Geometry {
public:
	void init(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);
	void render();
	void cleanup();

private:
	GLuint VAO = 0;
	GLuint VBO = 0;
	GLuint EBO = 0;
	GLsizei indexCount = 0;
};

void extrudeAlongNormals(std::vector<float>& vertices, float amount);
void computeTangentsForGeometry(std::vector<float>& vertices,
	const std::vector<unsigned int>& indices);
glm::vec3 computeNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3);
void addCircle(GeometryData& data, float radius, float x, float y, float z,
	float uScale, float vScale, bool flipNormals, float uvScale = 1.0f);
void addBox(GeometryData& data, const glm::vec3& center, const glm::vec3& size, float uvScale);
void addCylinder(GeometryData& data, float radius, float x, float y, float z,
	float height, int segments, float uvScale, bool generateCaps);
void addCone(GeometryData& data, float radius, float height, int segments, float uvScale,
	bool generateBase);
void addRing(GeometryData& data, float outerRadius, float innerRadius, int segments,
	float uvScale, bool flipNormals);
void addSphere(GeometryData& data, float radius, int hSegments, int vSegments, float uvScale);

Geometry createCube(float width, float height, float depth, float uvScale = 1.0f);
Geometry createCube(float size, float uvScale = 1.0f);
Geometry createCylinder(float radius, float height, int segments, float uvScale, bool generateCaps);
Geometry createCircle(float radius, float uvScale, bool flipNormals);
Geometry createCone(float radius, float height, int segments, float uvScale, bool generateBase);
Geometry createRing(float outerRadius, float innerRadius, int segments, float uvScale,
	bool flipNormals);
Geometry createSphere(float radius, int hSegments, int vSegments, float uvScale);
Geometry createSphereLOD(float radius, int hSeg, int vSeg, float uvScale);

struct SurfaceMaps {
	GLuint normal = 0;
	GLuint occlusion = 0;
	GLuint roughness = 0;
	GLuint metalness = 0;
	GLuint specular = 0;
};

struct PropInstance {
	Geometry geometry;
	glm::vec3 position;
	glm::vec3 scale;
	glm::quat rotation;
	std::string name;
	int parentId;
	GLuint textureID;
	bool isAnimated;
	GLuint normalTextureID = 0;
	SurfaceMaps surfaceMaps;
	GLuint emissionTextureID = 0;
	BoundingBox bounds;
	bool hasCustomBounds = false;
	std::vector<Geometry> lodMeshes;
	std::vector<float> lodDistances;
};

class PropSystem {
public:
	std::vector<PropInstance> props;
	std::vector<glm::mat4> worldTransforms;

	// Index of the currently selected prop for wireframe highlighting
	int selectedPropIndex = -1;

	PropInstance& addProp(const std::string& name, Geometry&& geo, const glm::vec3& pos,
		const glm::vec3& scl = glm::vec3(1.0f),
		const glm::quat& rot = glm::quat(1.0f, 0.0f, 0.0f, 0.0f), int parentId = -1);
	void updateTransforms();
	void renderAll(Shader& shader, float time, GLuint whiteTex, GLuint flatNormal,
		GLuint blackTex, const glm::vec3& cameraPos);
	void renderSubset(const std::vector<int>& indices, Shader& shader, float time,
		GLuint albedoTex, GLuint normalTex, GLuint aoTex);
};

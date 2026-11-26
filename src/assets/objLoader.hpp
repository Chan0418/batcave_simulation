// Reconstructed from recovered implementation and call sites.
#pragma once
#include <GL/glew.h>
#include <cstddef>
#include <string>
#include <vector>
#include "geometry.hpp"

struct Material {
	std::string name;
	std::string diffuseTexPath;
	GLuint textureID = 0;
};

struct MaterialGroup {
	std::string materialName;
	int materialIndex = -1;
	std::size_t startIndex = 0;
	std::size_t count = 0;
};

class ModelLoader {
public:
	ModelLoader();
	~ModelLoader();
	bool LoadModel(const std::string& filename, bool flipUVs);
	void Draw(GLuint fallbackTexture = 0);
	void Cleanup();

	std::vector<Material> materials;

private:
	int FindMaterialIndex(const std::string& name);
	bool LoadMTL(const std::string& basePath, const std::string& filename);
	bool LoadTextureForMaterial(Material& mat, const std::string& basePath);

	GLuint VAO;
	GLuint VBO;
	std::vector<float> vertices;
	std::vector<MaterialGroup> materialGroups;
};

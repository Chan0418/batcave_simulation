// objLoader.cpp
#include "objLoader.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <algorithm>
#include <filesystem>
#include "texture.hpp"

ModelLoader::ModelLoader() : VAO(0), VBO(0) {}

ModelLoader::~ModelLoader() {
	Cleanup();
}

// Release OpenGL resources and textures owned by this model
void ModelLoader::Cleanup() {
	if (VAO) glDeleteVertexArrays(1, &VAO);
	if (VBO) glDeleteBuffers(1, &VBO);
	for (auto& mat : materials) {
		if (mat.textureID) {
			glDeleteTextures(1, &mat.textureID);
			mat.textureID = 0;
		}
	}
}

// Find material by name and return its index in the materials list
int ModelLoader::FindMaterialIndex(const std::string& name) {
	for (int i = 0; i < materials.size(); ++i) {
		if (materials[i].name == name) {
			return i;
		}
	}
	return -1;
}

// Load a Wavefront OBJ file and optionally flip UV coordinates vertically
bool ModelLoader::LoadModel(const std::string& filename, bool flipUVs) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		std::cerr << "Failed to open OBJ: " << filename << std::endl;
		return false;
	}

	auto basePath = std::filesystem::path(filename).parent_path();
	if (basePath.empty()) basePath = ".";

	// First pass: look for an associated MTL file
	std::string line, mtlFile;
	while (std::getline(file, line)) {
		std::istringstream iss(line);
		std::string token;
		if (iss >> token && token == "mtllib" && iss >> mtlFile) {
			LoadMTL(basePath.string(), mtlFile);
			break;
		}
	}

	// Rewind file for full parsing
	file.clear();
	file.seekg(0);

	std::vector<glm::vec3> tempPositions, tempNormals;
	std::vector<glm::vec2> tempTexCoords;

	std::string currentMtl;
	int currentMatIdx = -1;
	MaterialGroup* currentGroup = nullptr;

	while (std::getline(file, line)) {
		std::istringstream iss(line);
		std::string token;
		iss >> token;

		if (token == "mtllib") continue; // Already processed
		else if (token == "usemtl") {
			std::getline(iss >> std::ws, currentMtl);
			currentMatIdx = FindMaterialIndex(currentMtl);

			// Start a new material group
			materialGroups.emplace_back();
			currentGroup = &materialGroups.back();
			currentGroup->materialName = currentMtl;
			currentGroup->materialIndex = currentMatIdx;
			currentGroup->startIndex = vertices.size();
		}
		else if (token == "v") {
			glm::vec3 v; iss >> v.x >> v.y >> v.z; tempPositions.push_back(v);
		}
		else if (token == "vt") {
			glm::vec2 vt; iss >> vt.x >> vt.y;

			// Flip UVs vertically if requested (OpenGL vs. OBJ convention)
			if (flipUVs) {
				vt.y = 1.0f - vt.y;
			}

			// Clamp UVs to valid [0,1] range
			vt.x = std::clamp(vt.x, 0.0f, 1.0f);
			vt.y = std::clamp(vt.y, 0.0f, 1.0f);
			tempTexCoords.push_back(vt);
		}
		else if (token == "vn") {
			glm::vec3 vn; iss >> vn.x >> vn.y >> vn.z; tempNormals.push_back(vn);
		}
		else if (token == "f" && !line.empty()) {
			// Ensure there's a material group active
			if (!currentGroup) {
				materialGroups.emplace_back();
				currentGroup = &materialGroups.back();
				currentGroup->materialName = "default";
				currentGroup->materialIndex = -1;
				currentGroup->startIndex = vertices.size();
			}

			// Parse face vertex indices
			std::vector<std::string> faceTokens;
			std::string ft;
			while (iss >> ft) {
				faceTokens.push_back(ft);
			}

			if (faceTokens.size() < 3) continue;

			// Helper to parse a single vertex reference (v/vt/vn)
			auto parseVertex = [&](const std::string& fv) -> std::tuple<glm::vec3, glm::vec3, glm::vec2> {
				std::istringstream fvs(fv);
				auto readIndex = [&](std::size_t size) {
					std::string part;
					std::getline(fvs, part, '/');
					int index = 0;
					std::istringstream(part) >> index;
					return index < 0 ? static_cast<int>(size) + index + 1 : index;
					};
				const int vIdx = readIndex(tempPositions.size());
				const int vtIdx = readIndex(tempTexCoords.size());
				const int vnIdx = readIndex(tempNormals.size());
				glm::vec3 pos = (vIdx > 0 && vIdx <= (int)tempPositions.size()) ? tempPositions[vIdx - 1] : glm::vec3(0);
				glm::vec3 norm = (vnIdx > 0 && vnIdx <= (int)tempNormals.size()) ? tempNormals[vnIdx - 1] : glm::vec3(0, 0, 1);
				glm::vec2 tex = (vtIdx > 0 && vtIdx <= (int)tempTexCoords.size()) ? tempTexCoords[vtIdx - 1] : glm::vec2(0);

				return std::make_tuple(pos, norm, tex);
				};

			// Triangulate polygon using fan from first vertex
			auto [v0, n0, t0] = parseVertex(faceTokens[0]);
			for (int i = 1; i < (int)faceTokens.size() - 1; ++i) {
				auto [v1, n1, t1] = parseVertex(faceTokens[i]);
				auto [v2, n2, t2] = parseVertex(faceTokens[i + 1]);

				// Append triangle vertices in 11-float format: pos(3) + normal(3) + uv(2) + tangent(3)
				vertices.insert(vertices.end(), { v0.x, v0.y, v0.z, n0.x, n0.y, n0.z, t0.x, t0.y, 0.0f, 0.0f, 1.0f });
				vertices.insert(vertices.end(), { v1.x, v1.y, v1.z, n1.x, n1.y, n1.z, t1.x, t1.y, 0.0f, 0.0f, 1.0f });
				vertices.insert(vertices.end(), { v2.x, v2.y, v2.z, n2.x, n2.y, n2.z, t2.x, t2.y, 0.0f, 0.0f, 1.0f });
			}

			// Update vertex count for current material group
			if (currentGroup) {
				currentGroup->count = vertices.size() - currentGroup->startIndex;
			}
		}
	}

	// Compute tangent vectors for normal mapping
	computeTangentsForGeometry(vertices, {});

	// Upload vertex data to GPU
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	// Define vertex attribute layout matching shader expectations
	int stride = 11 * sizeof(float);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
	glEnableVertexAttribArray(3);

	glBindVertexArray(0);

	std::cout << "Loaded: " << filename
		<< " | " << vertices.size() / 11 << " vertices"
		<< " | " << materialGroups.size() << " materials\n";

	return true;
}

// Load material definitions from an MTL file
bool ModelLoader::LoadMTL(const std::string& basePath, const std::string& filename) {
	auto fullPath = std::filesystem::path(basePath) / filename;
	std::ifstream file(fullPath);
	if (!file.is_open()) {
		std::cerr << "MTL not found: " << fullPath << std::endl;
		return false;
	}

	Material currentMat;
	glm::vec3 diffuse(0.8f);
	auto finishMaterial = [&] {
		if (currentMat.name.empty()) return;
		if (!currentMat.textureID) {
			const auto color = glm::clamp(diffuse, 0.0f, 1.0f) * 255.0f;
			const unsigned char pixel[] = { static_cast<unsigned char>(color.r),
				static_cast<unsigned char>(color.g), static_cast<unsigned char>(color.b), 255 };
			glGenTextures(1, &currentMat.textureID);
			glBindTexture(GL_TEXTURE_2D, currentMat.textureID);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		}
		materials.push_back(currentMat);
		};
	std::string line;

	while (std::getline(file, line)) {
		std::istringstream iss(line);
		std::string token;
		iss >> token;

		if (token == "newmtl") {
			finishMaterial();
			std::getline(iss >> std::ws, currentMat.name);
			currentMat.diffuseTexPath.clear();
			currentMat.textureID = 0;
			diffuse = glm::vec3(0.8f);
		}
		else if (token == "Kd") {
			iss >> diffuse.r >> diffuse.g >> diffuse.b;
		}
		else if (token == "map_Kd" && !currentMat.name.empty()) {
			std::getline(iss >> std::ws, currentMat.diffuseTexPath);
			LoadTextureForMaterial(currentMat, basePath);
		}
	}

	finishMaterial();
	return true;
}

// Load and configure the diffuse texture for a material
bool ModelLoader::LoadTextureForMaterial(Material& mat, const std::string& basePath) {
	if (mat.diffuseTexPath.empty()) return false;

	auto path = std::filesystem::path(basePath) / mat.diffuseTexPath;
	mat.textureID = ::LoadTexture(path.string().c_str(), true);

	if (mat.textureID) {
		glBindTexture(GL_TEXTURE_2D, mat.textureID);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindTexture(GL_TEXTURE_2D, 0);
		return true;
	}

	std::cerr << "Texture failed to load: " << path << std::endl;
	return false;
}

void ModelLoader::Draw(GLuint fallbackTexture) {
	if (vertices.empty()) return;
	glBindVertexArray(VAO);
	constexpr std::size_t stride = 11;
	if (!fallbackTexture) {
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / stride));
	}
	else {
		glActiveTexture(GL_TEXTURE0);
		for (const auto& group : materialGroups) {
			GLuint texture = fallbackTexture;
			if (group.materialIndex >= 0 && materials[group.materialIndex].textureID)
				texture = materials[group.materialIndex].textureID;
			glBindTexture(GL_TEXTURE_2D, texture);
			glDrawArrays(GL_TRIANGLES, static_cast<GLint>(group.startIndex / stride),
				static_cast<GLsizei>(group.count / stride));
		}
	}
	glBindVertexArray(0);
}

// Reconstructed from recovered implementation and call sites.
#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <vector>

class Skybox {
public:
	explicit Skybox(const std::vector<std::string>& faces);
	~Skybox();
	void render(GLuint shaderID, const glm::mat4& view, const glm::mat4& projection);

private:
	GLuint cubeMap = 0;
	GLuint VAO = 0;
	GLuint VBO = 0;
};

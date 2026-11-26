// Reconstructed from recovered implementation and call sites.
#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>

class Shader {
public:
	unsigned int ID = 0;

	Shader(const std::string& vertexSource, const std::string& fragmentSource);
	Shader(const char* vertexPath, const char* fragmentPath);
	void Use();
	void SetBool(const std::string& name, bool value) const;
	void SetInt(const std::string& name, int value) const;
	void SetFloat(const std::string& name, float value) const;
	void SetVec3(const std::string& name, const glm::vec3& value) const;
	void SetVec3(const std::string& name, float x, float y, float z) const;
	void SetMat4(const std::string& name, const glm::mat4& mat) const;

private:
	void CheckCompileErrors(unsigned int shader, const std::string& type);
};

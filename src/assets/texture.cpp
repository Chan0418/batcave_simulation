// texture.cpp
#include "texture.hpp"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <iostream>

// Load a 2D texture from file with optional vertical flipping
unsigned int LoadTexture(const char* filename, bool flipVertically) {
	unsigned int textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	// Set texture wrapping and filtering modes
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	if (GLEW_EXT_texture_filter_anisotropic) {
		GLfloat maxAnisotropy = 1.0f;
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT,
			maxAnisotropy < 8.0f ? maxAnisotropy : 8.0f);
	}

	// Configure STB image loader to flip image vertically if needed
	stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);

	int width, height, nrChannels;
	unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, STBI_rgb_alpha);
	if (!data) {
		std::cerr << "Failed to load texture: " << filename << std::endl;
		glDeleteTextures(1, &textureID);
		return 0;
	}

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);
	const char* flipStatus = flipVertically ? " [FLIPPED]" : " [NORMAL]";
	std::cout << "Texture loaded: " << filename << " (" << width << "x" << height << ")" << flipStatus << std::endl;

	// Free CPU-side image data after upload to GPU
	stbi_image_free(data);

	// Unbind texture to avoid unintended modifications
	glBindTexture(GL_TEXTURE_2D, 0);
	return textureID;
}

// Release GPU texture resource
void CleanupTexture(unsigned int textureID) {
	if (textureID) {
		glDeleteTextures(1, &textureID);
	}
}

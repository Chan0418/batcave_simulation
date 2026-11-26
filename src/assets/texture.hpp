// Reconstructed from recovered implementation and call sites.
#pragma once
#include <GL/glew.h>

unsigned int LoadTexture(const char* filename, bool flipVertically);
void CleanupTexture(unsigned int textureID);

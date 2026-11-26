#ifndef SCENE_H
#define SCENE_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include "geometry.hpp"
#include "cameraCollision.hpp"

void BuildBatcave(PropSystem& cave, GLuint wallTex, GLuint structureTex, GLuint waterTex, GLuint punchingBagTex, GLuint tableTopTex, GLuint crateTex, GLuint whiteTex, GLuint blackTex);

#endif

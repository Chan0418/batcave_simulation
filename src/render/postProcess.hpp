// postProcess.h
#ifndef POSTPROCESS_H
#define POSTPROCESS_H

#include <GL/glew.h>

// Manages HDR rendering and final tone-mapped output to screen
class PostProcess {
public:
	// Construct post-processing system with given resolution
	PostProcess(unsigned int width, unsigned int height);
	~PostProcess();

	// Begin rendering scene to HDR framebuffer
	void beginRender();

	// End HDR rendering and apply tone mapping to screen
	void endRender(GLuint compositeShader);

	// Render fullscreen quad (used internally by endRender)
	void renderQuad();

	// Accessors for framebuffer data
	unsigned int getWidth() const { return width; }
	unsigned int getHeight() const { return height; }
	GLuint getHDRColorBuffer() const { return colorBuffer; }

private:
	unsigned int width;
	unsigned int height;

	// HDR framebuffer and attachments
	GLuint hdrFBO;
	GLuint colorBuffer;   // GL_RGB16F texture
	GLuint depthBuffer;   // Depth texture

	// Fullscreen quad for final blit
	GLuint quadVAO;
	GLuint quadVBO;
};

#endif // POSTPROCESS_H

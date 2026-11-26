#include "batcaveApp.hpp"

#include "cameraCollision.hpp"
#include "geometry.hpp"
#include "objLoader.hpp"
#include "octree.hpp"
#include "picking.hpp"
#include "scene.hpp"
#include "shader.hpp"
#include "texture.hpp"
#include "ui.hpp"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cfloat>
#include <iostream>
#include <utility>

namespace {
	// Window dimensions for rendering and UI layout
	constexpr unsigned int windowWidth = 800;
	constexpr unsigned int windowHeight = 600;

	// Camera state: position, viewing direction, and up vector
	glm::vec3 cameraPos = glm::vec3(0.0f, 2.0f, 10.0f);
	glm::vec3 cameraFront = glm::normalize(glm::vec3(0.0f, 0.0f, -1.0f));
	glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

	// Scene container for all interactive and static 3D objects
	PropSystem propCave;

	// Mouse tracking state for first cursor entry
	bool firstMouse = true;
	float yaw = -90.0f;        // Horizontal camera rotation in degrees
	float pitch = 0.0f;        // Vertical camera rotation in degrees
	float lastX = windowWidth / 2.0f;
	float lastY = windowHeight / 2.0f;
	float fov = 45.0f;         // Camera field of view

	// Timing variables for smooth, frame-rate independent movement
	float deltaTime = 0.0f;
	float lastFrame = 0.0f;

	// Global window size for UI and projection matrix
	int framebufferWidth = 800, framebufferHeight = 600;

	void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
		glViewport(0, 0, width, height);
	}

	void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
		if (firstMouse) {
			lastX = static_cast<float>(xpos);
			lastY = static_cast<float>(ypos);
			firstMouse = false;
		}
		float xoffset = static_cast<float>(xpos - lastX);
		float yoffset = static_cast<float>(lastY - ypos);
		lastX = static_cast<float>(xpos);
		lastY = static_cast<float>(ypos);
		float sensitivity = 0.1f;
		xoffset *= sensitivity;
		yoffset *= sensitivity;
		yaw += xoffset;
		pitch += yoffset;
		if (pitch > 89.0f) pitch = 89.0f;
		if (pitch < -89.0f) pitch = -89.0f;
		glm::vec3 front;
		front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
		front.y = sin(glm::radians(pitch));
		front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
		cameraFront = glm::normalize(front);
	}

	void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
		fov -= static_cast<float>(yoffset);
		if (fov < 1.0f) fov = 1.0f;
		if (fov > 45.0f) fov = 45.0f;
	}

	void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
			double xpos, ypos;
			glfwGetCursorPos(window, &xpos, &ypos);

			glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
			glm::mat4 projection = glm::perspective(glm::radians(fov), (float)windowWidth / (float)windowHeight, 0.1f, 100.0f);

			// Convert screen-space mouse position to a world-space ray for object picking
			float x = (2.0f * (float)xpos) / windowWidth - 1.0f;
			float y = 1.0f - (2.0f * (float)ypos) / windowHeight;
			glm::vec4 rayClip(x, y, -1.0f, 1.0f);
			glm::vec4 rayEye = glm::inverse(projection) * rayClip;
			rayEye = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f);
			glm::vec3 rayDir = glm::normalize(glm::vec3(glm::inverse(view) * rayEye));
			Ray ray{ cameraPos, rayDir };

			// Ensure world transforms are up to date before picking
			propCave.updateTransforms();

			float closestT = FLT_MAX;
			int closestIndex = -1;

			// Test ray against all props, skipping non-interactive environment objects
			for (size_t i = 0; i < propCave.props.size(); ++i) {
				const auto& name = propCave.props[i].name;
				if (name.find("wall") != std::string::npos ||
					name.find("ceiling") != std::string::npos ||
					name.find("water") != std::string::npos ||
					name.find("sky") != std::string::npos ||
					name.find("sun") != std::string::npos ||
					name.find("moon") != std::string::npos) {
					continue;
				}

				// Use custom or default bounding box in local space
				BoundingBox localBox;
				if (propCave.props[i].hasCustomBounds) {
					localBox = propCave.props[i].bounds;
				}
				else {
					localBox = BoundingBox(glm::vec3(-0.5f), glm::vec3(0.5f));
				}

				// Transform bounding box to world space
				BoundingBox worldBox = transformBounds(localBox, propCave.worldTransforms[i]);

				// Check ray-AABB intersection
				float t;
				if (rayIntersectsAABB(ray, worldBox, t) && t < closestT) {
					closestT = t;
					closestIndex = (int)i;
				}
			}
			propCave.selectedPropIndex = closestIndex;
		}
	}

	// List of world-space bounding boxes used for camera collision detection
	std::vector<BoundingBox> worldObstacles;

	void processInput(GLFWwindow* window) {
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
			glfwSetWindowShouldClose(window, true);

		float cameraSpeed = 5.0f * deltaTime;
		glm::vec3 right = glm::normalize(glm::cross(cameraFront, cameraUp));
		glm::vec3 proposedPos = cameraPos;

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) proposedPos += cameraSpeed * cameraFront;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) proposedPos -= cameraSpeed * cameraFront;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) proposedPos -= right * cameraSpeed;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) proposedPos += right * cameraSpeed;
		if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) proposedPos += cameraSpeed * cameraUp;
		if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) proposedPos -= cameraSpeed * cameraUp;

		// Apply movement only if no collision occurs with world obstacles
		if (!checkCameraCollision(proposedPos, 0.3f, worldObstacles)) {
			cameraPos = proposedPos;
		}
	}

	// Directional light source with cone-based attenuation for focused illumination
	struct Spotlight {
		glm::vec3 position;
		glm::vec3 direction;
		glm::vec3 color;
		float cutoff;
		float outerCutoff;
		float constant;
		float linear;
		float quadratic;
	};

	// Omnidirectional point light with distance-based attenuation
	struct PointLight {
		glm::vec3 position;
		glm::vec3 color;
		float constant;
		float linear;
		float quadratic;
	};

	// Creates a 1x1 solid-color texture for use as fallback material
	GLuint createSolidTexture(unsigned char r, unsigned char g, unsigned char b) {
		GLuint tex;
		glGenTextures(1, &tex);
		glBindTexture(GL_TEXTURE_2D, tex);
		unsigned char data[3] = { r, g, b };
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glBindTexture(GL_TEXTURE_2D, 0);
		return tex;
	}
}

int run() {
	if (!glfwInit()) {
		std::cerr << "GLFW initialization failed.\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SAMPLES, 4);

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Batcave Simulation", nullptr, nullptr);
	if (!window) {
		std::cerr << "Window creation failed.\n";
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
	glfwSetCursorPosCallback(window, mouseCallback);
	glfwSetScrollCallback(window, scrollCallback);
	glfwSetMouseButtonCallback(window, mouseButtonCallback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	if (glewInit() != GLEW_OK) {
		std::cerr << "GLEW initialization failed.\n";
		return -1;
	}

	// Initialize in-engine UI system for scene editing
	SimpleUI editorUI;
	editorUI.init(windowWidth, windowHeight);

	// Shaders for shadow mapping and main scene rendering
	Shader depthShader("shaders/shadow_depth.glsl", "shaders/shadow_frag.glsl");
	Shader shader("shaders/vertex.glsl", "shaders/fragment.glsl");

	// Shadow map setup: high-resolution depth buffer from light's perspective
	constexpr unsigned int shadowWidth = 2048, shadowHeight = 2048;
	GLuint depthMapFBO, depthMap;
	glGenFramebuffers(1, &depthMapFBO);
	glGenTextures(1, &depthMap);
	glBindTexture(GL_TEXTURE_2D, depthMap);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowWidth, shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glEnable(GL_MULTISAMPLE);
	glDisable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);

	// Load required and optional 3D models
	ModelLoader batman;
	std::cout << "Loading batman from: assets/models/batman/batman.obj\n";
	bool hasBatman = batman.LoadModel("assets/models/batman/batman.obj", false);
	if (!hasBatman) {
		std::cerr << "Failed to load required model: assets/models/batman/batman.obj\n";
		return -1;
	}

	ModelLoader sciFiObj;
	bool hasSciFiObj = sciFiObj.LoadModel("assets/models/console/sci_fi_obj.obj", true);
	if (!hasSciFiObj) {
		std::cout << "Optional model not found: sci_fi_obj.obj\n";
	}

	ModelLoader batmobile;
	bool hasBatmobile = batmobile.LoadModel("assets/models/batmobile/batmobile.obj", true);
	if (!hasBatmobile) {
		std::cout << "Optional model not found: batmobile.obj\n";
	}

	ModelLoader computer;
	const bool hasComputer = computer.LoadModel("assets/models/computer/hackcomputer.obj", true);
	// The downloaded computer's base is 0.29 units above its OBJ origin.
	const glm::mat4 computerTransform =
		glm::translate(glm::mat4(1.0f), glm::vec3(-9.36f, 0.75f - 0.29f * 0.34f, 1.2f)) *
		glm::scale(glm::mat4(1.0f), glm::vec3(0.34f));
	const glm::mat4 batmobileTransform =
		glm::translate(glm::mat4(1.0f), glm::vec3(14.0f, -2.9f, 0.0f)) *
		glm::scale(glm::mat4(1.0f), glm::vec3(0.23f));
	const glm::mat4 consoleTransform =
		glm::translate(glm::mat4(1.0f), glm::vec3(-5.0f, 0.02f, 6.0f)) *
		glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
		glm::scale(glm::mat4(1.0f), glm::vec3(0.002f));

	// Load scene textures
	GLuint wallTex = LoadTexture("assets/textures/wall.jpg", true);
	GLuint structTex = LoadTexture("assets/textures/metalfloor.jpg", true);
	GLuint waterTex = LoadTexture("assets/textures/water.jpg", true);
	GLuint punchingBagTex = LoadTexture("assets/textures/punchingbag.jpg", true);
	GLuint tableTopTex = LoadTexture("assets/textures/table.jpg", true);
	GLuint crateTex = LoadTexture("assets/textures/crate.jpg", true);

	// Create fallback solid-color textures
	GLuint whiteTex = createSolidTexture(255, 255, 255);
	GLuint flatNormal = createSolidTexture(128, 128, 255);
	GLuint blackTex = createSolidTexture(0, 0, 0);
	GLuint moonTex = createSolidTexture(200, 200, 220);

	// Geometry for sun and moon
	Geometry sunMoonGeo = createSphere(0.8f, 32, 32, 1.0f);

	// Build the Batcave scene with props and textures
	BuildBatcave(propCave, wallTex ? wallTex : whiteTex, structTex ? structTex : whiteTex,
		waterTex ? waterTex : whiteTex, punchingBagTex ? punchingBagTex : whiteTex,
		tableTopTex ? tableTopTex : whiteTex, crateTex ? crateTex : whiteTex, whiteTex, blackTex);

	const std::pair<GLuint, SurfaceMaps> caveMaterials[] = {
		{ structTex,{ LoadTexture("assets/textures/metalfloor_normal.png", true),
			LoadTexture("assets/textures/metalfloor_ao.png", true),
			LoadTexture("assets/textures/metalfloor_roughness.png", true),
			LoadTexture("assets/textures/metalfloor_metalness.png", true) } },
		{ wallTex,{ LoadTexture("assets/textures/wall_normal.png", true),
			LoadTexture("assets/textures/wall_ao.png", true),
			LoadTexture("assets/textures/wall_roughness.png", true) } },
		{ tableTopTex,{ LoadTexture("assets/textures/table_normal.png", true),
			LoadTexture("assets/textures/table_ao.png", true),
			0,
			0,
			LoadTexture("assets/textures/table_specular.png", true) } },
		{ punchingBagTex,{ LoadTexture("assets/textures/punchingbag_normal.png", true),
			0,
			LoadTexture("assets/textures/punchingbag_roughness.png", true) } },
		{ crateTex,{ LoadTexture("assets/textures/crate_normal.png", true),
			LoadTexture("assets/textures/crate_ao.png", true),
			LoadTexture("assets/textures/crate_roughness.png", true),
			LoadTexture("assets/textures/crate_metalness.png", true) } },
	};
	for (auto& prop : propCave.props) {
		for (const auto& [color, maps] : caveMaterials) {
			if (color && prop.textureID == color) prop.surfaceMaps = maps;
		}
	}

	// Build collision data and spatial acceleration structure
	BoundingBox sceneBounds(glm::vec3(-30), glm::vec3(30));
	Octree sceneOctree(sceneBounds);
	worldObstacles.clear();
	for (const auto& prop : propCave.props) {
		BoundingBox box(prop.position - glm::vec3(1.0f), prop.position + glm::vec3(1.0f));
		worldObstacles.push_back(box);
		sceneOctree.insert(static_cast<int>(&prop - &propCave.props[0]), box);
	}

	// Configure dynamic spotlights for interior lighting
	std::vector<Spotlight> spotLights = {
		{ { -5.0f, 8.0f, 3.0f },{ 0.0f, -1.0f, 0.0f },{ 0.8f, 0.9f, 1.2f }, cos(glm::radians(25.0f)), cos(glm::radians(35.0f)), 1.0f, 0.045f, 0.0075f },
		{ { 8.0f, 8.0f, -2.0f },{ 0.0f, -1.0f, 0.0f },{ 0.7f, 0.8f, 1.1f }, cos(glm::radians(25.0f)), cos(glm::radians(35.0f)), 1.0f, 0.045f, 0.0075f },
		{ { 0.0f, 8.0f, 10.0f },{ 0.0f, -1.0f, -0.3f },{ 0.6f, 0.7f, 1.0f }, cos(glm::radians(30.0f)), cos(glm::radians(40.0f)), 1.0f, 0.045f, 0.0075f }
	};

	// Match the additional lights to the bases of the hanging cone fixtures.
	std::vector<std::size_t> fixtureIndices;
	for (std::size_t i = 0; i < propCave.props.size(); ++i) {
		if (propCave.props[i].name.rfind("spot_housing_", 0) == 0) fixtureIndices.push_back(i);
	}
	const std::size_t firstFixtureLight = spotLights.size();
	spotLights.resize(firstFixtureLight + fixtureIndices.size(), { glm::vec3(0.0f), glm::vec3(0.0f, -1.0f, 0.0f),
			glm::vec3(1.3f, 1.22f, 1.06f), glm::cos(glm::radians(16.0f)),
			glm::cos(glm::radians(27.0f)), 1.0f, 0.08f, 0.012f });

	// Derive point lights from spotlights for ambient fill
	std::vector<PointLight> pointLights;
	for (std::size_t i = 0; i < firstFixtureLight; ++i) {
		const auto& spot = spotLights[i];
		pointLights.push_back({ spot.position, spot.color * 0.4f, 1.0f, 0.045f, 0.0075f });
	}

	lastFrame = static_cast<float>(glfwGetTime());

	// Timing for profiling
	double lastTime = glfwGetTime();
	double shadowTime = 0.0, renderTime = 0.0, uiInputTime = 0.0;

	// Render Loop
	while (!glfwWindowShouldClose(window)) {
		double frameStart = glfwGetTime();
		static bool firstRun = true;
		float currentFrame = static_cast<float>(glfwGetTime());
		if (firstRun) {
			firstRun = false;
			lastFrame = currentFrame;
			deltaTime = 1.0f / 60.0f; // safe default
		}
		else {
			deltaTime = std::min(currentFrame - lastFrame, 0.1f);
			lastFrame = currentFrame;
		}

		// Handle UI input
		double uiInputStart = glfwGetTime();
		if (!editorUI.handleInput(window, propCave)) {
			processInput(window); // camera only if UI didn't handle input
		}
		uiInputTime = (glfwGetTime() - uiInputStart) * 1000.0;

		// Console UI
		static float lastPrint = 0.0f;
		if (deltaTime > 0.0001f && currentFrame - lastPrint > 0.3f) {
			float fps = 1.0f / deltaTime;
			editorUI.printConsoleUI(propCave, fps, shadowTime, renderTime, uiInputTime);
			lastPrint = currentFrame;
		}

		// Simulate day/night cycle using time-based sun direction
		float dayCycle = glm::mod(currentFrame * 0.05f, 1.0f);
		float sunAngle = dayCycle * glm::pi<float>();
		glm::vec3 sunDir(0.0f, -glm::sin(sunAngle), glm::cos(sunAngle));
		sunDir = glm::normalize(sunDir);
		bool isDay = (sunDir.y < -0.1f);
		glm::vec3 dirLightDir = isDay ? sunDir : -sunDir;
		glm::vec3 dirLightColor = isDay
			? glm::vec3(1.0f, 0.9f, 0.7f) * (0.5f - sunDir.y)
			: glm::vec3(0.3f, 0.4f, 0.6f) * (-sunDir.y * 0.7f);

		// Render depth from light's perspective for shadow mapping
		double shadowStart = glfwGetTime();
		{
			glm::mat4 lightProjection = glm::ortho(-30.0f, 30.0f, -30.0f, 30.0f, 1.0f, 100.0f);
			glm::vec3 lightPos = -dirLightDir * 60.0f;
			glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0, 1.0, 0.0));
			glm::mat4 lightSpaceMatrix = lightProjection * lightView;

			glViewport(0, 0, shadowWidth, shadowHeight);
			glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
			glClear(GL_DEPTH_BUFFER_BIT);

			depthShader.Use();
			depthShader.SetMat4("lightSpaceMatrix", lightSpaceMatrix);
			propCave.updateTransforms();

			for (size_t i = 0; i < propCave.props.size(); ++i) {
				depthShader.SetMat4("model", propCave.worldTransforms[i]);
				propCave.props[i].geometry.render();
			}

			// Lambda to render a model in the depth pass
			auto renderModelDepth = [&](ModelLoader& model, const glm::mat4& modelMat) {
				depthShader.SetMat4("model", modelMat);
				model.Draw();
				};

			renderModelDepth(batman, glm::translate(glm::mat4(1.0f), glm::vec3(-7.5f, 0.1f, 1.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(0.6f)));
			if (hasSciFiObj) {
				renderModelDepth(sciFiObj, consoleTransform);
			}
			if (hasBatmobile) {
				renderModelDepth(batmobile, batmobileTransform);
			}

			if (hasComputer) renderModelDepth(computer, computerTransform);

			shadowTime = (glfwGetTime() - shadowStart) * 1000.0;

			double renderStart = glfwGetTime();
			{
				// Main color rendering pass
				glBindFramebuffer(GL_FRAMEBUFFER, 0);
				glViewport(0, 0, windowWidth, windowHeight);
				glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				shader.Use();
				glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
				glm::mat4 projection = glm::perspective(glm::radians(fov), (float)windowWidth / (float)windowHeight, 0.1f, 100.0f);
				shader.SetMat4("view", view);
				shader.SetMat4("projection", projection);
				shader.SetVec3("viewPos", cameraPos);
				shader.SetFloat("shininess", 32.0f);

				// Bind shadow map for use in fragment shader
				glActiveTexture(GL_TEXTURE4);
				glBindTexture(GL_TEXTURE_2D, depthMap);
				shader.SetInt("texture_diffuse", 0);
				shader.SetInt("texture_specular", 1);
				shader.SetInt("texture_normal", 2);
				shader.SetInt("texture_emission", 3);
				shader.SetInt("shadowMap", 4);
				shader.SetInt("texture_occlusion", 5);
				shader.SetInt("texture_roughness", 6);
				shader.SetInt("texture_metalness", 7);
				shader.SetMat4("lightSpaceMatrix", lightSpaceMatrix);

				// Upload spotlight data to shader
				for (std::size_t i = 0; i < fixtureIndices.size(); ++i) {
					auto& light = spotLights[firstFixtureLight + i];
					light.position = glm::vec3(propCave.worldTransforms[fixtureIndices[i]] * glm::vec4(0.0f, -0.74f, 0.0f, 1.0f));
				}
				shader.SetInt("firstFixtureLight", static_cast<int>(firstFixtureLight));
				shader.SetInt("numSpotLights", (int)spotLights.size());
				shader.SetInt("numPointLights", (int)pointLights.size());
				for (int i = 0; i < (int)spotLights.size(); ++i) {
					std::string idx = "spotLights[" + std::to_string(i) + "]";
					shader.SetVec3(idx + ".position", spotLights[i].position);
					shader.SetVec3(idx + ".direction", spotLights[i].direction);
					shader.SetVec3(idx + ".color", spotLights[i].color);
					shader.SetFloat(idx + ".cutoff", spotLights[i].cutoff);
					shader.SetFloat(idx + ".outerCutoff", spotLights[i].outerCutoff);
					shader.SetFloat(idx + ".constant", spotLights[i].constant);
					shader.SetFloat(idx + ".linear", spotLights[i].linear);
					shader.SetFloat(idx + ".quadratic", spotLights[i].quadratic);
				}
				for (int i = 0; i < (int)pointLights.size(); ++i) {
					std::string idx = "pointLights[" + std::to_string(i) + "]";
					shader.SetVec3(idx + ".position", pointLights[i].position);
					shader.SetVec3(idx + ".color", pointLights[i].color);
					shader.SetFloat(idx + ".constant", pointLights[i].constant);
					shader.SetFloat(idx + ".linear", pointLights[i].linear);
					shader.SetFloat(idx + ".quadratic", pointLights[i].quadratic);
				}
				shader.SetVec3("dirLight.direction", dirLightDir);
				shader.SetVec3("dirLight.color", dirLightColor);
				shader.SetBool("useDirLight", true);

				// Render all props with optional selection highlight
				propCave.renderAll(shader, currentFrame, whiteTex, flatNormal, blackTex, cameraPos);

				shader.SetBool("rockSurface", false);
				shader.SetBool("mappedSurface", false);
				shader.SetBool("isAnimated", false);
				// Lambda to render a model in the main pass with default textures
				auto renderModelMain = [&](ModelLoader& model, const glm::mat4& modelMat) {
					shader.SetMat4("model", modelMat);
					glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, whiteTex);
					glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, flatNormal);
					glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, blackTex);
					model.Draw(whiteTex);
					};

				renderModelMain(batman, glm::translate(glm::mat4(1.0f), glm::vec3(-7.5f, 0.1f, 1.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(0.6f)));
				if (hasSciFiObj) {
					renderModelMain(sciFiObj, consoleTransform);
				}
				if (hasBatmobile) {
					renderModelMain(batmobile, batmobileTransform);
				}

				if (hasComputer) renderModelMain(computer, computerTransform);

				// Render sun as a bright emissive sphere
				glm::vec3 sunPos = sunDir * -100.0f;
				glm::mat4 sunModel = glm::translate(glm::mat4(1.0f), sunPos) * glm::scale(glm::mat4(1.0f), glm::vec3(2.5f));
				shader.SetMat4("model", sunModel);
				glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, whiteTex);
				glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, whiteTex);
				glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, flatNormal);
				glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, whiteTex);
				sunMoonGeo.render();

				// Render moon only at night
				if (!isDay) {
					glm::vec3 moonPos = -sunDir * -100.0f;
					glm::mat4 moonModel = glm::translate(glm::mat4(1.0f), moonPos) * glm::scale(glm::mat4(1.0f), glm::vec3(2.2f));
					shader.SetMat4("model", moonModel);
					glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, moonTex);
					glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, whiteTex);
					glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, flatNormal);
					glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, blackTex);
					sunMoonGeo.render();
				}

				// Render procedural skybox with gradient from horizon to zenith
				glDepthFunc(GL_LEQUAL);
				glDisable(GL_CULL_FACE);
				const char* skyVert = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
out vec3 TexCoords;
uniform mat4 projection;
uniform mat4 view;
void main() {
    TexCoords = aPos;
    vec4 pos = projection * view * vec4(aPos, 1.0);
    gl_Position = pos.xyww;
}
)";
				const char* skyFrag = R"(
#version 330 core
in vec3 TexCoords;
out vec4 FragColor;
void main() {
    float y = (TexCoords.y + 1.0) * 0.5;
    vec3 color = mix(vec3(0.0, 0.0, 0.2), vec3(0.3, 0.5, 0.8), y);
    FragColor = vec4(color, 1.0);
}
)";

				// Compile and link skybox shader once at runtime
				static GLuint skyShaderID = 0;
				if (skyShaderID == 0) {
					GLuint vert = glCreateShader(GL_VERTEX_SHADER);
					glShaderSource(vert, 1, &skyVert, nullptr);
					glCompileShader(vert);
					GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
					glShaderSource(frag, 1, &skyFrag, nullptr);
					glCompileShader(frag);
					skyShaderID = glCreateProgram();
					glAttachShader(skyShaderID, vert);
					glAttachShader(skyShaderID, frag);
					glLinkProgram(skyShaderID);
					glDeleteShader(vert);
					glDeleteShader(frag);
				}

				glUseProgram(skyShaderID);
				// Remove translation from view matrix so skybox stays centered on camera
				glm::mat4 skyView = glm::mat4(glm::mat3(view));
				glUniformMatrix4fv(glGetUniformLocation(skyShaderID, "view"), 1, GL_FALSE, &skyView[0][0]);
				glUniformMatrix4fv(glGetUniformLocation(skyShaderID, "projection"), 1, GL_FALSE, &projection[0][0]);

				// Create skybox vertex buffer once
				static GLuint skyVAO = 0;
				if (skyVAO == 0) {
					float skyboxVertices[] = {
						-1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f, -1.0f, -1.0f,
						 1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,  1.0f, -1.0f,
						-1.0f, -1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f, -1.0f,
						-1.0f,  1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,  1.0f,
						 1.0f, -1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
						 1.0f,  1.0f,  1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f, -1.0f,
						-1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
						 1.0f,  1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f, -1.0f,  1.0f,
						-1.0f,  1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f,  1.0f,  1.0f,
						 1.0f,  1.0f,  1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f, -1.0f,
						-1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,
						 1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f,  1.0f
					};
					glGenVertexArrays(1, &skyVAO);
					GLuint vbo;
					glGenBuffers(1, &vbo);
					glBindVertexArray(skyVAO);
					glBindBuffer(GL_ARRAY_BUFFER, vbo);
					glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);
					glEnableVertexAttribArray(0);
					glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
				}
				glBindVertexArray(skyVAO);
				glDrawArrays(GL_TRIANGLES, 0, 36);
				glDepthFunc(GL_LESS);
			}
			renderTime = (glfwGetTime() - renderStart) * 1000.0;

			// Update console UI with timing data
			static float lastPrint = 0.0f;
			if (currentFrame - lastPrint > 0.3f) {
				float fps = 1.0f / (deltaTime > 0.0001f ? deltaTime : 0.0001f);
				editorUI.printConsoleUI(propCave, fps, shadowTime, renderTime, uiInputTime);
				lastPrint = currentFrame;
			}
			glfwSwapBuffers(window);
			glfwPollEvents();
		}
	}
	// Clean up GPU resources
	for (const auto& material : caveMaterials) {
		const auto& maps = material.second;
		const GLuint textures[] = { maps.normal, maps.occlusion, maps.roughness, maps.metalness, maps.specular };
		glDeleteTextures(5, textures);
	}
	glDeleteTextures(1, &moonTex);
	glDeleteTextures(1, &whiteTex);
	glDeleteTextures(1, &flatNormal);
	glDeleteTextures(1, &blackTex);
	glDeleteFramebuffers(1, &depthMapFBO);
	glDeleteTextures(1, &depthMap);
	glfwTerminate();
	return 0;
}

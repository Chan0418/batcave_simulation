#include "ui.hpp"
#include "geometry.hpp"
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>

SimpleUI::SimpleUI() {}

void SimpleUI::init(int width, int height) {
}

bool SimpleUI::handleInput(GLFWwindow* window, PropSystem& propSystem) {
	static bool hPressed = false;
	if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !hPressed) {
		showHelp = !showHelp;
		hPressed = true;
		return true;
	}
	else if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE) {
		hPressed = false;
	}

	// Deselect with '0'
	if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS) {
		propSystem.selectedPropIndex = -1;
		return true;
	}

	// Select ROOT props with 1-9
	int rootIndex = 0;
	for (size_t i = 0; i < propSystem.props.size() && rootIndex < 9; ++i) {
		if (propSystem.props[i].parentId == -1) {
			if (glfwGetKey(window, GLFW_KEY_1 + rootIndex) == GLFW_PRESS) {
				propSystem.selectedPropIndex = static_cast<int>(i);
				return true;
			}
			rootIndex++;
		}
	}

	// Move selected ROOT object
	if (propSystem.selectedPropIndex >= 0 && propSystem.selectedPropIndex < static_cast<int>(propSystem.props.size())) {
		auto& p = propSystem.props[propSystem.selectedPropIndex];
		if (p.parentId == -1) {
			float speed = 0.1f;
			if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) p.position.z -= speed;
			if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) p.position.z += speed;
			if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) p.position.x -= speed;
			if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) p.position.x += speed;
			if (glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS) p.position.y += speed;
			if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) p.position.y -= speed;
			return true;
		}
	}
	return false;
}

void SimpleUI::printConsoleUI(const PropSystem& propSystem, float fps) const {
#ifdef _WIN32
	system("cls");
#else
	std::cout << "\033[2J\033[H";
#endif

	std::cout << "=== BATCAVE EDITOR (Custom UI) ===\n";
	std::cout << "FPS: " << static_cast<int>(fps) << " | Frame Time: " << (1000.0f / fps) << " ms\n\n";

	std::cout << "ROOT OBJECTS (Press 1-9 to select):\n";
	int rootIndex = 0;
	for (size_t i = 0; i < propSystem.props.size() && rootIndex < 9; ++i) {
		if (propSystem.props[i].parentId == -1) {
			std::cout << (rootIndex + 1) << ". " << propSystem.props[i].name;
			if (static_cast<int>(i) == propSystem.selectedPropIndex) {
				std::cout << "  <-- SELECTED";
			}
			std::cout << "\n";
			rootIndex++;
		}
	}
	std::cout << "\n";

	if (propSystem.selectedPropIndex >= 0 && propSystem.selectedPropIndex < static_cast<int>(propSystem.props.size())) {
		const auto& p = propSystem.props[propSystem.selectedPropIndex];
		std::cout << "SELECTED OBJECT:\n";
		std::cout << "  Name: " << p.name << "\n";
		if (p.parentId != -1) {
			std::cout << "  [Child object — movement disabled]\n";
		}
		else {
			std::cout << "  Position: ("
				<< p.position.x << ", "
				<< p.position.y << ", "
				<< p.position.z << ")\n";
			std::cout << "  Scale: ("
				<< p.scale.x << ", "
				<< p.scale.y << ", "
				<< p.scale.z << ")\n";
		}
	}

	if (showHelp) {
		std::cout << "\n[HELP - Keyboard Shortcuts]\n";
		std::cout << "0       : Deselect object\n";
		std::cout << "1-9     : Select ROOT object\n";
		std::cout << "Arrows  : Move selected object (X/Z)\n";
		std::cout << "WASD    : Move around \n";
		std::cout << "SPACE   : Move up (Y) \n";
		std::cout << "L CTRL  : Move down (Y) \n";
		std::cout << "PgUp/Dn : Move vertically (Y)\n";
		std::cout << "H       : Toggle help\n";
		std::cout << "ESC     : Quit\n";
	}
	else {
		std::cout << "Press H for help.\n";
	}
}

void SimpleUI::printConsoleUI(const PropSystem& propSystem, float fps,
							  double shadowMs, double renderMs,
							  double uiMs) const {
#ifdef _WIN32
	system("cls");
#else
	std::cout << "\033[2J\033[H";
#endif

	std::cout << "=== BATCAVE EDITOR (Performance Profiler) ===\n";
	std::cout << "FPS: " << static_cast<int>(fps)
			  << " | Frame Time: " << (1000.0f / fps) << " ms\n\n";

	std::cout << "[PERFORMANCE BREAKDOWN]\n";
	std::cout << "Shadow Pass     : " << shadowMs << " ms\n";
	std::cout << "Main Render     : " << renderMs << " ms\n";
	std::cout << "UI / Input      : " << uiMs << " ms\n";
	std::cout << "Total (approx)  : " << (shadowMs + renderMs + uiMs) << " ms\n\n";

	std::cout << "ROOT OBJECTS (Press 1-9 to select):\n";
	int rootIndex = 0;
	for (size_t i = 0; i < propSystem.props.size() && rootIndex < 9; ++i) {
		if (propSystem.props[i].parentId == -1) {
			std::cout << (rootIndex + 1) << ". " << propSystem.props[i].name;
			if (static_cast<int>(i) == propSystem.selectedPropIndex) {
				std::cout << "  <-- SELECTED";
			}
			std::cout << "\n";
			rootIndex++;
		}
	}
	std::cout << "\n";

	if (propSystem.selectedPropIndex >= 0 && propSystem.selectedPropIndex < static_cast<int>(propSystem.props.size())) {
		const auto& p = propSystem.props[propSystem.selectedPropIndex];
		std::cout << "SELECTED OBJECT:\n";
		std::cout << "  Name: " << p.name << "\n";
		if (p.parentId != -1) {
			std::cout << "  [Child object — movement disabled]\n";
		}
		else {
			std::cout << "  Position: ("
				<< p.position.x << ", "
				<< p.position.y << ", "
				<< p.position.z << ")\n";
			std::cout << "  Scale: ("
				<< p.scale.x << ", "
				<< p.scale.y << ", "
				<< p.scale.z << ")\n";
		}
	}

	if (showHelp) {
		std::cout << "\n[HELP - Keyboard Shortcuts]\n";
		std::cout << "0       : Deselect object\n";
		std::cout << "1-9     : Select ROOT object\n";
		std::cout << "Arrows  : Move selected object (X/Z)\n";
		std::cout << "WASD    : Move around \n";
		std::cout << "SPACE   : Move up (Y) \n";
		std::cout << "L CTRL  : Move down (Y) \n";
		std::cout << "PgUp/Dn : Move vertically (Y)\n";
		std::cout << "H       : Toggle help\n";
		std::cout << "ESC     : Quit\n";
	}
	else {
		std::cout << "Press H for help.\n";
	}
}

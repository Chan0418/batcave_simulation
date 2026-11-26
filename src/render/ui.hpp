// Reconstructed from recovered implementation and call sites.
#pragma once

struct GLFWwindow;
class PropSystem;

class SimpleUI {
public:
	SimpleUI();
	void init(int width, int height);
	bool handleInput(GLFWwindow* window, PropSystem& propSystem);
	void printConsoleUI(const PropSystem& propSystem, float fps) const;
	void printConsoleUI(const PropSystem& propSystem, float fps,
		double shadowMs, double renderMs, double uiMs) const;

private:
	bool showHelp = false;
};

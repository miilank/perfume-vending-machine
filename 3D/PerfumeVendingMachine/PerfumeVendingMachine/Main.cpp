#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
const double TARGET_FPS = 75.0;
const double TARGET_FRAME_TIME = 1.0 / TARGET_FPS;

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------------
int screenW = 1920, screenH = 1080;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

int endProgram(std::string message) {
	std::cout << message << std::endl;
	glfwTerminate();
	return -1;
}

// ---------------------------------------------------------------------------
// Game logic
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Callbacks
// ---------------------------------------------------------------------------

// Esc closes the program in any state
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// All input is registered here, so main never has to change
void setupInput(GLFWwindow* window) {
	glfwSetKeyCallback(window, keyCallback);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

// Moves the time of the program forward by dt seconds
void update(float dt) {
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

// Draws one frame
void drawScene() {
	glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}

// ---------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------

void createResources() {
}

void deleteResources() {
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main()
{
	if (!glfwInit()) {
		std::cout << "Failed to initialize GLFW." << std::endl;
		return -1;
	}
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* mode = glfwGetVideoMode(monitor);
	GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Perfume Vending Machine 3D", monitor, NULL);
	if (window == NULL) return endProgram("Failed to create window.");
	glfwMakeContextCurrent(window);
	// V-sync off, the frame limiter at the end of the loop keeps 75 FPS
	glfwSwapInterval(0);

	if (glewInit() != GLEW_OK) return endProgram("Failed to initialize GLEW.");

	glfwGetFramebufferSize(window, &screenW, &screenH);
	glViewport(0, 0, screenW, screenH);

	setupInput(window);
	createResources();

	double lastFrame = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		// Time since the last frame; capped so animations do not jump after a pause
		double frameStart = glfwGetTime();
		float dt = (float)(frameStart - lastFrame);
		lastFrame = frameStart;
		if (dt > 0.1f) dt = 0.1f;

		update(dt);
		drawScene();

		glfwSwapBuffers(window);
		glfwPollEvents();

		// Frame limiter: wait until 1/75 s has passed since the frame started
		while (glfwGetTime() - frameStart < TARGET_FRAME_TIME) {}
	}

	deleteResources();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
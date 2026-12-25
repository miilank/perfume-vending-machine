#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shaderClass.h"
#include "Mesh.h"

#include "Camera.h"

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
const double TARGET_FPS = 75.0;
const double TARGET_FRAME_TIME = 1.0 / TARGET_FPS;
const float ROTATION_SPEED = 45.0f;   // degrees per second
// The bulb in the showcase, just under the top of the machine
const glm::vec3 LIGHT_POS(0.0f, 1.85f, 0.05f);

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------------
int screenW = 1920, screenH = 1080;
// Shader and shapes are made in createResources, when the OpenGL context exists
Shader* gShader = nullptr;
Mesh* gQuad = nullptr;
Mesh* gBox = nullptr;

float rotationAngle = 0.0f;   // degrees

// Switched with Z and X; applied at the start of every frame
bool depthTestOn = true;
bool faceCullingOn = true;

// Starts in front of the machine (yaw 90 puts the camera on +z), a little from above
Camera camera(glm::vec3(0.0f, 1.0f, 0.0f), 3.0f, 90.0f, 12.0f);
double lastMouseX = 0.0, lastMouseY = 0.0;
bool firstMouse = true;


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

// Esc closes the program in any state; Z and X switch depth test and face culling
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	if (key == GLFW_KEY_Z)
		depthTestOn = !depthTestOn;
	if (key == GLFW_KEY_X)
		faceCullingOn = !faceCullingOn;
}

// Mouse movement turns the camera around the machine
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
	// The first event only remembers the position, otherwise the camera would jump
	if (firstMouse) {
		lastMouseX = xpos;
		lastMouseY = ypos;
		firstMouse = false;
	}
	float dx = (float)(xpos - lastMouseX);
	float dy = (float)(lastMouseY - ypos);   // reversed: screen y grows downward, pitch grows upward
	lastMouseX = xpos;
	lastMouseY = ypos;
	camera.Rotate(dx, dy);
}

// Scroll wheel moves the camera closer or farther
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
	camera.Zoom((float)yoffset);
}

// All input is registered here, so main never has to change
void setupInput(GLFWwindow* window) {
	glfwSetKeyCallback(window, keyCallback);
	glfwSetCursorPosCallback(window, cursorPosCallback);
	glfwSetScrollCallback(window, scrollCallback);
	// Hidden cursor that stays in the window, so the mouse can move without limits
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

// Moves the time of the program forward by dt seconds
void update(float dt) {
	// Constant speed: the same number of degrees per second, no matter the FPS
	rotationAngle += ROTATION_SPEED * dt;
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

// Uniforms that are the same for every object in one frame: the camera and the lights
void setFrameUniforms() {
	glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)screenW / (float)screenH, 0.1f, 100.0f);
	gShader->setMat4("projection", projection);
	gShader->setMat4("view", camera.View());
	glm::vec3 eye = camera.Position();
	gShader->setVec3("viewPos", eye.x, eye.y, eye.z);

	// Weak light from the room, coming from the front, from above and a bit from the right
	gShader->setVec3("ambient", 0.3f, 0.3f, 0.32f);
	gShader->setVec3("dirLight.direction", -0.3f, -0.5f, -1.0f);
	gShader->setVec3("dirLight.color", 0.7f, 0.7f, 0.7f);

	// Warm bulb; with these factors the light reaches only about 7 units, so it lights the showcase
	gShader->setVec3("pointLight.position", LIGHT_POS.x, LIGHT_POS.y, LIGHT_POS.z);
	gShader->setVec3("pointLight.color", 1.0f, 0.85f, 0.6f);
	gShader->setFloat("pointLight.constant", 1.0f);
	gShader->setFloat("pointLight.linear", 0.7f);
	gShader->setFloat("pointLight.quadratic", 1.8f);

	// Default for every object; an object that needs something else changes it and sets it back
	gShader->setInt("unlit", 0);
	gShader->setFloat("alpha", 1.0f);
}

// Sets the matrices and the material of one object and draws it.
// The normal matrix keeps the normals at a right angle to the surface when the object is scaled unevenly.
void drawMesh(Mesh* mesh, const glm::mat4& model, glm::vec3 color, float specular = 0.3f, float shininess = 32.0f) {
	gShader->setMat4("model", model);
	gShader->setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
	gShader->setVec3("material.color", color.r, color.g, color.b);
	gShader->setFloat("material.specular", specular);
	gShader->setFloat("material.shininess", shininess);
	mesh->Draw();
}

// Box given by its center and size in the world. Almost the whole machine is drawn with this.
void drawBox(glm::vec3 center, glm::vec3 size, glm::vec3 color, float specular = 0.3f, float shininess = 32.0f) {
	glm::mat4 model = glm::translate(glm::mat4(1.0f), center);
	model = glm::scale(model, size);
	drawMesh(gBox, model, color, specular, shininess);
}

// Large flat box under the machine; its top is just under y = 0, where the machine stands
void drawFloor() {
	drawBox(glm::vec3(0.0f, -0.06f, 0.0f), glm::vec3(20.0f, 0.1f, 20.0f), glm::vec3(0.36f, 0.34f, 0.33f), 0.1f, 8.0f);
}

// The bulb gives the light, so it is not lit itself: it has its full color everywhere
void drawLightBulb() {
	gShader->setInt("unlit", 1);
	drawBox(LIGHT_POS + glm::vec3(0.0f, 0.03f, 0.0f), glm::vec3(0.3f, 0.02f, 0.06f), glm::vec3(1.0f, 0.92f, 0.75f));
	gShader->setInt("unlit", 0);
}

// Depth test and face culling as the user switched them with Z and X.
// Called at the start of every frame, so anything that changes them for a moment is undone.
void applyDepthAndCulling() {
	if (depthTestOn) glEnable(GL_DEPTH_TEST);
	else glDisable(GL_DEPTH_TEST);

	if (faceCullingOn) glEnable(GL_CULL_FACE);
	else glDisable(GL_CULL_FACE);
	// Back faces are removed; a face is a front face when its vertices go counter-clockwise
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
}

// Draws one frame
void drawScene() {
	applyDepthAndCulling();

	glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	gShader->Activate();
	setFrameUniforms();

	drawFloor();
	drawLightBulb();

	// Test object: a cube turning under the bulb, to see how the light on its faces changes
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, 0.0f));
	model = glm::rotate(model, glm::radians(rotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	drawMesh(gBox, model, glm::vec3(0.8f, 0.45f, 0.3f), 0.6f, 32.0f);
}

// ---------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------

void createResources() {
	gShader = new Shader("scene.vert", "scene.frag");
	gQuad = createQuad();
	gBox = createBox();
}

void deleteResources() {
	gQuad->Delete();
	delete gQuad;
	gBox->Delete();
	delete gBox;
	gShader->Delete();
	delete gShader;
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
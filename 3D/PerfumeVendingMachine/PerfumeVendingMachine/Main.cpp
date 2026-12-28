#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <algorithm>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shaderClass.h"
#include "Mesh.h"
#include "Model.h"

#include "Texture.h"
#include "Camera.h"

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------
const double TARGET_FPS = 75.0;
const double TARGET_FRAME_TIME = 1.0 / TARGET_FPS;
// const float ROTATION_SPEED = 45.0f;   // degrees per second
// The bulb in the showcase, just under the top of the machine
const glm::vec3 LIGHT_POS(0.0f, 1.85f, 0.05f);

const int PERFUME_COUNT = 5;
// Color of every perfume: its button, bottle and spray
const glm::vec3 PERFUME_COLORS[PERFUME_COUNT] = {
	glm::vec3(235 / 255.0f, 200 / 255.0f,  50 / 255.0f),
	glm::vec3(225 / 255.0f, 110 / 255.0f, 150 / 255.0f),
	glm::vec3(90 / 255.0f, 170 / 255.0f, 100 / 255.0f),
	glm::vec3(70 / 255.0f, 140 / 255.0f, 220 / 255.0f),
	glm::vec3(140 / 255.0f,  80 / 255.0f, 180 / 255.0f),
};

// The machine is 1.2 wide, 0.8 deep and 2.0 high, standing on the floor in the middle of the scene.
// The front of the lower part (screen, buttons, slots) is at z = FRONT_Z.
const float FRONT_Z = 0.4f;

// Centers (x, y) of the coin slot and of the card reader on the front panel
const glm::vec2 COIN_SLOT(0.16f, 0.6f);
const glm::vec2 CARD_READER(0.37f, 0.58f);

const glm::vec3 BODY_COLOR(0.22f, 0.25f, 0.30f);
const glm::vec3 TRIM_COLOR(0.14f, 0.15f, 0.18f);
const glm::vec3 METAL_COLOR(0.62f, 0.64f, 0.68f);
const glm::vec3 SLOT_COLOR(0.02f, 0.02f, 0.02f);

const int PRICES[PERFUME_COUNT] = { 100, 150, 100, 150, 200 };

// Info screen on the left of the panel; the same 380:240 shape as its images
const glm::vec3 SCREEN_CENTER(-0.25f, 0.575f, FRONT_Z);
const glm::vec2 SCREEN_SIZE(0.46f, 0.29f);

const int COIN_VALUE = 50;

const float COIN_ANIM_TIME = 0.6f;     // coin flying into the slot
const float CARD_MOVE_TIME = 0.5f;     // card moving into the reader
const float CARD_PROCESS_TIME = 1.0f;  // card waiting in the reader
const float SPRAY_TIME = 1.5f;
const float BUTTON_PRESS_TIME = 0.18f;
const float ERROR_TIME = 0.6f;

const float COIN_RADIUS = 0.045f;
const float COIN_THICKNESS = 0.008f;

Texture* texCoin = nullptr;
Texture* texCard = nullptr;

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

enum MachineState {
	STATE_IDLE,            // nothing selected
	STATE_SELECTED,        // perfume selected, nothing paid yet
	STATE_PAYING,          // part of the price paid with coins
	STATE_CARD_PROCESSING, // card is in the reader
	STATE_READY,           // paid, waiting for the button
	STATE_SPRAYING         // spray animation
};

// One cloud of spray in one frame: where it is, how big and how visible
struct SprayCloud {
	glm::vec3 pos;
	float size;
	float alpha;
};

// ---------------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------------
int screenW = 1920, screenH = 1080;
// Shader and shapes are made in createResources, when the OpenGL context exists
Shader* gShader = nullptr;
Mesh* gQuad = nullptr;
Mesh* gBox = nullptr;
Model* gBottle = nullptr;    // perfume bottle loaded from a file
Mesh* gCylinder = nullptr;   // radius 1, from y = 0 to y = 1

// float rotationAngle = 0.0f;   // degrees

// Switched with Z and X; applied at the start of every frame
bool depthTestOn = true;
bool faceCullingOn = true;

// Starts in front of the machine (yaw 90 puts the camera on +z), a little from above
Camera camera(glm::vec3(0.0f, 1.0f, 0.0f), 3.0f, 90.0f, 12.0f);
double lastMouseX = 0.0, lastMouseY = 0.0;
bool firstMouse = true;

int selected = -1;   // index of the selected perfume, -1 if none

int paid = 0;   // money put into the machine for the selected perfume

// Images from the 2D project; info 0 is "Choose a perfume", 1-5 describe the perfumes
Texture* texScreen = nullptr;
Texture* texInfo[PERFUME_COUNT + 1] = { nullptr };
Texture* texDigits = nullptr;
Texture* texLabelPrice = nullptr;
Texture* texLabelPaid = nullptr;
Texture* texLabelRsd = nullptr;

// Shader for the name label, which is drawn in screen pixels over the scene
Shader* gOverlay = nullptr;
Texture* texName = nullptr;

MachineState state = STATE_IDLE;

// Timers that count down to zero; while they are above zero something is shown
float buttonPressTimer[PERFUME_COUNT] = { 0 };
float errorTimer = 0.0f;

// Animations: how long they have been running
bool coinAnimActive = false;
float coinAnimT = 0.0f;
float cardT = 0.0f;
float sprayT = 0.0f;

Texture* texSpray = nullptr;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

int endProgram(std::string message) {
	std::cout << message << std::endl;
	glfwTerminate();
	return -1;
}

// x of the column of perfume i: its bottle, nozzle and button are one above the other
float columnX(int i) {
	return -0.44f + 0.22f * i;
}

// Not selected perfumes are darker once one is selected
glm::vec3 perfumeShade(int i, glm::vec3 color) {
	if (selected >= 0 && i != selected) return color * 0.45f;
	return color;
}

// ---------------------------------------------------------------------------
// Game logic
// ---------------------------------------------------------------------------

// While something is animating the machine ignores new actions,
// so two things can never start at the same time
bool isBusy() {
	return coinAnimActive || state == STATE_CARD_PROCESSING || state == STATE_SPRAYING;
}

void showError() {
	errorTimer = ERROR_TIME;
}

// Back to the start after a purchase, ready for the next customer
void resetMachine() {
	state = STATE_IDLE;
	selected = -1;
	paid = 0;
}

// The perfume can be chosen or changed only before anything is paid
void selectPerfume(int i) {
	if (state == STATE_IDLE || state == STATE_SELECTED) {
		selected = i;
		state = STATE_SELECTED;
	}
	else if (i != selected) {
		showError();
	}
}

void startSpray() {
	state = STATE_SPRAYING;
	sprayT = 0.0f;
}

// A button has two roles: before paying it selects the perfume,
// after paying the button of the selected perfume starts the spray
void pressButton(int i) {
	buttonPressTimer[i] = BUTTON_PRESS_TIME;
	if (isBusy()) return;

	if (state == STATE_READY) {
		if (i == selected) startSpray();
		else showError();
	}
	else if (state == STATE_PAYING) {
		showError();
	}
	else {
		selectPerfume(i);
	}
}

// The coin only starts flying here; the money is added in update() when it reaches the slot
void insertCoin() {
	if (selected < 0 || paid >= PRICES[selected] || isBusy()) {
		showError();
		return;
	}
	coinAnimActive = true;
	coinAnimT = 0.0f;
}

// The card goes into the reader; update() finishes the payment
void useCard() {
	if (selected < 0 || paid >= PRICES[selected] || isBusy()) {
		showError();
		return;
	}
	state = STATE_CARD_PROCESSING;
	cardT = 0.0f;
}

// ---------------------------------------------------------------------------
// Callbacks
// ---------------------------------------------------------------------------

// Esc closes the program in any state; Z and X switch depth test and face culling.
// 1-5 are the five buttons, C inserts a coin, K uses the card, Space presses the selected button.
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	if (key == GLFW_KEY_Z)
		depthTestOn = !depthTestOn;
	if (key == GLFW_KEY_X)
		faceCullingOn = !faceCullingOn;

	if (key >= GLFW_KEY_1 && key <= GLFW_KEY_5)
		pressButton(key - GLFW_KEY_1);
	if (key == GLFW_KEY_C)
		insertCoin();
	if (key == GLFW_KEY_K)
		useCard();
	if (key == GLFW_KEY_SPACE && selected >= 0)
		pressButton(selected);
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
// Moves the time of the program forward by dt. Timers run out, animations progress,
// and when an animation ends the machine moves to its next phase.
// Drawing only shows what this function decided.
void update(float dt) {
	// Constant speed: the same number of degrees per second, no matter the FPS
	// rotationAngle += ROTATION_SPEED * dt;

	for (int i = 0; i < PERFUME_COUNT; i++)
		buttonPressTimer[i] = (std::max)(0.0f, buttonPressTimer[i] - dt);
	errorTimer = (std::max)(0.0f, errorTimer - dt);

	// Coin reached the slot: add the money, then either ready or waiting for more
	if (coinAnimActive) {
		coinAnimT += dt;
		if (coinAnimT >= COIN_ANIM_TIME) {
			coinAnimActive = false;
			paid += COIN_VALUE;
			if (paid >= PRICES[selected])
				state = STATE_READY;
			else
				state = STATE_PAYING;
		}
	}

	// Card finished: it pays whatever is left, no matter how many coins went in before
	if (state == STATE_CARD_PROCESSING) {
		cardT += dt;
		if (cardT >= CARD_MOVE_TIME + CARD_PROCESS_TIME) {
			paid = PRICES[selected];
			state = STATE_READY;
		}
	}

	// Spray finished: the purchase is over
	if (state == STATE_SPRAYING) {
		sprayT += dt;
		if (sprayT >= SPRAY_TIME)
			resetMachine();
	}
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
	gShader->setInt("useTexture", 0);
	gShader->setVec4("uvRect", 0.0f, 0.0f, 1.0f, 1.0f);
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

// The cabinet. The lower block is solid and its front is the panel; above it is the showcase,
// open at the front, where the glass will be. Parts that touch go a little into each other, and the
// base, top and sides are a bit bigger, so two faces never lie in the same plane (they would flicker).
void drawMachineBody() {
	drawBox(glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(1.22f, 0.1f, 0.82f), TRIM_COLOR);      // base, y 0 - 0.1
	drawBox(glm::vec3(0.0f, 1.95f, 0.0f), glm::vec3(1.22f, 0.1f, 0.82f), TRIM_COLOR);      // top, y 1.9 - 2.0
	drawBox(glm::vec3(-0.575f, 1.0f, 0.0f), glm::vec3(0.05f, 1.82f, 0.81f), BODY_COLOR);   // left side
	drawBox(glm::vec3(0.575f, 1.0f, 0.0f), glm::vec3(0.05f, 1.82f, 0.81f), BODY_COLOR);    // right side
	drawBox(glm::vec3(0.0f, 1.0f, -0.3725f), glm::vec3(1.12f, 1.82f, 0.045f), glm::vec3(0.42f, 0.40f, 0.46f)); // back wall
	drawBox(glm::vec3(0.0f, 0.545f, 0.02f), glm::vec3(1.12f, 0.91f, 0.76f), BODY_COLOR);   // lower block, up to y 1.0
	drawBox(glm::vec3(0.0f, 1.0025f, -0.005f), glm::vec3(1.12f, 0.015f, 0.71f), glm::vec3(0.75f, 0.74f, 0.72f)); // shelf
}

// One button under every bottle, sticking out of the panel; a pressed one goes into the panel for a moment
void drawButtons() {
	for (int i = 0; i < PERFUME_COUNT; i++) {
		glm::vec3 color = perfumeShade(i, PERFUME_COLORS[i]);
		float push = buttonPressTimer[i] > 0.0f ? 0.012f : 0.0f;
		drawBox(glm::vec3(columnX(i), 0.84f, FRONT_Z + 0.015f - push), glm::vec3(0.12f, 0.07f, 0.03f), color, 0.5f, 32.0f);
	}
}

// Coin slot (metal plate with a vertical slit) and card reader (box with a slot on top).
// The slits are thin dark boxes that stick out a little, so they never fight with the face behind them.
void drawPaymentDevices() {
	drawBox(glm::vec3(COIN_SLOT, FRONT_Z + 0.01f), glm::vec3(0.1f, 0.2f, 0.02f), METAL_COLOR, 0.8f, 64.0f);
	drawBox(glm::vec3(COIN_SLOT, FRONT_Z + 0.02f), glm::vec3(0.014f, 0.11f, 0.004f), SLOT_COLOR);

	// The reader is 0.22 high, so its top is 0.11 above its center
	drawBox(glm::vec3(CARD_READER, FRONT_Z + 0.03f), glm::vec3(0.2f, 0.22f, 0.06f), TRIM_COLOR, 0.6f, 32.0f);
	drawBox(glm::vec3(CARD_READER.x, CARD_READER.y + 0.11f, FRONT_Z + 0.03f), glm::vec3(0.18f, 0.004f, 0.012f), SLOT_COLOR);
}

// Bottles stand on the shelf. The model has three parts: the bottle, the cap and the ring under the cap.
// The bottle gets the color of its perfume, the cap and the ring are gold.
void drawBottles() {
	if (gBottle->meshes.empty()) return;

	for (int i = 0; i < PERFUME_COUNT; i++) {
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(columnX(i), 1.01f, -0.02f));
		model = model * gBottle->FitToHeight(0.36f);
		drawMesh(gBottle->meshes[0], model, perfumeShade(i, PERFUME_COLORS[i]), 0.9f, 64.0f);
		for (size_t k = 1; k < gBottle->meshes.size(); k++)
			drawMesh(gBottle->meshes[k], model, glm::vec3(0.85f, 0.75f, 0.45f), 0.9f, 64.0f);
	}
}

// Nozzles above the buttons; the spray will come out of them
void drawNozzles() {
	for (int i = 0; i < PERFUME_COUNT; i++) {
		// The cylinder stands along y; turned by 90 degrees around x it points out of the panel (+z)
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(columnX(i), 0.94f, FRONT_Z));
		model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		model = glm::scale(model, glm::vec3(0.018f, 0.05f, 0.018f));
		drawMesh(gCylinder, model, METAL_COLOR, 0.8f, 64.0f);
	}
}

// Image on a quad facing +z, given by its center and size. Unlit, so it shines like a display.
// The tint and the UV rectangle work the same as in the 2D project.
void drawImage(Texture& tex, glm::vec3 center, glm::vec2 size, glm::vec3 tint = glm::vec3(1.0f),
	float alpha = 1.0f, glm::vec4 uvRect = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f)) {
	glm::mat4 model = glm::translate(glm::mat4(1.0f), center);
	model = glm::scale(model, glm::vec3(size, 1.0f));

	gShader->setInt("unlit", 1);
	gShader->setInt("useTexture", 1);
	gShader->setFloat("alpha", alpha);
	gShader->setVec4("uvRect", uvRect.x, uvRect.y, uvRect.z, uvRect.w);
	tex.Bind();
	drawMesh(gQuad, model, tint);

	gShader->setInt("unlit", 0);
	gShader->setInt("useTexture", 0);
	gShader->setFloat("alpha", 1.0f);
	gShader->setVec4("uvRect", 0.0f, 0.0f, 1.0f, 1.0f);
}

// Text that never changes ("Price", "Paid", "RSD") is a ready image. It is drawn on the panel
// starting at x, with the given height and its own aspect ratio; returns the right edge.
float drawLabel(Texture& tex, float x, float yCenter, float h) {
	float w = h * tex.width / (float)tex.height;
	drawImage(tex, glm::vec3(x + w / 2.0f, yCenter, FRONT_Z + 0.002f), glm::vec2(w, h));
	return x + w;
}

// Amounts are built digit by digit from the atlas "0123456789./" (12 cells of 64x96 pixels).
// Only the middle 70% of a cell is used, where the digit is, so the quads of two digits never overlap.
float drawNumber(int value, float x, float yCenter, float h, glm::vec3 tint) {
	std::string s = std::to_string(value);
	float w = h * 64.0f / 96.0f * 0.7f;
	for (char c : s) {
		int idx = c - '0';
		glm::vec4 uv(idx / 12.0f + 0.15f / 12.0f, 0.0f, 0.7f / 12.0f, 1.0f);
		drawImage(*texDigits, glm::vec3(x + w / 2.0f, yCenter, FRONT_Z + 0.002f), glm::vec2(w, h), tint, 1.0f, uv);
		x += w;
	}
	return x;
}

// Info screen on the left of the panel, with the price and the paid amount under it
void drawScreen() {
	drawImage(*texScreen, SCREEN_CENTER + glm::vec3(0.0f, 0.0f, 0.006f), SCREEN_SIZE);
	drawImage(*texInfo[selected >= 0 ? selected + 1 : 0], SCREEN_CENTER + glm::vec3(0.0f, 0.0f, 0.007f), SCREEN_SIZE);

	float rowPrice = 0.385f, rowPaid = 0.33f, labelH = 0.041f, digitH = 0.048f;
	drawLabel(*texLabelPrice, -0.475f, rowPrice, labelH);
	if (selected >= 0) {
		float x = drawNumber(PRICES[selected], -0.29f, rowPrice, digitH, glm::vec3(1.0f, 0.85f, 0.4f));
		drawLabel(*texLabelRsd, x + 0.008f, rowPrice, labelH);
	}
	drawLabel(*texLabelPaid, -0.475f, rowPaid, labelH);
	float x = drawNumber(paid, -0.29f, rowPaid, digitH, glm::vec3(0.55f, 1.0f, 0.6f));
	drawLabel(*texLabelRsd, x + 0.008f, rowPaid, labelH);
}

// Mesh whose color comes from a texture, lit like everything else (coin, card)
void drawTexturedMesh(Mesh* mesh, const glm::mat4& model, Texture& tex, float specular, float shininess) {
	gShader->setInt("useTexture", 1);
	tex.Bind();
	drawMesh(mesh, model, glm::vec3(1.0f), specular, shininess);
	gShader->setInt("useTexture", 0);
}

// Coin flying into the slot. It comes from the front facing the camera and turns by 90 degrees
// around y on the way, so it goes into the vertical slit with its edge first.
void drawCoin() {
	if (!coinAnimActive) return;

	float t = coinAnimT / COIN_ANIM_TIME;
	glm::vec3 start(COIN_SLOT, 1.1f);
	glm::vec3 end(COIN_SLOT, FRONT_Z - 0.05f);
	glm::vec3 pos = glm::mix(start, end, t);
	float angle = 90.0f * (std::min)(1.0f, t / 0.6f);   // the turn is finished at 60% of the way

	// Position and turn of the whole coin; every part adds its own transformation to it
	glm::mat4 coin = glm::translate(glm::mat4(1.0f), pos);
	coin = glm::rotate(coin, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));

	// Edge: the cylinder is moved so its middle is at 0, scaled to the coin, and turned so its axis is z
	glm::mat4 edge = glm::rotate(coin, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	edge = glm::scale(edge, glm::vec3(COIN_RADIUS, COIN_THICKNESS, COIN_RADIUS));
	edge = glm::translate(edge, glm::vec3(0.0f, -0.5f, 0.0f));
	drawMesh(gCylinder, edge, glm::vec3(0.85f, 0.65f, 0.2f), 0.8f, 64.0f);

	// Two faces with the coin image: the front, and the back turned by 180 degrees.
	// A little in front of the edge's caps, so they do not fight with them.
	for (int side = 0; side < 2; side++) {
		glm::mat4 face = glm::rotate(coin, glm::radians(180.0f * side), glm::vec3(0.0f, 1.0f, 0.0f));
		face = glm::translate(face, glm::vec3(0.0f, 0.0f, COIN_THICKNESS / 2.0f + 0.0005f));
		face = glm::scale(face, glm::vec3(2.0f * COIN_RADIUS, 2.0f * COIN_RADIUS, 1.0f));
		drawTexturedMesh(gQuad, face, *texCoin, 0.8f, 64.0f);
	}
}

// Card coming from the front and going down into the slot on top of the reader,
// where it stays while the payment is processed
void drawCard() {
	if (state != STATE_CARD_PROCESSING) return;

	float t = (std::min)(1.0f, cardT / CARD_MOVE_TIME);
	glm::vec3 start(CARD_READER.x, 0.95f, 1.0f);
	glm::vec3 end(CARD_READER.x, CARD_READER.y + 0.13f, FRONT_Z + 0.03f);   // 0.03 of it inside the reader
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::mix(start, end, t));
	model = glm::scale(model, glm::vec3(0.16f, 0.1f, 0.004f));             // the 256:160 shape of the image
	drawTexturedMesh(gBox, model, *texCard, 0.4f, 32.0f);
}

// Glass in front of the showcase. It is transparent, so it is drawn after everything solid,
// and it does not write into the depth buffer, so it never hides what is drawn after it.
void drawGlass() {
	glDepthMask(GL_FALSE);
	gShader->setFloat("alpha", 0.2f);

	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.45f, FRONT_Z - 0.01f));
	model = glm::scale(model, glm::vec3(1.1f, 0.9f, 1.0f));
	drawMesh(gQuad, model, glm::vec3(0.8f, 0.9f, 1.0f), 1.0f, 128.0f);

	gShader->setFloat("alpha", 1.0f);
	glDepthMask(GL_TRUE);
}

// Red flash over the screen when an action is not allowed; it fades out as the timer runs down.
// It is transparent, so it is drawn with the glass, after the solid objects.
void drawErrorFlash() {
	if (errorTimer <= 0.0f) return;

	gShader->setInt("unlit", 1);
	gShader->setFloat("alpha", 0.35f * errorTimer / ERROR_TIME);
	glm::mat4 model = glm::translate(glm::mat4(1.0f), SCREEN_CENTER + glm::vec3(0.0f, 0.0f, 0.008f));
	model = glm::scale(model, glm::vec3(SCREEN_SIZE.x - 0.02f, SCREEN_SIZE.y - 0.02f, 1.0f));
	drawMesh(gQuad, model, glm::vec3(0.9f, 0.1f, 0.1f));

	gShader->setInt("unlit", 0);
	gShader->setFloat("alpha", 1.0f);
}

// Spray: three clouds in the color of the perfume leave the nozzle 0.2 s apart,
// one to the left, one straight and one to the right; each grows and fades out
void drawSpray() {
	if (state != STATE_SPRAYING) return;

	glm::vec3 nozzleTip(columnX(selected), 0.94f, FRONT_Z + 0.05f);
	std::vector<SprayCloud> clouds;
	for (int k = 0; k < 3; k++) {
		float t = (sprayT - k * 0.2f) / 1.1f;
		if (t <= 0.0f || t >= 1.0f) continue;
		glm::vec3 pos = nozzleTip + glm::vec3((k - 1) * 0.12f * t, 0.05f * t, 0.6f * t);
		clouds.push_back({ pos, 0.06f + 0.5f * t, 0.9f * (1.0f - t) });
	}

	// Transparent objects go from the farthest to the nearest, so the near ones are mixed over the far ones
	glm::vec3 eye = camera.Position();
	std::sort(clouds.begin(), clouds.end(), [eye](const SprayCloud& a, const SprayCloud& b) {
		return glm::length(a.pos - eye) > glm::length(b.pos - eye);
		});

	// Right and up of the camera in the world are the first two rows of the view matrix
	glm::mat4 view = camera.View();
	gShader->setVec3("camRight", view[0][0], view[1][0], view[2][0]);
	gShader->setVec3("camUp", view[0][1], view[1][1], view[2][1]);

	glm::vec3 tint = glm::mix(glm::vec3(1.0f), PERFUME_COLORS[selected], 0.6f);
	glDepthMask(GL_FALSE);
	gShader->setInt("billboard", 1);
	gShader->setInt("unlit", 1);
	gShader->setInt("useTexture", 1);
	texSpray->Bind();
	for (const SprayCloud& c : clouds) {
		gShader->setVec3("billboardCenter", c.pos.x, c.pos.y, c.pos.z);
		gShader->setVec2("billboardSize", c.size, c.size);
		gShader->setFloat("alpha", c.alpha);
		drawMesh(gQuad, glm::mat4(1.0f), tint);
	}

	gShader->setInt("billboard", 0);
	gShader->setInt("unlit", 0);
	gShader->setInt("useTexture", 0);
	gShader->setFloat("alpha", 1.0f);
	glDepthMask(GL_TRUE);
}

// Semi-transparent name label in the top right corner, in screen pixels like in the 2D project.
// Drawn last and with the depth test off, so nothing in the scene can cover it.
void drawNameLabel() {
	glDisable(GL_DEPTH_TEST);

	gOverlay->Activate();
	gOverlay->setVec2("uScreen", (float)screenW, (float)screenH);
	float margin = screenH * 0.02f;
	float h = screenH * 0.045f;
	float w = h * texName->width / (float)texName->height;
	gOverlay->setVec2("uPos", screenW - margin - w / 2.0f, screenH - margin - h / 2.0f);
	gOverlay->setVec2("uSize", w, h);
	gOverlay->setFloat("uAlpha", 0.75f);
	texName->Bind();
	gQuad->Draw();

	// The depth test goes back to what the user chose with Z
	if (depthTestOn) glEnable(GL_DEPTH_TEST);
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

// Draws one frame: solid objects first, transparent ones after them, the name label over everything
void drawScene() {
	applyDepthAndCulling();

	glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	gShader->Activate();
	setFrameUniforms();

	drawFloor();
	drawMachineBody();
	drawButtons();
	drawPaymentDevices();
	drawBottles();
	drawNozzles();
	drawLightBulb();
	drawScreen();
	drawCoin();
	drawCard();

	// Transparent: the glass and the flash are on the machine, the spray is in front of it
	drawGlass();
	drawErrorFlash();
	drawSpray();

	drawNameLabel();
}

// ---------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------

void createResources() {
	gShader = new Shader("scene.vert", "scene.frag");
	gOverlay = new Shader("overlay.vert", "overlay.frag");
	gQuad = createQuad();
	gBox = createBox();

	gBottle = new Model("res/Bottle_01.obj");

	// Cylinder: bottom, side and top
	std::vector<glm::vec2> cylinderProfile = { { 0.0f, 0.0f },{ 1.0f, 0.0f },{ 1.0f, 1.0f },{ 0.0f, 1.0f } };
	gCylinder = createRoundShape(cylinderProfile, 32);

	texScreen = new Texture("res/screen.png", GL_TEXTURE_2D, GL_TEXTURE0);
	for (int i = 0; i <= PERFUME_COUNT; i++)
		texInfo[i] = new Texture(("res/info_" + std::to_string(i) + ".png").c_str(), GL_TEXTURE_2D, GL_TEXTURE0);
	texDigits = new Texture("res/digits.png", GL_TEXTURE_2D, GL_TEXTURE0);
	texLabelPrice = new Texture("res/label_price.png", GL_TEXTURE_2D, GL_TEXTURE0);
	texLabelPaid = new Texture("res/label_paid.png", GL_TEXTURE_2D, GL_TEXTURE0);
	texLabelRsd = new Texture("res/label_rsd.png", GL_TEXTURE_2D, GL_TEXTURE0);
	// Every texture uses unit 0, so the sampler is set once
	texScreen->texUnit(*gShader, "tex0", 0);

	texName = new Texture("res/name_label.png", GL_TEXTURE_2D, GL_TEXTURE0);
	texName->texUnit(*gOverlay, "tex0", 0);

	texCoin = new Texture("res/coin.png", GL_TEXTURE_2D, GL_TEXTURE0);
	texCard = new Texture("res/card.png", GL_TEXTURE_2D, GL_TEXTURE0);

	texSpray = new Texture("res/spray_cloud.png", GL_TEXTURE_2D, GL_TEXTURE0);

	// Transparency: a new pixel is mixed with what is already drawn, using its alpha
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void deleteResources() {
	gBottle->Delete();
	delete gBottle;
	Mesh* meshes[] = { gQuad, gBox, gCylinder };
	for (Mesh* m : meshes) {
		m->Delete();
		delete m;
	}

	Texture* textures[] = { texScreen, texDigits, texLabelPrice, texLabelPaid, texLabelRsd, texName, texCoin, texCard, texSpray };	for (Texture* t : textures) {
		t->Delete();
		delete t;
	}
	for (Texture* t : texInfo) {
		t->Delete();
		delete t;
	}

	gShader->Delete();
	delete gShader;
	gOverlay->Delete();
	delete gOverlay;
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
	// The full screen window stays visible when another monitor or window gets the focus
	glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);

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
	glfwFocusWindow(window);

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
#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

const float SENSITIVITY = 0.15f;   // degrees per pixel of mouse movement
const float MIN_PITCH = -5.0f;     // a bit below the target, never under the floor
const float MAX_PITCH = 60.0f;
const float MIN_RADIUS = 1.6f;     // never inside the machine
const float MAX_RADIUS = 6.0f;

Camera::Camera(glm::vec3 target, float radius, float yaw, float pitch)
	: target(target), radius(radius), yaw(yaw), pitch(pitch)
{
}

// The same formula as the looking direction from yaw and pitch,
// used as a position on the sphere around the target
glm::vec3 Camera::Position() const
{
	float y = glm::radians(yaw);
	float p = glm::radians(pitch);
	glm::vec3 dir(cos(p) * cos(y), sin(p), cos(p) * sin(y));
	return target + radius * dir;
}

glm::mat4 Camera::View() const
{
	return glm::lookAt(Position(), target, glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::Rotate(float dx, float dy)
{
	yaw += dx * SENSITIVITY;
	pitch += dy * SENSITIVITY;
	if (pitch < MIN_PITCH) pitch = MIN_PITCH;
	if (pitch > MAX_PITCH) pitch = MAX_PITCH;
}

void Camera::Zoom(float amount)
{
	radius -= amount * 0.2f;
	if (radius < MIN_RADIUS) radius = MIN_RADIUS;
	if (radius > MAX_RADIUS) radius = MAX_RADIUS;
}
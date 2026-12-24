#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>

// Camera that moves on a sphere around a target point and always looks at it
class Camera
{
public:
	glm::vec3 target;
	float radius;
	float yaw;     // degrees, around the y axis
	float pitch;   // degrees, up and down

	Camera(glm::vec3 target, float radius, float yaw, float pitch);

	glm::vec3 Position() const;
	glm::mat4 View() const;

	void Rotate(float dx, float dy);   // mouse movement in pixels
	void Zoom(float amount);           // scroll wheel steps
};

#endif
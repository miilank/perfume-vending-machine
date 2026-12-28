#ifndef MESH_H
#define MESH_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <vector>

#include "VAO.h"
#include "VBO.h"
#include "EBO.h"

// One shape on the graphics card. Every vertex has 8 floats:
// position (3), normal (3) and texture coordinate (2).
class Mesh
{
public:
	VAO* vao;
	VBO* vbo;
	EBO* ebo;
	GLsizei indexCount;

	Mesh(std::vector<GLfloat>& vertices, std::vector<GLuint>& indices);

	void Draw();
	void Delete();
};

// 1x1 square in the xy plane, centered at (0,0,0), facing +z
Mesh* createQuad();
// 1x1x1 box centered at (0,0,0); every face has its own 4 vertices and normal
Mesh* createBox();
// Round shape made by turning a profile around the y axis. The profile is the right half
// of the outline: a list of (distance from the y axis, height) points from the bottom to the top.
// It is turned in a full circle around the y axis. The first and the last point lie on the axis
// (distance 0), so the bottom and the top are closed.
Mesh* createRoundShape(const std::vector<glm::vec2>& profile, int segments);

#endif
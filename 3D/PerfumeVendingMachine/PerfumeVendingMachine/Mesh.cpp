#include "Mesh.h"

// Same order as in the 2D project: the VAO is bound first, so it remembers the EBO,
// then the attributes are described: 0 = position, 1 = normal, 2 = texture coordinate
Mesh::Mesh(std::vector<GLfloat>& vertices, std::vector<GLuint>& indices)
{
	indexCount = (GLsizei)indices.size();

	vao = new VAO();
	vao->Bind();
	vbo = new VBO(vertices.data(), vertices.size() * sizeof(GLfloat));
	ebo = new EBO(indices.data(), indices.size() * sizeof(GLuint));

	GLsizeiptr stride = 8 * sizeof(float);
	vao->LinkAttrib(*vbo, 0, 3, GL_FLOAT, stride, (void*)0);
	vao->LinkAttrib(*vbo, 1, 3, GL_FLOAT, stride, (void*)(3 * sizeof(float)));
	vao->LinkAttrib(*vbo, 2, 2, GL_FLOAT, stride, (void*)(6 * sizeof(float)));

	vao->Unbind();
	vbo->Unbind();
	ebo->Unbind();
}

void Mesh::Draw()
{
	vao->Bind();
	glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
}

void Mesh::Delete()
{
	vao->Delete();
	vbo->Delete();
	ebo->Delete();
	delete vao;
	delete vbo;
	delete ebo;
}

// Adds one vertex to the list: position, normal, texture coordinate
static void addVertex(std::vector<GLfloat>& v, glm::vec3 p, glm::vec3 n, glm::vec2 uv)
{
	v.insert(v.end(), { p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y });
}

Mesh* createQuad()
{
	std::vector<GLfloat> v;
	glm::vec3 n(0.0f, 0.0f, 1.0f);
	// Counter-clockwise when looked at from the front (+z), like the square in the 2D project
	addVertex(v, glm::vec3(-0.5f, -0.5f, 0.0f), n, glm::vec2(0.0f, 0.0f));
	addVertex(v, glm::vec3(0.5f, -0.5f, 0.0f), n, glm::vec2(1.0f, 0.0f));
	addVertex(v, glm::vec3(0.5f, 0.5f, 0.0f), n, glm::vec2(1.0f, 1.0f));
	addVertex(v, glm::vec3(-0.5f, 0.5f, 0.0f), n, glm::vec2(0.0f, 1.0f));
	std::vector<GLuint> idx = { 0, 1, 2, 0, 2, 3 };
	return new Mesh(v, idx);
}
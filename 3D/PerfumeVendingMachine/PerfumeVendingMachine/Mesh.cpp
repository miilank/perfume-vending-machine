#include "Mesh.h"

#include <glm/gtc/constants.hpp>

#include <cmath>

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

Mesh* createBox()
{
	// For every face: its normal, and the directions "right" and "up" when the face is
	// looked at from outside. right x up = normal, so the 4 corners go counter-clockwise.
	const glm::vec3 faces[6][3] = {
		{ glm::vec3(0.0f,  0.0f,  1.0f), glm::vec3(1.0f, 0.0f,  0.0f), glm::vec3(0.0f, 1.0f,  0.0f) },  // front
		{ glm::vec3(0.0f,  0.0f, -1.0f), glm::vec3(-1.0f, 0.0f,  0.0f), glm::vec3(0.0f, 1.0f,  0.0f) },  // back
		{ glm::vec3(1.0f,  0.0f,  0.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f,  0.0f) },  // right
		{ glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, 0.0f,  1.0f), glm::vec3(0.0f, 1.0f,  0.0f) },  // left
		{ glm::vec3(0.0f,  1.0f,  0.0f), glm::vec3(1.0f, 0.0f,  0.0f), glm::vec3(0.0f, 0.0f, -1.0f) },  // top
		{ glm::vec3(0.0f, -1.0f,  0.0f), glm::vec3(1.0f, 0.0f,  0.0f), glm::vec3(0.0f, 0.0f,  1.0f) },  // bottom
	};

	std::vector<GLfloat> v;
	std::vector<GLuint> idx;
	for (int f = 0; f < 6; f++)
	{
		glm::vec3 n = faces[f][0], right = faces[f][1], up = faces[f][2];
		glm::vec3 center = n * 0.5f;
		GLuint first = (GLuint)(v.size() / 8);

		addVertex(v, center - right * 0.5f - up * 0.5f, n, glm::vec2(0.0f, 0.0f));
		addVertex(v, center + right * 0.5f - up * 0.5f, n, glm::vec2(1.0f, 0.0f));
		addVertex(v, center + right * 0.5f + up * 0.5f, n, glm::vec2(1.0f, 1.0f));
		addVertex(v, center - right * 0.5f + up * 0.5f, n, glm::vec2(0.0f, 1.0f));

		idx.insert(idx.end(), { first, first + 1, first + 2, first, first + 2, first + 3 });
	}
	return new Mesh(v, idx);
}

Mesh* createRoundShape(const std::vector<glm::vec2>& profile, int segments)
{
	std::vector<GLfloat> v;
	std::vector<GLuint> idx;

	for (size_t k = 0; k + 1 < profile.size(); k++)
	{
		glm::vec2 a = profile[k];       // lower point of this part of the profile
		glm::vec2 b = profile[k + 1];   // upper point

		// Normal of this part in the profile plane: the part (dr, dy) turned by 90 degrees outward
		glm::vec2 d = b - a;
		glm::vec2 n2 = glm::normalize(glm::vec2(d.y, -d.x));

		// Two rings of vertices (a and b) for every angle; every part has its own vertices,
		// so the normals are sharp where two parts meet
		GLuint first = (GLuint)(v.size() / 8);
		for (int s = 0; s <= segments; s++)
		{
			float angle = glm::two_pi<float>() * s / segments;
			float c = cos(angle), sn = sin(angle);
			glm::vec3 normal(n2.x * c, n2.y, n2.x * sn);
			float u = (float)s / segments;
			addVertex(v, glm::vec3(a.x * c, a.y, a.x * sn), normal, glm::vec2(u, (float)k / (profile.size() - 1)));
			addVertex(v, glm::vec3(b.x * c, b.y, b.x * sn), normal, glm::vec2(u, (float)(k + 1) / (profile.size() - 1)));
		}

		// One quad (two triangles) between angle s and s+1, counter-clockwise from outside
		for (int s = 0; s < segments; s++)
		{
			GLuint a0 = first + 2 * s, b0 = a0 + 1;
			GLuint a1 = a0 + 2, b1 = a0 + 3;
			idx.insert(idx.end(), { a0, b0, a1, a1, b0, b1 });
		}
	}
	return new Mesh(v, idx);
}
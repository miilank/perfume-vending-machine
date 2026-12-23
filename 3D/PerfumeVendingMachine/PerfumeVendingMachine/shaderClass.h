#ifndef SHADER_CLASS_H
#define SHADER_CLASS_H

#include <GL/glew.h>

#include <string>
#include <glm/glm.hpp>

std::string get_file_contents(const char* filename);

class Shader
{
public:
	GLuint ID;

	Shader(const char* vertexFile, const char* fragmentFile);

	void Activate();
	void Delete();

	void setInt(const char* name, int value);
	void setFloat(const char* name, float value);
	void setVec2(const char* name, float x, float y);
	void setVec3(const char* name, float x, float y, float z);
	void setVec4(const char* name, float x, float y, float z, float w);

	void setMat3(const char* name, const glm::mat3& m);
	void setMat4(const char* name, const glm::mat4& m);

private:
	void compileErrors(GLuint shader, const char* type);
};

#endif
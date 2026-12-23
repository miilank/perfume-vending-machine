#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

out vec3 Normal;

uniform mat4 model;        // object -> world
uniform mat4 view;         // world -> camera
uniform mat4 projection;   // camera -> clip space (perspective)

void main()
{
	Normal = aNormal;
	gl_Position = projection * view * model * vec4(aPos, 1.0);
}
#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTex;

// Everything the lighting needs is in world space
out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;   // turns normals with the object, without bending them when it is scaled

uniform int billboard;       // 1 = a quad that always faces the camera (spray clouds)
uniform vec3 billboardCenter;
uniform vec2 billboardSize;
uniform vec3 camRight;       // right and up directions of the camera, in the world
uniform vec3 camUp;

void main()
{
	vec3 worldPos;
	if (billboard == 1) {
		// The corner of the quad is put along the camera's right and up, so the quad faces the camera
		worldPos = billboardCenter + camRight * aPos.x * billboardSize.x + camUp * aPos.y * billboardSize.y;
	}
	else {
		worldPos = vec3(model * vec4(aPos, 1.0));
	}

	FragPos = worldPos;
	Normal = normalMatrix * aNormal;
	TexCoord = aTex;
	gl_Position = projection * view * vec4(worldPos, 1.0);
}
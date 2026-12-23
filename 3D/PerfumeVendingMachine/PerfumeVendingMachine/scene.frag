#version 330 core

in vec3 Normal;

out vec4 FragColor;

// Until there is lighting, the color shows which way a face is turned:
// every axis of the normal becomes one color channel
void main()
{
	FragColor = vec4(Normal * 0.5 + 0.5, 1.0);
}
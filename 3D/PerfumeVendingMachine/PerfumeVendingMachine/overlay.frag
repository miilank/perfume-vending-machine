#version 330 core

in vec2 texCoord;

out vec4 FragColor;

uniform sampler2D tex0;
uniform float uAlpha;

void main()
{
	vec4 color = texture(tex0, texCoord);
	color.a *= uAlpha;
	if (color.a < 0.003)
		discard;
	FragColor = color;
}
#version 330 core

layout (location = 0) in vec3 aPos; // corner of the 1x1 quad, from -0.5 to 0.5; only x and y are used
layout (location = 2) in vec2 aTex; // which corner of the image belongs to this corner

out vec2 texCoord;

uniform vec2 uScreen; // screen size in pixels
uniform vec2 uPos;    // center of the element in pixels
uniform vec2 uSize;   // width and height of the element in pixels

void main()
{
	// The quad is scaled to the element size and moved to its center, in pixels
	vec2 pixel = uPos + aPos.xy * uSize;
	// Pixels to NDC: 0 becomes -1, the middle becomes 0, the full width becomes 1
	vec2 ndc = pixel / uScreen * 2.0 - 1.0;
	gl_Position = vec4(ndc, 0.0, 1.0);
	texCoord = aTex;
}
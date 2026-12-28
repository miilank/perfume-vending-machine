#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

// How the surface reacts to light
struct Material {
	vec3 color;        // color in diffuse and ambient light
	float specular;    // how strong the highlight is (0 = no shine at all)
	float shininess;   // how small and sharp the highlight is
};

// Light that comes from one direction everywhere, like light from the room
struct DirLight {
	vec3 direction;    // direction in which the light travels
	vec3 color;
};

// Light from one point that gets weaker with distance, like a bulb
struct PointLight {
	vec3 position;
	vec3 color;
	float constant;
	float linear;
	float quadratic;
};

uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLight;
uniform vec3 ambient;     // light that reaches everything a little
uniform vec3 viewPos;     // camera position, for the highlight
uniform int unlit;        // 1 = draw the color as it is (the bulb)
uniform float alpha;      // transparency of the whole object

uniform int useTexture;   // 1 = the color comes from the texture
uniform sampler2D tex0;
uniform vec4 uvRect;      // part of the image to use: start (xy) and size (zw); whole image is 0,0,1,1

// Diffuse and specular part of one light. lightDir points from the surface to the light.
vec3 lightContribution(vec3 lightDir, vec3 lightColor, vec3 normal, vec3 viewDir, vec3 color)
{
	// Diffuse: the more the surface faces the light, the brighter it is
	float diff = max(dot(normal, lightDir), 0.0);

	// Specular: bright spot where the reflected light goes into the camera
	vec3 reflectDir = reflect(-lightDir, normal);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

	return lightColor * (diff * color + spec * material.specular);
}

void main()
{
	vec4 base = vec4(material.color, alpha);
	if (useTexture == 1)
		base *= texture(tex0, uvRect.xy + TexCoord * uvRect.zw);

	// Fully transparent pixels of an image (corners, space around the text) are thrown away
	if (base.a < 0.01)
		discard;

	if (unlit == 1) {
		FragColor = base;
		return;
	}

	// The interpolated normal is not of length 1 any more, so it is normalized again
	vec3 normal = normalize(Normal);
	vec3 viewDir = normalize(viewPos - FragPos);

	vec3 result = ambient * base.rgb;

	result += lightContribution(normalize(-dirLight.direction), dirLight.color, normal, viewDir, base.rgb);

	vec3 toLight = pointLight.position - FragPos;
	float distance = length(toLight);
	float attenuation = 1.0 / (pointLight.constant + pointLight.linear * distance + pointLight.quadratic * distance * distance);
	result += attenuation * lightContribution(toLight / distance, pointLight.color, normal, viewDir, base.rgb);

	FragColor = vec4(result, base.a);
}
#ifndef MODEL_CLASS_H
#define MODEL_CLASS_H

#include <glm/glm.hpp>

#include <string>
#include <vector>

#include <assimp/scene.h>

#include "Mesh.h"

// 3D model loaded from a file (.obj) with Assimp
// Every part of the file becomes one Mesh with the usual 8 floats per vertex,
// so a model is drawn exactly like the meshes made in code.
class Model
{
public:
	std::vector<Mesh*> meshes;
	glm::vec3 minCorner;   // box around the whole model, in the units of the file
	glm::vec3 maxCorner;

	Model(const std::string& path);

	// Moves the model so the middle of its bottom is at (0,0,0) and scales it to the given height,
	// so a model from any program fits the scene no matter what units it was made in
	glm::mat4 FitToHeight(float height) const;

	void Draw();
	void Delete();

private:
	void processNode(aiNode* node, const aiScene* scene);
	Mesh* processMesh(aiMesh* mesh);
};

#endif
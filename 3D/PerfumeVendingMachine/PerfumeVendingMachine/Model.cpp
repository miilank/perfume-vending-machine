#include "Model.h"

#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>

#include <iostream>

Model::Model(const std::string& path)
{
	minCorner = glm::vec3(1e9f);
	maxCorner = glm::vec3(-1e9f);

	// Triangulate: every face becomes triangles. GenSmoothNormals: normals are made if the file has none.
	Assimp::Importer importer;
	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices);
	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
		std::cout << "Failed to load model: " << path << " (" << importer.GetErrorString() << ")" << std::endl;
		minCorner = glm::vec3(0.0f);
		maxCorner = glm::vec3(1.0f);
		return;
	}
	processNode(scene->mRootNode, scene);
}

// A file is a tree of nodes; every node points to some of the meshes and has child nodes
void Model::processNode(aiNode* node, const aiScene* scene)
{
	for (unsigned int i = 0; i < node->mNumMeshes; i++)
		meshes.push_back(processMesh(scene->mMeshes[node->mMeshes[i]]));
	for (unsigned int i = 0; i < node->mNumChildren; i++)
		processNode(node->mChildren[i], scene);
}

// Copies one Assimp mesh into our layout: position, normal, texture coordinate
Mesh* Model::processMesh(aiMesh* mesh)
{
	std::vector<GLfloat> v;
	std::vector<GLuint> idx;

	for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
		aiVector3D p = mesh->mVertices[i];
		aiVector3D n = mesh->HasNormals() ? mesh->mNormals[i] : aiVector3D(0.0f, 1.0f, 0.0f);
		aiVector3D uv = mesh->mTextureCoords[0] ? mesh->mTextureCoords[0][i] : aiVector3D(0.0f, 0.0f, 0.0f);
		v.insert(v.end(), { p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y });

		minCorner = glm::min(minCorner, glm::vec3(p.x, p.y, p.z));
		maxCorner = glm::max(maxCorner, glm::vec3(p.x, p.y, p.z));
	}
	for (unsigned int i = 0; i < mesh->mNumFaces; i++)
		for (unsigned int j = 0; j < mesh->mFaces[i].mNumIndices; j++)
			idx.push_back(mesh->mFaces[i].mIndices[j]);

	return new Mesh(v, idx);
}

glm::mat4 Model::FitToHeight(float height) const
{
	float scale = height / (maxCorner.y - minCorner.y);
	glm::vec3 bottomCenter((minCorner.x + maxCorner.x) / 2.0f, minCorner.y, (minCorner.z + maxCorner.z) / 2.0f);
	glm::mat4 m = glm::scale(glm::mat4(1.0f), glm::vec3(scale));
	return glm::translate(m, -bottomCenter);
}

void Model::Draw()
{
	for (Mesh* m : meshes)
		m->Draw();
}

void Model::Delete()
{
	for (Mesh* m : meshes) {
		m->Delete();
		delete m;
	}
	meshes.clear();
}
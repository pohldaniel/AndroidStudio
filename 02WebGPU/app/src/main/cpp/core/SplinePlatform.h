#pragma once
#include <Physics/BltContext.h>
#include "SplinePath.h"

class SplinePlatform {

public:

	SplinePlatform();
	~SplinePlatform();
	void fixedUpdate(float fdt);

	void initialize(SplinePath* splinePath, btCollisionObject* collisionObject);

	btCollisionObject* getCollisionObject();

protected:

	SplinePath* m_splinePath;
	btCollisionObject* m_collisionObject;
	SceneNode* m_controlNode;

	glm::vec3 m_prevPos;
	glm::vec3 m_curPos;
	glm::mat4 m_prevMat;
	glm::mat4 m_curMat;
	float m_rotation;
};
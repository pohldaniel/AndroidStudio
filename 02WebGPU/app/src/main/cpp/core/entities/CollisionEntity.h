#pragma once

#include <Physics/BltContext.h>
#include <scene/CollisionNode.h>
#include "Entity.h"

class CollisionEntity : public CollisionNode, public Entity {

public:

	CollisionEntity(btCollisionObject* collisionObject);
	~CollisionEntity();

	void update(float dt) override;
	void fixedUpdate(float fdt) override;
};
#include "CollisionEntity.h"

CollisionEntity::CollisionEntity(btCollisionObject* collisionObject) : CollisionNode(collisionObject){

}

CollisionEntity::~CollisionEntity() {

}

void CollisionEntity::update(float dt) {

}

void CollisionEntity::fixedUpdate(float fdt) {
    if (!m_isActive) return;

    m_collisionObject->setWorldTransform(BltContext::BtTransform(getPosition(), getOrientation()));
}
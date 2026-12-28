#include "KinematicCharacterController.h"

const float STEP_HEIGHT = 0.65f;
const float JUMP_HEIGHT = 4.0f;
const float FALL_SPEED = 55.0f;
const float JUMP_SPEED = 12.0f;
const float MAX_SLOPE = 45.0f;
const float DEFAULT_DAMPING = 0.2f;
const glm::vec3 KINEMATIC_GRAVITY(0.0f, -14.0f, 0.0f);

KinematicCharacterController::KinematicCharacterController(btConvexShape* shape, int collisionFilterGroup, int collisionFilterMask)
	: m_colFilter(collisionFilterGroup)
	, m_colMask(collisionFilterMask)
	, m_gravity(KINEMATIC_GRAVITY)
	, m_stepHeight(STEP_HEIGHT)
	, m_maxJumpHeight(JUMP_HEIGHT)
	, m_fallSpeed(FALL_SPEED)
	, m_jumpSpeed(JUMP_SPEED)
	, m_maxSlope(MAX_SLOPE)
	, m_linearDamping(DEFAULT_DAMPING)
	, m_angularDamping(DEFAULT_DAMPING)
	, m_colShapeOffset(glm::vec3(0.0f, 0.0f, 0.0f))
	, m_reapplyAttributes(false),
	m_collisionShape(shape ? shape : new btCapsuleShape(0.7f * 0.5f, std::max(1.8f - 0.7f, 0.0f))){

	m_pairCachingGhostObject = std::make_unique<btPairCachingGhostObject>();
	m_pairCachingGhostObject->setCollisionFlags(btCollisionObject::CF_CHARACTER_OBJECT);

	m_position = glm::vec3(28.0f, 8.84f, -4.0f);
	m_rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

	physicsWorld_ = bltContext.dynamicsWorld;

	m_ghostPairCallback = new btGhostPairCallback();
	physicsWorld_->getBroadphase()->getOverlappingPairCache()->setInternalGhostPairCallback(m_ghostPairCallback);

	addKinematicToWorld();
}

KinematicCharacterController::~KinematicCharacterController() {
	releaseKinematic();

	// Delete GhostPair callback
	if (m_ghostPairCallback) {
		delete m_ghostPairCallback;
		m_ghostPairCallback = nullptr;
	}
	physicsWorld_->getBroadphase()->getOverlappingPairCache()->setInternalGhostPairCallback(nullptr);
}

void KinematicCharacterController::addKinematicToWorld(){
	if (physicsWorld_){
		if (!m_kinematicCharacterController){
			m_pairCachingGhostObject->setCollisionShape(m_collisionShape);			
			m_kinematicCharacterController.reset(new btKinematicCharacterController(m_pairCachingGhostObject.get(), m_collisionShape, m_stepHeight, btVector3(0.0f, 1.0f, 0.0f)));
			m_colShapeOffset = glm::vec3(0.0f, 0.84f, 0.0f);
			// apply default settings
			applySettings();

			physicsWorld_->addCollisionObject(m_pairCachingGhostObject.get(), m_colFilter, m_colMask);
			physicsWorld_->addAction(m_kinematicCharacterController.get());
		}
	}
}

void KinematicCharacterController::applySettings(bool reapply){
	m_kinematicCharacterController->setGravity(BltContext::VectorFrom(m_gravity));
	m_kinematicCharacterController->setLinearDamping(m_linearDamping);
	m_kinematicCharacterController->setAngularDamping(m_angularDamping);
	m_kinematicCharacterController->setStepHeight(m_stepHeight);
	m_kinematicCharacterController->setMaxJumpHeight(m_maxJumpHeight);
	m_kinematicCharacterController->setMaxSlope((glm::pi<float>() / 180.0f) * m_maxSlope);
	m_kinematicCharacterController->setJumpSpeed(m_jumpSpeed);
	m_kinematicCharacterController->setFallSpeed(m_fallSpeed);

	if (reapply && m_pairCachingGhostObject){
		physicsWorld_->removeCollisionObject(m_pairCachingGhostObject.get());
		physicsWorld_->addCollisionObject(m_pairCachingGhostObject.get(), m_colFilter, m_colMask);
	}

	setTransform(m_position, m_rotation);
}

void KinematicCharacterController::releaseKinematic(){
	if (m_kinematicCharacterController){
		removeKinematicFromWorld();
	}

	m_kinematicCharacterController.reset();
	m_pairCachingGhostObject.reset();
}

void KinematicCharacterController::removeKinematicFromWorld(){
	if (m_kinematicCharacterController && physicsWorld_){
		physicsWorld_->removeCollisionObject(m_pairCachingGhostObject.get());
		physicsWorld_->removeAction(m_kinematicCharacterController.get());
	}
}

void KinematicCharacterController::setTransform(const glm::vec3& position, const glm::quat& rotation){
	btTransform worldTrans;
	worldTrans.setIdentity();
	worldTrans.setRotation(BltContext::QuaternionFrom(rotation));
	worldTrans.setOrigin(BltContext::VectorFrom(position));
	m_pairCachingGhostObject->setWorldTransform(worldTrans);
}

const glm::vec3& KinematicCharacterController::getPosition() const {
	btTransform t = m_pairCachingGhostObject->getWorldTransform();
	const btVector3& p = t.getOrigin();
	m_position = glm::vec3(p[0], p[1], p[2]) - m_colShapeOffset;
	return m_position;
}

const btVector3 KinematicCharacterController::getBtPosition() const {
	btTransform t = m_pairCachingGhostObject->getWorldTransform();
	return t.getOrigin();
}

const glm::quat& KinematicCharacterController::getRotation() const {
	btTransform t = m_pairCachingGhostObject->getWorldTransform();
	const btQuaternion q = t.getRotation();
	m_rotation = glm::quat(q.w(), q.x(), q.y(), q.z());
	return m_rotation;
}

const btQuaternion KinematicCharacterController::getBtRotation() const {
	btTransform t = m_pairCachingGhostObject->getWorldTransform();
	return t.getRotation();
}

const btTransform& KinematicCharacterController::getTransform() const {
	return m_pairCachingGhostObject->getWorldTransform();
}

void KinematicCharacterController::getTransform(glm::vec3& position, glm::quat& rotation) {
	btTransform worldTrans = m_pairCachingGhostObject->getWorldTransform();
	const btQuaternion q = worldTrans.getRotation();
	const btVector3& p = worldTrans.getOrigin();
	rotation = glm::quat(q.w(), q.x(), q.y(), q.z());
	position = { p[0], p[1], p[2] };
}

bool KinematicCharacterController::onGround() const {
	return m_kinematicCharacterController->onGround();
}

void KinematicCharacterController::setWalkDirection(const glm::vec3& walkDir) {
	m_kinematicCharacterController->setWalkDirection(BltContext::VectorFrom(walkDir));
}

void KinematicCharacterController::jump(const glm::vec3&jump) {
	m_kinematicCharacterController->jump(BltContext::VectorFrom(jump));
}

void KinematicCharacterController::debugDrawContacts() {

	btManifoldArray	manifoldArray;
	btBroadphasePairArray& pairArray = m_pairCachingGhostObject->getOverlappingPairCache()->getOverlappingPairArray();
	int numPairs = pairArray.size();
	for (int i = 0; i < numPairs; i++) {
		manifoldArray.clear();

		const btBroadphasePair& pair = pairArray[i];

		btBroadphasePair* collisionPair = physicsWorld_->getBroadphase()->getOverlappingPairCache()->findPair(pair.m_pProxy0, pair.m_pProxy1);
		if (!collisionPair)
			continue;

		if (collisionPair->m_algorithm)
			collisionPair->m_algorithm->getAllContactManifolds(manifoldArray);

		for (int j = 0; j < manifoldArray.size(); j++) {
			btPersistentManifold* manifold = manifoldArray[j];
			for (int p = 0; p < manifold->getNumContacts(); p++) {
				const btManifoldPoint&pt = manifold->getContactPoint(p);
				btVector3 color(255, 255, 255);
				physicsWorld_->getDebugDrawer()->drawContactPoint(pt.getPositionWorldOnB(), pt.m_normalWorldOnB, pt.getDistance(), pt.getLifeTime(), color);
			}
		}
	}
}

void KinematicCharacterController::setUserPointer(void* userPointer) {
	m_pairCachingGhostObject.get()->setUserPointer(userPointer);
}

void KinematicCharacterController::setPosition(const glm::vec3& position) {
	m_position = position;
	setTransform(m_position, m_rotation);
}

void KinematicCharacterController::setOrientation(const glm::quat& orientation) {
	m_rotation = orientation;
	setTransform(m_position, m_rotation);
}

void KinematicCharacterController::setLinearVelocity(const glm::vec3& velocity) {
	m_kinematicCharacterController->setLinearVelocity(BltContext::VectorFrom(velocity));
}

glm::vec3 KinematicCharacterController::getLinearVelocity() const {
	btVector3 v = m_kinematicCharacterController->getLinearVelocity();
	return { v[0], v[1], v[2] };
}

btPairCachingGhostObject* KinematicCharacterController::getPairCachingGhostObject() const{
	return m_pairCachingGhostObject.get();
}
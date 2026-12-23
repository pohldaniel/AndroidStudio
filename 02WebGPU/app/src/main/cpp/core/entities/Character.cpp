#include <glm/gtc/epsilon.hpp>
#include <glm/gtc/quaternion.hpp>

#include <scene/AnimationNode.h>

#include "Character.h"
#include "KinematicCharacterController.h"
#include "MovingPlatform.h"
#include "Lift.h"

Character::Character(const AnimatedModel& ainamtedModel, Lift* lift, Camera& camera) :
    AnimatedEntity(ainamtedModel),
    m_onGround(false),
	m_okToJump(true),
	m_inAirTimer(0.0f),
	m_jumpStarted(false),
	camera(camera) {

	m_kinematicController = new KinematicCharacterController(nullptr, Physics::collisiontypes::CHARACTER, Physics::collisiontypes::FLOOR);
	m_kinematicController->setUserPointer(this);
	m_lift = lift;
}

Character::~Character() {
	delete m_kinematicController;
	delete m_animationController;
}

const btVector3 Character::getBtPosition() const {
	return m_kinematicController->getBtPosition();
}

void Character::setPosition(const glm::vec3& position) {
	SceneNode::setPosition(position);
	if (m_kinematicController) {
		m_kinematicController->setPosition(position + glm::vec3(0.0f, 0.84f, 0.0f));
	}
}

void Character::setOrientation(const glm::quat& orientation) {
	SceneNode::setOrientation(orientation);
	if (m_kinematicController) {
		m_kinematicController->setOrientation(orientation);
	}
}

void Character::update(const float dt) {
	AnimatedEntity::update(dt);
}

void Character::fixedUpdate(float fdt) {
    if (!m_onGround)
        m_inAirTimer += fdt;
    else
        m_inAirTimer = 0.0f;
    bool softGrounded = m_inAirTimer < INAIR_THRESHOLD_TIME;
    m_onGround = m_kinematicController->onGround();

    const glm::quat& rot = getOrientation();
    glm::vec3 moveDir = m_input.moveDir;

	if (glm::dot(moveDir, moveDir) > 0.0f)
		moveDir = glm::normalize(moveDir);

	m_curMoveDir = rot * moveDir;

	m_kinematicController->setWalkDirection(m_curMoveDir * (softGrounded ? MOVE_FORCE : INAIR_MOVE_FORCE));

	if (softGrounded){
		m_isJumping = false;
		if (m_input.jumpPressed){
			m_isJumping = true;
			if (m_okToJump){
				m_okToJump = false;
				m_jumpStarted = true;
				m_kinematicController->jump();

				m_animationController->stopLayer(0);
				m_animationController->playExclusive("beta_jump_start", 0, false, 0.2f);
				m_animationController->setTime("beta_jump_start", 0);
			}
		}else{
			m_okToJump = true;
		}
	}

	if (!m_onGround || m_jumpStarted){
		if (m_jumpStarted){
			if (m_animationController->isAtEnd("beta_jump_start")){
				m_animationController->playExclusive("beta_jump_loop", 0, true, 0.3f);
				m_animationController->setTime("beta_jump_loop", 0);
				m_jumpStarted = false;
			}
		}else{
			const float maxDistance = 50.0f;
			const float segmentDistance = 10.01f;
			PhysicsRaycastResult result;
			const glm::vec3& pos  = getPosition();
			Physics::RaycastSingleSegmented(result, {pos[0], pos[1], pos[2]}, {0.0f, -1.0f,  0.0f}, maxDistance, segmentDistance, Physics::collisiontypes::RAY, Physics::collisiontypes::FLOOR);

			if (result.distance > 0.7f) {
				m_animationController->playExclusive("beta_jump_loop", 0, true, 0.2f);
			}else if (result.body == NULL){

            }
		}
	}else{
		if (softGrounded && !glm::all(glm::epsilonEqual(moveDir, glm::vec3(0.0f), EPSILON))){
			m_animationController->playExclusive("beta_run", 0, true, 0.2f);
		}else{
			m_animationController->playExclusive("beta_idle", 0, true, 0.2f);
		}
	}
    clearInputTriggers();
}

void Character::fixedPostUpdate(float fdt) {
	if (m_movingData[0] == m_movingData[1]) {
		glm::mat4 delta = m_movingData[0].m_transform * glm::inverse(m_movingData[1].m_transform);
		glm::vec3 kPos;
		glm::quat kRot;
		m_kinematicController->getTransform(kPos, kRot);

		glm::mat4 matKC = glm::translate(glm::mat4(1.0f), kPos) * glm::mat4_cast(kRot);
		matKC = delta * matKC;

		glm::vec3 newPos = glm::vec3(matKC[3]);
		glm::quat newRot = glm::quat_cast(matKC);
		m_kinematicController->setTransform(newPos, newRot);

		glm::quat deltaRot = glm::normalize(glm::quat_cast(delta));
		glm::vec3 forward = deltaRot * glm::vec3(0.0f, 0.0f, -1.0f);
		float deltaYaw = atan2(-forward.x, -forward.z);

		rotate(glm::angleAxis(deltaYaw, glm::vec3(0.0f, 1.0f, 0.0f)));
		camera.rotate(glm::degrees(deltaYaw) / camera.getRotationSpeed(), 0.0f, newPos);
	}
	setPosition(m_kinematicController->getPosition());

	m_movingData[1] = m_movingData[0];
	m_movingData[0].m_node = nullptr;
}

void Character::nodeOnMovingPlatform(SceneNode* node) {
	m_movingData[0].m_node = node;
	m_movingData[0].m_transform = node->getWorldTransformation();
}

void Character::processCollision() {
	m_characterTriggerResultButton.prevCollision.first = m_characterTriggerResultButton.currentCollision.first;
	m_characterTriggerResultButton.prevCollision.second = m_characterTriggerResultButton.currentCollision.second;
}

void Character::handleCollision(btCollisionObject* collisionObject) {
	Physics::GetDynamicsWorld()->contactPairTest(m_kinematicController->getPairCachingGhostObject(), collisionObject, m_characterTriggerResult);
}

void Character::handleCollisionButton(btCollisionObject* collisionObject) {
	m_characterTriggerResultButton.currentCollision = std::make_pair(nullptr, nullptr);
	Physics::GetDynamicsWorld()->contactPairTest(m_kinematicController->getPairCachingGhostObject(), collisionObject, m_characterTriggerResultButton);
}

void Character::handleCollisionWeapon(btCollisionObject* collisionObject) {

}

void Character::beginCollision() {
	if (m_characterTriggerResultButton.currentCollision.first && m_characterTriggerResultButton.prevCollision.second == nullptr) {
		Lift* lift = reinterpret_cast<Lift*>(m_characterTriggerResultButton.currentCollision.second->getUserPointer());
		lift->handleButtonStartCollision();
	}
}

void Character::endCollision() {
	if (m_characterTriggerResultButton.currentCollision.first == nullptr && m_characterTriggerResultButton.prevCollision.second) {
		Lift* lift = reinterpret_cast<Lift*>(m_characterTriggerResultButton.prevCollision.second->getUserPointer());
		lift->handleButtonEndCollision();
	}
}

btScalar Character::CharacterTriggerCallback::addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* colObj0Wrap, int partId0, int index0, const btCollisionObjectWrapper* colObj1Wrap, int partId1, int index1) {
	Character* character = reinterpret_cast<Character*>(colObj0Wrap->getCollisionObject()->getUserPointer());
	SceneNode* model = reinterpret_cast<SceneNode*>(colObj1Wrap->getCollisionObject()->getUserPointer());
	character->nodeOnMovingPlatform(model);
	return 0;
}

btScalar Character::CharacterTriggerCallbackButton::addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* colObj0Wrap, int partId0, int index0, const btCollisionObjectWrapper* colObj1Wrap, int partId1, int index1) {
	currentCollision.first = colObj0Wrap->getCollisionObject();
	currentCollision.second = colObj1Wrap->getCollisionObject();
	return 0;
}

void Character::setInput(const CharacterInput& input) {
    m_input.moveDir = input.moveDir;
    m_input.jumpPressed = input.jumpPressed;
    m_input.equipPressed |= input.equipPressed;
    m_input.attackPressed |= input.attackPressed;
}

void Character::clearInputTriggers() {
    m_input.attackPressed = false;
    m_input.equipPressed = false;
}
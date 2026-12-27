#pragma once
#include <Physics/BltContext.h>
#include <animation/AnimationController.h>
#include <entities/AnimatedEntity.h>
#include <scene/SceneNode.h>
#include <Camera.h>

enum CharacterAction : unsigned int {
	Action_Attack = 0,
	Action_Equip  = 1
};

struct CharacterInput {
	glm::vec3 moveDir = glm::vec3(0.0f);
	bool jumpPressed = false;
	bool attackPressed = false;
	bool equipPressed = false;
};

class Lift;
class KinematicCharacterController;
class Character : public AnimatedEntity {

	struct MovingData {
		MovingData() : m_node(nullptr) {}

		MovingData& operator =(const MovingData& rhs) {
			m_node = rhs.m_node;
			m_transform = rhs.m_transform;
			return *this;
		}

		bool operator == (const MovingData& rhs) {
			return (m_node && m_node == rhs.m_node);
		}

		SceneNode* m_node;
		glm::mat4 m_transform;
	};

	struct CharacterTriggerCallback : public btCollisionWorld::ContactResultCallback {
		CharacterTriggerCallback() {}
		btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* colObj0Wrap, int partId0, int index0, const btCollisionObjectWrapper* colObj1Wrap, int partId1, int index1) override;
	};

	struct CharacterTriggerCallbackButton : public btCollisionWorld::ContactResultCallback {
		CharacterTriggerCallbackButton() {}
		btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* colObj0Wrap, int partId0, int index0, const btCollisionObjectWrapper* colObj1Wrap, int partId1, int index1) override;

		std::pair<const btCollisionObject*, const btCollisionObject*> currentCollision;
		std::pair<const btCollisionObject*, const btCollisionObject*> prevCollision;
	};

public:

	Character(const AnimatedModel& ainamtedModel, Lift* lift, Camera& camera);
	virtual ~Character();

	void update(const float dt) override;
	void fixedUpdate(float fdt) override;
	void fixedPostUpdate(float fdt);
	virtual void handleCollisionWeapon(btCollisionObject* collisionObject);

	void handleCollision(btCollisionObject* collisionObject);
	void handleCollisionButton(btCollisionObject* collisionObject);

	void processCollision();
	void beginCollision();
	void endCollision();

	const btVector3 getBtPosition() const;
	void setPosition(const glm::vec3& position) override;
	void setOrientation(const glm::quat& orientation) override;
	void setInput(const CharacterInput& input);
	void clearInputTriggers();

protected:

	const float MOVE_FORCE = 0.2f;
	const float INAIR_MOVE_FORCE = 0.06f;
	const float BRAKE_FORCE = 0.2f;
	const float JUMP_FORCE = 7.0f;
	const float YAW_SENSITIVITY = 0.1f;
	const float INAIR_THRESHOLD_TIME = 0.1f;

	void nodeOnMovingPlatform(SceneNode *node);

	bool m_onGround;
	bool m_okToJump;
	float m_inAirTimer;
	glm::vec3 m_curMoveDir;
	bool m_isJumping;
	bool m_jumpStarted;
	CharacterInput m_input;

	KinematicCharacterController* m_kinematicController;

	MovingData m_movingData[2];
	CharacterTriggerCallback m_characterTriggerResult;
	CharacterTriggerCallbackButton m_characterTriggerResultButton;
	Lift* m_lift;
	Camera& camera;
};

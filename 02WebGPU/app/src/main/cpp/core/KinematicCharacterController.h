#pragma once
#include <memory>
#include <Physics/BltContext.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/constants.hpp>

class KinematicCharacterController {

public:

	KinematicCharacterController(btConvexShape* shape = nullptr, int collisionFilterGroup = 1, int collisionFilterMask = -1);
	virtual ~KinematicCharacterController();
	
	void debugDrawContacts();
	bool onGround() const;
	void jump(const glm::vec3& jump = glm::vec3(0.0f, 0.0f, 0.0f));
	void setLinearVelocity(const glm::vec3& velocity);
	void setWalkDirection(const glm::vec3& walkDir);
	void setUserPointer(void* userPointer);
	void setPosition(const glm::vec3& position);
	void setOrientation(const glm::quat& orientation);

	const glm::vec3& getPosition() const;
	const btVector3 getBtPosition() const;
	const glm::quat& getRotation() const;
	const btQuaternion getBtRotation() const;
	glm::vec3 getLinearVelocity() const;
	void setTransform(const glm::vec3& position, const glm::quat& rotation);

	const btTransform& getTransform() const;
	void getTransform(glm::vec3& position, glm::quat& rotation);
	btPairCachingGhostObject* getPairCachingGhostObject() const;

private:

	void addKinematicToWorld();
	void releaseKinematic();
	void removeKinematicFromWorld();
	void applySettings(bool reapply = false);


	int m_colFilter;
	int m_colMask;
	float m_stepHeight;
	float m_maxJumpHeight;
	float m_jumpSpeed;
	float m_fallSpeed;
	float m_maxSlope;
	float m_linearDamping;
	float m_angularDamping;
	glm::vec3 m_gravity;

	btDiscreteDynamicsWorld* physicsWorld_;

	std::unique_ptr<btPairCachingGhostObject> m_pairCachingGhostObject;
	std::unique_ptr<btKinematicCharacterController> m_kinematicCharacterController;

	btGhostPairCallback* m_ghostPairCallback;
	btConvexShape* m_collisionShape;
	mutable glm::vec3 m_position;
	mutable glm::quat m_rotation;
	glm::vec3 m_colShapeOffset;
	bool m_reapplyAttributes;
};
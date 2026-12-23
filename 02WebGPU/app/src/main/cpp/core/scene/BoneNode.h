#pragma once

#include <animation/AnimationState.h>
#include "SceneNode.h"

class BoneNode : public SceneNode , public StateBone {

	friend class AnimationState;
	friend class AnimationNode;
	friend class AnimatedMesh;

public:

	BoneNode();
	~BoneNode();

	const glm::vec3& getPosition() const override;
	const glm::quat& getOrientation() const override;
	const glm::vec3& getScale() const override;
	const std::string& getName() const override;
	StateBone* findChild(const std::string& name, bool recursive) const override;

	void countChildBones();
	void setIsRootBone(bool rootBone);
	const bool isRootBone() const;

	void setTransformSilent(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale);
	void setTransform(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale) override;

	unsigned int getNumChildBones() const;

protected:

	void OnTransformChanged() override;

private:

	unsigned int m_numChildBones;
	bool m_isRootBone;
	glm::mat4 m_offsetMatrix;
};
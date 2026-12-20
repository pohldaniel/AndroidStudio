#pragma once

#include <list>
#include <functional>
#include <memory>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "../Object.h"
#include "Node.h"

class BaseNode : public Node, public Object {

	friend class SceneNode;

public:

	BaseNode();
	BaseNode(const BaseNode& rhs);
	BaseNode& operator=(const BaseNode& rhs);
	BaseNode(BaseNode&& rhs) noexcept;
	BaseNode& operator=(BaseNode&& rhs) noexcept;

	virtual const glm::mat4& getWorldTransformation() const = 0;
	virtual const glm::vec3& getWorldPosition(bool update = true) const = 0;
	virtual const glm::vec3& getWorldScale(bool update = true) const = 0;
	virtual const glm::quat& getWorldOrientation(bool update = true) const = 0;

	void setScale(float sx, float sy, float sz) override;
	void setScale(const glm::vec3& scale) override;
	void setScale(float s) override;

	void setPosition(float x, float y, float z) override;
	void setPosition(const glm::vec3& position) override;

	void setOrientation(const glm::vec3& axis, float degrees) override;
	void setOrientation(float degreesX, float degreesY, float degreesZ) override;
	void setOrientation(const glm::vec3& euler) override;
	void setOrientation(const glm::quat& orientation) override;
	void setOrientation(float x, float y, float z, float w) override;

	void translate(const glm::vec3& trans) override;
	void translate(float dx, float dy, float dz) override;

	void translateRelative(const glm::vec3& trans) override;
	void translateRelative(float dx, float dy, float dz) override;

	void scale(const glm::vec3& scale) override;
	void scale(float sx, float sy, float sz) override;
	void scale(float s) override;

	void rotate(float pitch, float yaw, float roll) override;
	void rotate(const glm::vec3& eulerAngle) override;
	void rotate(const glm::vec3& axis, float degrees) override;
	void rotate(const glm::quat& orientation) override;
	void rotate(float x, float y, float z, float w) override;

protected:

	virtual void OnTransformChanged();
	mutable bool m_isDirty;
};
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/transform.hpp>

class Camera {

public:

	static const glm::mat4 BIAS_SHIFT_Z;
	static const glm::mat4 BIAS;
	static const glm::mat4 IDENTITY;

	Camera();
	Camera(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up);
	~Camera();

    void perspective(float fovx, float aspect, float znear, float zfar);
	void orthographic(float left, float right, float bottom, float top, float znear, float zfar);
	void lookAt(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up);
	void lookAt(float distance, float pitch, float yaw);
	void lookAt(float distance, float pitch, float yaw, float roll);
	
	void move(const glm::vec3& direction);
	void move(float distance);

	void rotateY(float degrees);
	virtual void rotate(float yaw, float pitch);
	void rotate(float yaw, float pitch, const glm::vec3& target);

    void setPosition(float x, float y, float z, bool observe = false);
    void setPosition(const glm::vec3& position, bool observe = false);
    void setRotationSpeed(float rotationSpeed);
	void setMovingSpeed(float movingSpeed);
	void setDistance(float distance);
	void setTarget(const glm::vec3& target);

	float getFar() const;
	float getNear() const;
	float getTanFov() const;
	float getRotationSpeed() const;
	
	float getLeftOrthographic() const;
	float getRightOrthographic() const;
	float getBottomOrthographic() const;
	float getTopOrthographic() const;
	float getNearOrthographic() const;
	float getFarOrthographic() const;

    const glm::mat4& getViewMatrix() const;
	const glm::mat4& getInvViewMatrix() const;
	const glm::mat4& getPerspectiveMatrix() const;
	const glm::mat4& getInvPerspectiveMatrix() const;
	const glm::mat4& getOrthographicMatrix() const;
	const glm::mat4& getInvOrthographicMatrix() const;
	const glm::mat4 getRotationMatrix() const;
	const glm::vec3& getPosition() const;
	const glm::vec3& getCamX() const;
	const glm::vec3& getCamY() const;
	const glm::vec3& getCamZ() const;
	const glm::vec3& getViewDirection() const;
	
	static glm::mat4 GetNormalMatrix(const glm::mat4& m);
	static glm::mat4 GetRotationMatrix(const glm::mat4& viewMatrix);
	
private:

    void rotateFirstPerson(float yaw, float pitch);
    void orthogonalize();
	void fillRotationPart();
	void fillTranslationPart();

    glm::vec3 WORLD_XAXIS;
	glm::vec3 WORLD_YAXIS;
	glm::vec3 WORLD_ZAXIS;

	float			m_accumPitchDegrees;
	float			m_accumYawDegrees;
	float			m_rotationSpeed;
	float			m_movingSpeed;
	float			m_distance;

	glm::vec3		m_eye;
	glm::vec3		m_xAxis;
    glm::vec3		m_yAxis;
    glm::vec3		m_zAxis;
	glm::vec3		m_viewDir;
	glm::vec3		m_target;

	glm::mat4		m_viewMatrix;
	glm::mat4		m_invViewMatrix;
	glm::mat4		m_persMatrix;
	glm::mat4		m_invPersMatrix;
	glm::mat4		m_orthMatrix;
	glm::mat4		m_invOrthMatrix;
};
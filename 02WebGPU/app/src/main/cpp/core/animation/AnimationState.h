#pragma once

#include <functional>
#include "Animation.h"

#define	EPSILON  1e-6f

class StateBone {

public:

	StateBone();
	virtual ~StateBone() = default;

	virtual StateBone* findChild(const std::string& name, bool recursive) const = 0;
	virtual const glm::vec3& getPosition() const = 0;
	virtual const glm::quat& getOrientation() const = 0;
	virtual const glm::vec3& getScale() const = 0;
	virtual void setTransform(const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale) = 0;
	virtual const std::string& getName() const = 0;

	void setAnimationEnabled(bool enable);
	bool animationEnabled() const;

private:
	bool m_animationEnabled;
};

enum AnimationBlendMode {
	ABM_LERP = 0
};

struct AnimationStateTrack {
	AnimationStateTrack();
	~AnimationStateTrack();

	const AnimationTrack* m_track;
	StateBone* m_bone;
	float m_weight;
	size_t m_keyFrame;

	glm::vec3 m_initialPosition;
	glm::vec3 m_initialScale;
	glm::quat m_initialOrientation;
};

class AnimationState {

public:

	AnimationState(const Animation& animation, StateBone* startBone);
	~AnimationState();

	void setStartBone(StateBone* startBone);
	void setLooped(bool looped);
	void setWeight(float weight);
	void setBlendMode(AnimationBlendMode mode);
	void setTime(float time);
	void addTime(float dt);
	void setBlendLayer(unsigned char layer);

	const Animation& getAnimation() const;
	AnimationBlendMode getAnimationBlendMode() const;

	StateBone* getStartBone() const;
	float getBoneWeight(size_t index) const;
	float getBoneWeight(const std::string& name) const;

	size_t findTrackIndex(StateBone* bone) const;
	size_t findTrackIndex(const std::string& name) const;

	bool isEnabled() const;
	bool isLooped() const;
	float getWeight() const;
	float getTime() const;
	float getLength() const;
	unsigned char getBlendLayer() const;

	void apply();
	void reset();

private:

	void applyToModel();

	std::vector<AnimationStateTrack> m_stateTracks;
	const Animation& m_animation;
	StateBone* m_startBone;

	float m_stateTime;
	unsigned char m_blendLayer;

	bool m_looped;
	float m_blendWeight;

	AnimationBlendMode m_animationBlendMode;
};
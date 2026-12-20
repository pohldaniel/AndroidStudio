#include <iostream>

#include <glm/gtx/euler_angles.hpp>
#include "AnimationState.h"

StateBone::StateBone() : m_animationEnabled(true) {

}

bool StateBone::animationEnabled() const {
	return m_animationEnabled;
}

void StateBone::setAnimationEnabled(bool enable) {
	m_animationEnabled = enable;
}

AnimationStateTrack::AnimationStateTrack() : m_track(nullptr), m_bone(nullptr), m_weight(1.0f), m_keyFrame(0u) {

}

AnimationStateTrack::~AnimationStateTrack() {

}

AnimationState::AnimationState(const Animation& animation, StateBone* startBone) :
	m_animation(animation),
	m_startBone(startBone),
	m_stateTime(0.0f),
	m_blendLayer(0),
	m_looped(false),
	m_blendWeight(1.0f),
	m_animationBlendMode(AnimationBlendMode::ABM_LERP){

	setStartBone(m_startBone);
}

AnimationState::~AnimationState() {

}

void AnimationState::setStartBone(StateBone* startBone) {

	if (!startBone)
		startBone = m_startBone;

	if (!m_stateTracks.empty())
		return;

	m_startBone = startBone;

	const std::map<std::string, AnimationTrack>& tracks = m_animation.getTracks();
	m_stateTracks.clear();

	for (const auto& track : tracks) {
		if (track.second.m_keyFrames.empty())
			continue;

		AnimationStateTrack stateTrack;
		stateTrack.m_track = &track.second;

		const std::string& name = track.second.m_name;
		if (name == m_startBone->getName()) {
			stateTrack.m_bone = m_startBone;
		}else {
			stateTrack.m_bone = m_startBone->findChild(name, true);
		}

		stateTrack.m_initialPosition = track.second.m_keyFrames[0].m_position;
		stateTrack.m_initialScale = track.second.m_keyFrames[0].m_scale;
		stateTrack.m_initialOrientation = track.second.m_keyFrames[0].m_rotation;

		if (stateTrack.m_bone)
			m_stateTracks.push_back(stateTrack);
	}
}

void AnimationState::setLooped(bool looped) {
	m_looped = looped;
}

void AnimationState::setWeight(float weight) {
	weight = glm::clamp(weight, 0.0f, 1.0f);
	if (weight != m_blendWeight) {
		m_blendWeight = weight;
	}
}

void AnimationState::setTime(float time_) {
	time_ = glm::clamp(time_, 0.0f, m_animation.getLength());
	if (time_ != m_stateTime) {
		m_stateTime = time_;
	}
}

void AnimationState::addTime(float dt) {
	float length = m_animation.getLength();

	if (dt == 0.0f || length == 0.0f)
		return;

	float oldTime = m_stateTime;
	float newTime = oldTime + dt;
	if (m_looped) {
		while (newTime >= length)
			newTime -= length;
		while (newTime < 0.0f)
			newTime += length;
	}

	setTime(newTime);
}

void AnimationState::setBlendLayer(unsigned char layer) {
	if (layer != m_blendLayer) {
		m_blendLayer = layer;
	}
}

float AnimationState::getLength() const {
	return m_animation.getLength();
}

void AnimationState::apply() {
	applyToModel();
}

void AnimationState::reset(){
	for (auto& stateTrack : m_stateTracks) {
			stateTrack.m_keyFrame = 0u;
		stateTrack.m_weight = 1.0f;
	}
	m_stateTime = 0.0f;
}

bool Equals(float lhs, float rhs, float epsilon = EPSILON) {
	return lhs + epsilon >= rhs && lhs - epsilon <= rhs;
}

void AnimationState::applyToModel() {

	for (auto& stateTrack : m_stateTracks) {
		const AnimationTrack* track = stateTrack.m_track;
		float finalWeight = m_blendWeight * stateTrack.m_weight;
		StateBone* bone = stateTrack.m_bone;

		if (Equals(finalWeight, 0.0f) || !bone->animationEnabled())
			continue;

		track->findKeyFrameIndex(m_stateTime, stateTrack.m_keyFrame);

		size_t nextFrame = stateTrack.m_keyFrame + 1;
		bool interpolate = true;

		if (nextFrame >= track->m_keyFrames.size()) {
			if (m_looped){
				nextFrame = 0u;
			}else {
				nextFrame = stateTrack.m_keyFrame;
				interpolate = false;
			}
		}

		glm::vec3 newPosition = bone->getPosition();
		glm::quat newRotation = bone->getOrientation();
		glm::vec3 newScale = bone->getScale();

		const AnimationKeyFrame& keyFrame = track->m_keyFrames[stateTrack.m_keyFrame];
		const AnimationKeyFrame& nextKeyFrame = track->m_keyFrames[nextFrame];

		float timeInterval = nextKeyFrame.m_time - keyFrame.m_time;

		if (timeInterval < 0.0f)
			timeInterval += m_animation.getLength();

		float t = timeInterval > 0.0f ? (m_stateTime - keyFrame.m_time) / timeInterval : 1.0f;

		if (track->m_channelMask & CHANNEL_POSITION)
			newPosition = glm::lerp(keyFrame.m_position, nextKeyFrame.m_position, t);
		if (track->m_channelMask & CHANNEL_ROTATION) {
			newRotation = glm::slerp(keyFrame.m_rotation, nextKeyFrame.m_rotation, t);
		}if (track->m_channelMask & CHANNEL_SCALE)
			newScale = glm::lerp(keyFrame.m_scale, nextKeyFrame.m_scale, t);

		if (finalWeight <= 1.0f) {
			if (track->m_channelMask & CHANNEL_POSITION)
				newPosition = glm::lerp(bone->getPosition(), newPosition, finalWeight);
			if (track->m_channelMask & CHANNEL_ROTATION)
				newRotation = glm::slerp(bone->getOrientation(), newRotation, finalWeight);
			if (track->m_channelMask & CHANNEL_SCALE)
				newScale = glm::lerp(bone->getScale(), newScale, finalWeight);
		}

		bone->setTransform(newPosition, newRotation, newScale);
	}
}

void AnimationState::setBlendMode(AnimationBlendMode mode) {
	m_animationBlendMode = mode;
}

AnimationBlendMode AnimationState::getAnimationBlendMode() const {
	return m_animationBlendMode;
}

const Animation& AnimationState::getAnimation() const {
	return m_animation;
}

StateBone* AnimationState::getStartBone() const {
	return m_startBone;
}

bool AnimationState::isEnabled() const {
	return m_blendWeight > 0.0f;
}

bool AnimationState::isLooped() const {
	return m_looped;
}

float AnimationState::getWeight() const {
	return m_blendWeight;
}

float AnimationState::getTime() const {
	return m_stateTime;
}

unsigned char AnimationState::getBlendLayer() const {
	return m_blendLayer;
}
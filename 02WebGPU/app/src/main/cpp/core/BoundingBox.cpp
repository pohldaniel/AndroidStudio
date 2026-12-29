#include <algorithm>
#include "BoundingBox.h"

BoundingBox::BoundingBox() : min(glm::vec3(FLT_MAX, FLT_MAX, FLT_MAX)), max(glm::vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX)) {

}

BoundingBox::BoundingBox(const glm::vec3& min, const glm::vec3& max) : min(min), max(max) {

}

BoundingBox::BoundingBox(float minVal, float maxVal) : min(glm::vec3(minVal)), max(glm::vec3(maxVal)) {

}

BoundingBox::BoundingBox(const float* minPtr, const float* maxPtr) : min(minPtr[0], minPtr[1], minPtr[2]), max(maxPtr[0], maxPtr[1], maxPtr[2]) {

}

BoundingBox::BoundingBox(BoundingBox const& rhs) : min(rhs.min), max(rhs.max) {

}

BoundingBox::BoundingBox(BoundingBox&& rhs) noexcept : min(rhs.min), max(rhs.max) {

}

BoundingBox& BoundingBox::operator=(const BoundingBox& rhs) {
	min = rhs.min;
	max = rhs.max;
	return *this;
}

BoundingBox& BoundingBox::operator=(BoundingBox&& rhs) noexcept {
	min = rhs.min;
	max = rhs.max;
	return *this;
}

glm::vec3 BoundingBox::getSize() const {
	return max - min;
}

glm::vec3 BoundingBox::getCenter() const {
	return (max + min) * 0.5f;
}

glm::vec3 BoundingBox::getHalfSize() const {
	return (max - min) * 0.5f;
}

BoundingBox BoundingBox::transformed(const  glm::mat4& transform) const {
	glm::vec3 center = getCenter();
	glm::vec3 edge = max - center;
	glm::vec3 _center = glm::vec3(transform * glm::vec4(center, 1.0f));
	glm::vec3 _edge(
		std::fabs(transform[0][0]) * edge[0] + std::fabs(transform[1][0]) * edge[1] + std::fabs(transform[2][0]) * edge[2],
		std::fabs(transform[0][1]) * edge[0] + std::fabs(transform[1][1]) * edge[1] + std::fabs(transform[2][1]) * edge[2],
		std::fabs(transform[0][2]) * edge[0] + std::fabs(transform[1][2]) * edge[1] + std::fabs(transform[2][2]) * edge[2]
	);
	return BoundingBox(_center - _edge, _center + _edge);
}

std::pair<float, float> BoundingBox::projected(const glm::vec3& axis) const {
	glm::vec3 center = getCenter();
	glm::vec3 edge = max - center;
	float centerProj = glm::dot(axis, center);
	float edgeProj = std::fabs(glm::dot(glm::abs(axis), edge));
	return std::make_pair(centerProj - edgeProj, centerProj + edgeProj);
}

void BoundingBox::merge(const glm::vec3& _min, const glm::vec3& _max) {
	if (min[0] > max[0]) {
		min = _min;
		max = _max;
		return;
	}

	min[0] = std::min(min[0], _min[0]);
	min[1] = std::min(min[1], _min[1]);
	min[2] = std::min(min[2], _min[2]);
	max[0] = std::max(max[0], _max[0]);
	max[1] = std::max(max[1], _max[1]);
	max[2] = std::max(max[2], _max[2]);
}

void BoundingBox::merge(const BoundingBox& box) {
	merge(box.min, box.max);
}

void BoundingBox::merge(const glm::vec3& point) {
	merge(point, point);
}

void BoundingBox::merge(const glm::vec4& point) {
	merge(glm::vec3(point[0], point[1], point[2]));
}

void BoundingBox::inflate(float amount) {
	if (min[0] > max[0]) {
		return;
	}
	min[0] -= amount; min[1] -= amount; min[2] -= amount;
	max[0] += amount; max[1] += amount; max[2] += amount;
}

void BoundingBox::deflate(float amount) {
	if (min[0] > max[0]) {
		return;
	}

	for (int i = 0; i < 3; ++i) {
		float halfExtent = (max[i] - min[i]) * 0.5f;
		if (amount >= halfExtent) {
			float center = (min[i] + max[i]) * 0.5f;
			min[i] = center;
			max[i] = center;
		}else {
			min[i] += amount;
			max[i] -= amount;
		}
	}
}

BoundingBox::Intersection BoundingBox::isInside(const BoundingBox& box) const {
	if (box.max[0] < min[0] || box.min[0] > max[0] || box.max[1] < min[1] || box.min[1] > max[1] ||
		box.max[2] < min[2] || box.min[2] > max[2])
		return OUTSIDE;
	else if (box.min[0] < min[0] || box.max[0] > max[0] || box.min[1] < min[1] || box.max[1] > max[1] ||
		box.min[2] < min[2] || box.max[2] > max[2])
		return INTERSECTS;
	else
		return INSIDE;
}

BoundingBox::Intersection BoundingBox::isInside(const glm::vec3& point) const {
	if (point[0] < min[0] || point[0] > max[0] || point[1] < min[1] || point[1] > max[1] ||
		point[2] < min[2] || point[2] > max[2])
		return OUTSIDE;
	else
		return INSIDE;
}

void BoundingBox::define(const glm::vec3& point) {
	min = max = point;
}
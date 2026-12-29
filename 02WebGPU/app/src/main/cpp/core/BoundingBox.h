#pragma once

#include <utility>
#include <glm/glm.hpp>

struct BoundingBox {
	enum Intersection {
		OUTSIDE = 0,
		INTERSECTS,
		INSIDE
	};

	BoundingBox();
	BoundingBox(const glm::vec3& min, const glm::vec3& max);
	BoundingBox(float minVal, float maxVal);
	BoundingBox(const float* minPtr, const float* maxPtr);
	
	BoundingBox(BoundingBox const& rhs);
	BoundingBox(BoundingBox&& source) noexcept;
	BoundingBox& operator=(const BoundingBox& rhs);
	BoundingBox& operator=(BoundingBox&& rhs) noexcept;

	
	glm::vec3 getSize() const;
	glm::vec3 getCenter() const;
	glm::vec3 getHalfSize() const;
	BoundingBox transformed(const glm::mat4& transform) const;
	std::pair<float, float> projected(const glm::vec3& axis) const;
	Intersection isInside(const BoundingBox& box) const;
	Intersection isInside(const glm::vec3& point) const;
	void define(const glm::vec3& point);

	void merge(const glm::vec3& min, const glm::vec3& max);
	void merge(const BoundingBox& box);
	void merge(const glm::vec3& point);
	void merge(const glm::vec4& point);

	void inflate(float amount);
	void deflate(float amount);

	glm::vec3 min;
	glm::vec3 max;
};
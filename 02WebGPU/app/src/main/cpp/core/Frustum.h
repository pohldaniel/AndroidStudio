#pragma once

#include <memory>
#include <vector>
#include <utility>

#include "BoundingBox.h"

static const size_t NUM_FRUSTUM_PLANES = 6;
static const size_t NUM_FRUSTUM_VERTICES = 8;
static const size_t NUM_SAT_AXES = 3 + 5 + 3 * 6;

class Frustum;
struct SATData {
	void calculate(const Frustum& frustum);
	glm::vec3 axes[NUM_SAT_AXES];
	std::pair<float, float> frustumProj[NUM_SAT_AXES];
};

class Frustum {

	friend struct SATData;

public:

	Frustum();
	~Frustum();

	void updatePlane(const glm::mat4& perspective, const glm::mat4& view);
	void updateVertices(const glm::mat4& perspective, const glm::mat4& view);
	void OnRender(const glm::vec4& lineColor, const glm::vec4& fillColor) const;

	bool intersectAABBFrustum(const glm::vec3& position, const glm::vec3& size);
	unsigned char isInsideMasked(const BoundingBox& box, unsigned char planeMask = 0x3f) const;
	BoundingBox::Intersection isInsideSAT(const BoundingBox& box, const SATData& data) const;
	BoundingBox::Intersection isInsideFast(const BoundingBox& box) const;

	static bool IntersectAABBPlane(const glm::vec3& position, const glm::vec3& size, const glm::vec4& plane);
	SATData m_frustumSATData;

private:

	std::pair<float, float> projected(const glm::vec3& axis) const;

	glm::vec4 m_planes[NUM_FRUSTUM_PLANES];
	unsigned short m_origins[NUM_FRUSTUM_PLANES];
	glm::vec3 m_vertices[NUM_FRUSTUM_VERTICES];
};
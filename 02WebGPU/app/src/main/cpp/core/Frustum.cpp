#include <array>
#include <WebGPU/WgpDebugRenderer.h>
#include "Frustum.h"

void SATData::calculate(const Frustum& frustum) {
	size_t idx = 0;
	axes[idx++] = glm::vec3(1.0f, 0.0f, 0.0f);
	axes[idx++] = glm::vec3(0.0f, 1.0f, 0.0f);
	axes[idx++] = glm::vec3(0.0f, 0.0f, 1.0f);

	for (size_t i = 1; i < 6; ++i)
		axes[idx++] = glm::vec3(frustum.m_planes[i]);

	glm::vec3 frustumEdges[6] = {
		frustum.m_vertices[0] - frustum.m_vertices[3],
		frustum.m_vertices[0] - frustum.m_vertices[1],
		frustum.m_vertices[4] - frustum.m_vertices[0],
		frustum.m_vertices[5] - frustum.m_vertices[1],
		frustum.m_vertices[6] - frustum.m_vertices[2],
		frustum.m_vertices[7] - frustum.m_vertices[3]
	};

	for (size_t i = 0; i < 3; ++i) {
		for (size_t j = 0; j < 6; ++j)
			axes[idx++] = glm::cross(axes[i], frustumEdges[j]);
	}

	for (size_t i = 0; i < NUM_SAT_AXES; ++i)
		frustumProj[i] = frustum.projected(axes[i]);
}

Frustum::Frustum() {

}

Frustum::~Frustum() {

}

void Frustum::updatePlane(const glm::mat4& perspective, const glm::mat4& view) {
	glm::mat4 mvp = perspective * view;
	float inset = 1.0f;

	//Near
	m_planes[0][0] = mvp[0][2];
	m_planes[0][1] = mvp[1][2];
	m_planes[0][2] = mvp[2][2];
	m_planes[0][3] = mvp[3][2] * inset;

	//Left
	m_planes[1][0] = mvp[0][3] + mvp[0][0];
	m_planes[1][1] = mvp[1][3] + mvp[1][0];
	m_planes[1][2] = mvp[2][3] + mvp[2][0];
	m_planes[1][3] = (mvp[3][3] + mvp[3][0]) * inset;

	//Right
	m_planes[2][0] = mvp[0][3] - mvp[0][0];
	m_planes[2][1] = mvp[1][3] - mvp[1][0];
	m_planes[2][2] = mvp[2][3] - mvp[2][0];
	m_planes[2][3] = (mvp[3][3] - mvp[3][0]) * inset;

	//Top
	m_planes[3][0] = mvp[0][3] - mvp[0][1];
	m_planes[3][1] = mvp[1][3] - mvp[1][1];
	m_planes[3][2] = mvp[2][3] - mvp[2][1];
	m_planes[3][3] = (mvp[3][3] - mvp[3][1]) * inset;

	//Bottom
	m_planes[4][0] = mvp[0][3] + mvp[0][1];
	m_planes[4][1] = mvp[1][3] + mvp[1][1];
	m_planes[4][2] = mvp[2][3] + mvp[2][1];
	m_planes[4][3] = (mvp[3][3] + mvp[3][1]) * inset;

	//Far
	m_planes[5][0] = mvp[0][3] - mvp[0][2];
	m_planes[5][1] = mvp[1][3] - mvp[1][2];
	m_planes[5][2] = mvp[2][3] - mvp[2][2];
	m_planes[5][3] = (mvp[3][3] - mvp[3][2]) * inset;
}

glm::mat4 viewToWorldMatrix(const glm::mat4& viewMatrix) {
	return glm::mat4(viewMatrix[0][0], viewMatrix[1][0], viewMatrix[2][0], 0.0f,
                 viewMatrix[0][1], viewMatrix[1][1], viewMatrix[2][1], 0.0f,
                -viewMatrix[0][2], -viewMatrix[1][2], -viewMatrix[2][2], 0.0f,
                -(viewMatrix[3][0] * viewMatrix[0][0]) - (viewMatrix[3][1] * viewMatrix[0][1]) - (viewMatrix[3][2] * viewMatrix[0][2]),
                -(viewMatrix[3][0] * viewMatrix[1][0]) - (viewMatrix[3][1] * viewMatrix[1][1]) - (viewMatrix[3][2] * viewMatrix[1][2]),
                -(viewMatrix[3][0] * viewMatrix[2][0]) - (viewMatrix[3][1] * viewMatrix[2][1]) - (viewMatrix[3][2] * viewMatrix[2][2]), 1.0f);
}

void Frustum::updateVertices(const glm::mat4& perspective, const glm::mat4& view) {
	float aspect = perspective[1][1] / perspective[0][0];
	float halfViewSize = 1.0f / perspective[1][1];

	float near = perspective[3][2] / perspective[2][2];
	float far = perspective[3][2] / (perspective[2][2] + 1.0f);

	float heightNear = halfViewSize * std::abs(near);
	float widthNear = heightNear * aspect;

	float heightFar = halfViewSize * std::abs(far);
	float widthFar = heightFar * aspect;

	glm::mat4 world = viewToWorldMatrix(view);
	m_vertices[0] = world * glm::vec4( widthNear,  heightNear, near, 1.0f);
	m_vertices[1] = world * glm::vec4( widthNear, -heightNear, near, 1.0f);
	m_vertices[2] = world * glm::vec4(-widthNear, -heightNear, near, 1.0f);
	m_vertices[3] = world * glm::vec4(-widthNear,  heightNear, near, 1.0f);

	m_vertices[4] = world * glm::vec4( widthFar,   heightFar,  far,  1.0f);
	m_vertices[5] = world * glm::vec4( widthFar,  -heightFar,  far,  1.0f);
	m_vertices[6] = world * glm::vec4(-widthFar,  -heightFar,  far,  1.0f);
	m_vertices[7] = world * glm::vec4(-widthFar,   heightFar,  far,  1.0f);
}

void Frustum::OnRender(const glm::vec4& lineColor, const glm::vec4& fillColor) const {

	
	std::array<float, 4> lCol = {lineColor[0], lineColor[1], lineColor[2], lineColor[3]};
	std::array<float, 4> fCol = { fillColor[0], fillColor[1], fillColor[2], fillColor[3] };

	wgpDebugRendererAddLine(m_vertices[0], m_vertices[1], lCol);
	wgpDebugRendererAddLine(m_vertices[1], m_vertices[2], lCol);
	wgpDebugRendererAddLine(m_vertices[2], m_vertices[3], lCol);
	wgpDebugRendererAddLine(m_vertices[3], m_vertices[0], lCol);

	wgpDebugRendererAddLine(m_vertices[4], m_vertices[5], lCol);
	wgpDebugRendererAddLine(m_vertices[5], m_vertices[6], lCol);
	wgpDebugRendererAddLine(m_vertices[6], m_vertices[7], lCol);
	wgpDebugRendererAddLine(m_vertices[7], m_vertices[4], lCol);

	wgpDebugRendererAddLine(m_vertices[0], m_vertices[4], lCol);
	wgpDebugRendererAddLine(m_vertices[1], m_vertices[5], lCol);
	wgpDebugRendererAddLine(m_vertices[2], m_vertices[6], lCol);
	wgpDebugRendererAddLine(m_vertices[3], m_vertices[7], lCol);

	auto addQuad = [&](int a, int b, int c, int d) {
		wgpDebugRendererAddTriangle(m_vertices[a], m_vertices[b], m_vertices[c], fCol);
		wgpDebugRendererAddTriangle(m_vertices[a], m_vertices[c], m_vertices[d], fCol);
	};
	addQuad(0, 1, 2, 3);
	addQuad(4, 7, 6, 5);
	addQuad(1, 2, 6, 5);
	addQuad(0, 4, 7, 3);
	addQuad(0, 1, 5, 4);
	addQuad(2, 3, 7, 6);
}

bool Frustum::intersectAABBFrustum(const glm::vec3& position, const glm::vec3& size) {
	glm::vec3 max = position + size;
	glm::vec3 min = position;

	for (int i = 0; i < 6; i++) {
		int out = 0;
		out += ((glm::dot(m_planes[i], glm::vec4(min[0], min[1], min[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(max[0], min[1], min[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(min[0], max[1], min[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(max[0], max[1], min[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(min[0], min[1], max[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(max[0], min[1], max[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(min[0], max[1], max[2], 1.0f)) < 0.0) ? 1 : 0);
		out += ((glm::dot(m_planes[i], glm::vec4(max[0], max[1], max[2], 1.0f)) < 0.0) ? 1 : 0);
		if (out == 8) return false;
	}

	return true;
}

bool Frustum::IntersectAABBPlane(const glm::vec3& position, const glm::vec3& size, const glm::vec4& plane) {

	glm::vec3 extents = size * 0.5f;
	glm::vec3 center = position + extents;
	glm::vec3 normal = glm::vec3(plane);

	float r = extents[0] * abs(plane[0]) + extents[1] * abs(plane[1]) + extents[2] * abs(plane[2]);
	float s = glm::dot(normal, center) - plane[3];
	return abs(s) <= r;
}

unsigned char Frustum::isInsideMasked(const BoundingBox& box, unsigned char planeMask) const {
	glm::vec3 center = box.getCenter();
	glm::vec3 edge = center - box.min;

	for (size_t i = 0; i < NUM_FRUSTUM_PLANES; ++i) {
		unsigned char bit = 1 << i;

		if (planeMask & bit) {
			const glm::vec4& plane = m_planes[i];
			glm::vec3 normal = glm::vec3(plane);
			float dist = glm::dot(normal, center) + plane[3];
			float absDist = glm::dot(glm::abs(normal), edge);

			if (dist < -absDist)
				return 0xff;
			else if (dist >= absDist)
				planeMask &= ~bit;
		}
	}

	return planeMask;
}

BoundingBox::Intersection Frustum::isInsideFast(const BoundingBox& box) const {
	glm::vec3 center = box.getCenter();
	glm::vec3 edge = center - box.min;

	for (size_t i = 0; i < NUM_FRUSTUM_PLANES; ++i) {
		const glm::vec4& plane = m_planes[i];
		glm::vec3 normal = glm::vec3(plane);
		float dist = glm::dot(normal, center) + plane[3];
		float absDist = glm::dot(glm::abs(normal), edge);

		if (dist < -absDist)
			return BoundingBox::OUTSIDE;
	}

	return BoundingBox::INSIDE;
}

std::pair<float, float> Frustum::projected(const glm::vec3& axis) const {
	std::pair<float, float> ret;
	ret.first = ret.second = glm::dot(axis, m_vertices[0]);

	for (size_t i = 1; i < NUM_FRUSTUM_VERTICES; ++i) {
		float proj = glm::dot(axis, m_vertices[i]);
		ret.first = std::min(proj, ret.first);
		ret.second = std::max(proj, ret.second);
	}
	return ret;
}

BoundingBox::Intersection Frustum::isInsideSAT(const BoundingBox& box, const SATData& data) const {
	for (size_t i = 0; i < NUM_SAT_AXES; ++i) {
		std::pair<float, float> boxProj = box.projected(data.axes[i]);
		if (data.frustumProj[i].second < boxProj.first || boxProj.second < data.frustumProj[i].first)
			return BoundingBox::OUTSIDE;
	}

	return BoundingBox::INSIDE;
}
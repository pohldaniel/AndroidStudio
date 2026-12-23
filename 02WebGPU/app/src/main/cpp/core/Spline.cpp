#include <algorithm>
#include "Spline.h"

template<class T>
void safe_insert(std::vector<T>& vec, const size_t pos, const T arg)
{
	if (vec.size() <= pos) vec.resize(pos);
	vec.insert(vec.begin() + pos, arg);
}

const char* interpolationModeNames[] =
{
	"Bezier",
	"Catmull-Rom",
	"Linear",
	"Catmull-Rom Full",
	0
};

Spline::Spline() : interpolationMode_(BEZIER_CURVE) {
}

Spline::Spline(InterpolationMode mode) : interpolationMode_(mode) {
}

Spline::Spline(const std::vector<glm::vec3>& knots, InterpolationMode mode) : interpolationMode_(mode), knots_(knots) {
}

Spline::Spline(const Spline& rhs) : interpolationMode_(rhs.interpolationMode_), knots_(rhs.knots_) {
}

glm::vec3 Spline::GetPoint(float f) const{

	if (knots_.size() < 2)
		return knots_.size() == 1 ? knots_[0] : glm::vec3(0.0f, 0.0f, 0.0f);

	if (f > 1.f)
		f = 1.f;
	else if (f < 0.f)
		f = 0.f;

	switch (interpolationMode_)
	{
	case BEZIER_CURVE:
		return BezierInterpolation(knots_, f);
	case CATMULL_ROM_CURVE:
		return CatmullRomInterpolation(knots_, f);
	case LINEAR_CURVE:
		return LinearInterpolation(knots_, f);
	case CATMULL_ROM_FULL_CURVE:
	{
		/// \todo Do not allocate a new vector each time
		std::vector<glm::vec3> fullKnots;
		if (knots_.size() > 1)
		{
			// Non-cyclic case: duplicate start and end
			if (knots_.front() != knots_.back())
			{
				fullKnots.push_back(knots_.front());
				fullKnots.insert(fullKnots.end(), knots_.begin(), knots_.end());
				fullKnots.push_back(knots_.back());
			}
			// Cyclic case: smooth the tangents
			else
			{
				fullKnots.push_back(knots_[knots_.size() - 2]);
				fullKnots.insert(fullKnots.end(), knots_.begin(), knots_.end());
				fullKnots.push_back(knots_[1]);
			}
		}
		return CatmullRomInterpolation(fullKnots, f);
	}

	default:
		return glm::vec3(0.0f, 0.0f, 0.0f);
	}
}

void Spline::SetKnot(const glm::vec3& knot, unsigned index) {
	if (index < knots_.size()) {
		if (knots_.size() > 0)
			knots_[index] = knot;
		else if (knots_.empty())
			knots_.push_back(knot);
	}
}

void Spline::AddKnot(const glm::vec3& knot){
	if (knots_.size() > 0)
		knots_.push_back(knot);
	else if (knots_.empty())
		knots_.push_back(knot);
}

void Spline::AddKnot(const glm::vec3& knot, unsigned index){
	if (index > knots_.size())
		index = knots_.size();

	if (knots_.size() > 0) {
		knots_.insert(knots_.begin() + index, knot);
		//safe_insert(knots_, index, knot);
	}
	else if (knots_.empty())
		knots_.push_back(knot);
}

glm::vec3 Spline::BezierInterpolation(const std::vector<glm::vec3>& knots, float t) const{
	
	if (knots.size() == 2) {
		return LinearInterpolation(knots[0], knots[1], t);
	}else{
		/// \todo Do not allocate a new vector each time
		std::vector<glm::vec3> interpolatedKnots;
		for (unsigned i = 1; i < knots.size(); i++){
			interpolatedKnots.push_back(LinearInterpolation(knots[i - 1], knots[i], t));
		}
		return BezierInterpolation(interpolatedKnots, t);
	}
}

glm::vec3 Spline::LinearInterpolation(const std::vector<glm::vec3>& knots, float t) const {
	if (knots.size() < 2)
		return glm::vec3(0.0f, 0.0f, 0.0f);
	else {
		if (t >= 1.f)
			return knots.back();

		int originIndex = std::clamp((int)(t * (knots.size() - 1)), 0, (int)(knots.size() - 2));
		t = fmodf(t * (knots.size() - 1), 1.f);
		return LinearInterpolation(knots[originIndex], knots[originIndex + 1], t);
	}
}

glm::vec3 Spline::LinearInterpolation(const glm::vec3& lhs, const glm::vec3& rhs, float t) const {	
	return glm::mix(lhs, rhs, t);
}

glm::vec3 CalculateCatmullRom(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float t, float t2, float t3) {
	return glm::vec3(0.5f * ((2.0f * p1) + (-p0 + p2) * t +
		(2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
		(-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3));
}

glm::vec3 Spline::CatmullRomInterpolation(const std::vector<glm::vec3>& knots, float t) const {
	if (knots.size() < 4)
		return glm::vec3(0.0f, 0.0f, 0.0f);
	else {
		if (t >= 1.f)
			return knots[knots.size() - 2];

		int originIndex = static_cast<int>(t * (knots.size() - 3));
		t = fmodf(t * (knots.size() - 3), 1.f);
		float t2 = t * t;
		float t3 = t2 * t;

		return CalculateCatmullRom(knots[originIndex], knots[originIndex + 1], knots[originIndex + 2], knots[originIndex + 3], t, t2, t3);
	}
}
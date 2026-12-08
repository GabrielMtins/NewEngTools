#include "Geometry.hpp"

#include <algorithm>
#include <cinttypes>
#include <math.h>
#include <limits>
#include <string.h>

#include <glm/gtc/matrix_inverse.hpp>

bool Brush::isPointInsideBrush(const glm::vec3& pos) const {
	glm::vec4 p = glm::vec4(pos, -1.0f);

	for(const auto& i : faces) {
		if(glm::dot(p, i.plane) > 1e-6f) {
			return false;
		}
	}
	
	return true;
}

std::vector<WorldVertex> Brush::getFacePoints(size_t face_index) const {
	auto points = getFaceRawPoints(face_index);
	orderPoints(points, face_index);

	std::vector<WorldVertex> vertices;

	for(const auto& i : points) {
		vertices.push_back(fromVec3ToWorldVertex(face_index, i));
	}

	return vertices;
}

AABB Brush::getAABB(void) const {
	glm::vec3 min = glm::vec3(std::numeric_limits<float>::max());
	glm::vec3 max = glm::vec3(std::numeric_limits<float>::min());

	for(size_t i = 0; i < faces.size(); i++) {
		auto points = getFaceRawPoints(i);

		for(const auto& p : points) {
			min = glm::min(p, min);
			max = glm::max(p, max);
		}
	}

	return {{
		min,
		max - min
	}};
}

std::vector<glm::vec3> Brush::getFaceRawPoints(size_t face_index) const {
	std::vector<glm::vec3> points;

	size_t n = faces.size();

	for(size_t i = 0; i < n; i++) {
		if(i == face_index) continue;

		for(size_t j = i + 1; j < n; j++) {
			if(i == j || j == face_index) continue;

			auto p = getFaceIntersection({{face_index, i, j}});

			if(!p) continue;

			points.push_back(*p);
		}
	}

	return points;
}

WorldVertex Brush::fromVec3ToWorldVertex(size_t face_index, const glm::vec3& point) const {
	WorldVertex vertex;
	const Face& face = faces[face_index];

	vertex.position = point;
	vertex.normal = face.plane;
	vertex.diffuse_uv =
		glm::vec2(
				glm::dot(face.u_axis, point),
				glm::dot(face.v_axis, point)
				) * face.uv_scale + face.uv_offset;
	vertex.texture = face.texture;

	return vertex;
}

void Brush::orderPoints(std::vector<glm::vec3>& points, size_t face_index) const {
	glm::vec3 center{0};
	glm::vec3 normal = glm::normalize(faces[face_index].plane);

	for(const auto& i : points) {
		center += i;
	}

	center /= points.size();

	glm::vec3 u = glm::normalize(points[0] - center);
	glm::vec3 v = glm::cross(normal, u);

	auto get_angle = [&center, &u, &v](const glm::vec3& a) {
		float x = dot(a - center, u);
		float y = dot(a - center, v);

		return atan2f(y, x);
	};

	auto cmp = [get_angle](const glm::vec3& a, const glm::vec3& b) {
		return get_angle(a) < get_angle(b);
	};

	std::sort(points.begin(), points.end(), cmp);
}

std::optional<glm::vec3> Brush::getFaceIntersection(std::array<size_t, 3> face_indices) const {
	glm::mat3 m;
	glm::vec3 r;

	for(int i = 0; i < 3; i++) {
		glm::vec4 plane = faces[face_indices[i]].plane;

		m[i] = glm::vec3(plane);
		r[i] = plane.w;
	}

	if(fabs(glm::determinant(m)) < 1e-6f) {
		return {};
	}

	glm::vec3 point = glm::inverse(glm::transpose(m)) * r;

	if(!isPointInsideBrush(point)) {
		return {};
	}

	return point;
}

std::optional<std::string_view> Entity::getValue(std::string_view key) const {
	for(const auto& member : members) {
		if(member.first == key) {
			return member.second;
		}
	}

	return {};
}

std::optional<std::string_view> Entity::getClassname(void) const {
	return getValue("classname");
}

size_t Map::getTextureId(std::string_view texture_name) {
	assert(texture_name.size() < 64);

	for(size_t i = 0; i < textures.size(); i++) {
		if(texture_name.compare(textures[i].data()) == 0) {
			return i;
		}
	}

	TextureString str;
	str.fill('\0');

	for(size_t i = 0; i < texture_name.size(); i++) {
		str[i] = texture_name[i];
	}

	textures.push_back(str);

	return textures.size() - 1;
}

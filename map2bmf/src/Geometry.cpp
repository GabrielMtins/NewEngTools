#include "Geometry.hpp"

#include <algorithm>
#include <cinttypes>
#include <math.h>
#include <limits>
#include <string.h>
#include <iostream>
#include <cstdio>

#include <glm/gtc/matrix_inverse.hpp>

#define WorldVertexHelperLerp(member) \
	other.member = member * (1.0f - (i)) + to.member * i

WorldVertex WorldVertex::lerp(const WorldVertex& to, float i) const {
	WorldVertex other;

	WorldVertexHelperLerp(position);
	WorldVertexHelperLerp(normal);
	WorldVertexHelperLerp(diffuse_uv);
	WorldVertexHelperLerp(lightmap_uv);
	other.texture = texture;

	return other;
}

bool Brush::isPointInsideBrush(const glm::vec3& pos) const {
	glm::vec4 p = glm::vec4(pos, -1.0f);

	for(const auto& i : faces) {
		if(glm::dot(p, i.plane) > 1e-6f) {
			return false;
		}
	}
	
	return true;
}

std::vector<glm::vec3> Brush::getBrushPoints(void) const {
	std::vector<glm::vec3> points;
	size_t n = faces.size();

	assert(n >= 3);

	for(size_t i = 0; i < n - 2; i++) {
		for(size_t j = i + 1; j < n - 1; j++) {
			for(size_t k = j + 1; k < n; k++) {
				auto new_point = getFaceIntersection({{i, j, k}});

				if(!new_point) continue;

				points.push_back(*new_point);
			}
		}
	}
	
	return points;
}

std::vector<WorldVertex> Brush::getFaceVertices(size_t face_index) const {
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

std::optional<float> Brush::getIntersection(const glm::vec3& pos, const glm::vec3& dir) const {
	float min = -1.0f;

	for(size_t i = 0; i < faces.size(); i++) {
		auto intersection = getIntersectionWithFace(i, pos, dir);

		if(!intersection) continue;

		if(min < 0.0f || *intersection < min) min = *intersection;
	}

	if(min < 0.0f) return {};

	return min;
}

std::optional<float> Brush::getIntersectionWithFace(size_t face_index, const glm::vec3& pos, const glm::vec3& dir) const {
	const auto& face = faces[face_index];

	float num = -glm::dot(glm::vec4(pos, -1.0f), face.plane);
	float den = glm::dot(dir, glm::vec3(face.plane));

	if(fabsf(den) < 1e-6f) {
		return {};
	}

	float u = num / den;

	if(u < 1e-6f) {
		return {};
	}

	glm::vec4 point = glm::vec4(pos + dir * u, -1.0f);

	for(size_t i = 0; i < faces.size(); i++) {
		if(i == face_index) continue;

		if(glm::dot(point, faces[i].plane) > 1e-6f) {
			return {};
		}
	}

	return u;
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
				) / face.uv_scale + face.uv_offset;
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

	if(!isPointInsideBrush(point, face_indices)) {
		return {};
	}

	return point;
}

bool Brush::isPointInsideBrush(const glm::vec3& point, const std::array<size_t, 3>& face_indices) const {
	for(size_t i = 0; i < faces.size(); i++) {
		if(i == face_indices[0]) continue;
		if(i == face_indices[1]) continue;
		if(i == face_indices[2]) continue;

		if(glm::dot(glm::vec4(point, -1.0f), faces[i].plane) > 1e-6f) {
			return false;
		}
	}

	return true;
}

std::optional<float> Entity::getIntersection(const glm::vec3& pos, const glm::vec3& dir) const {
	if(!shouldAppear()) return {};

	float min = -1.0f;

	for(const auto& brush : brushes) {
		auto intersection = brush.getIntersection(pos, dir);

		if(!intersection) continue;

		if(min < 0.0f || *intersection < min) min = *intersection;
	}

	if(min < 0.0f) return {};

	return min;
}

bool Entity::shouldExport(void) const {
	auto classname = getClassname();

	if(classname == "light") return false;
	if(classname == "sun") return false;

	return true;
}

bool Entity::shouldAppear(void) const {
	auto classname = getClassname();

	if(classname == "worldspawn") {
		return true;
	}

	if(classname.find("func_") == 0) {
		return true;
	}

	return false;
}

std::string_view Entity::getValue(std::string_view key) const {
	for(const auto& member : members) {
		if(member.first == key) {
			return member.second;
		}
	}

	return "null";
}

std::string_view Entity::getClassname(void) const {
	return getValue("classname");
}

std::optional<glm::vec3> Entity::getValueVec3(std::string_view key) const {
	return valueToVec3(std::string(getValue(key)));
}

std::optional<glm::vec3> Entity::valueToVec3(const std::string& value) {
	glm::vec3 pos;

	int args = sscanf(
			value.c_str(),
			"%f %f %f",
			&pos.x,
			&pos.y,
			&pos.z
			);

	if(args != 3) return {};

	return pos;
}

std::string Entity::vec3ToValue(const glm::vec3& vec) {
	return std::to_string(vec.x) + " " + std::to_string(vec.y) + " " + std::to_string(vec.z);
}

std::optional<float> Map::getIntersection(const glm::vec3& pos, const glm::vec3& dir) const {
	float min = -1.0f;

	for(const auto& entity : entities) {
		auto intersection = entity.getIntersection(pos, dir);

		if(!intersection) continue;

		if(min < 0.0f || *intersection < min) min = *intersection;
	}

	if(min < 0.0f) return {};

	return min;
}

void Map::buildLights(void) {
	for(const auto& entity : entities) {
		auto classname = entity.getClassname();

		if(classname == "worldspawn") {
			auto ambient = entity.getValueVec3("ambient");

			if(ambient) {
				sun.ambient = *ambient / 255.0f;
			}
		}
		else if(classname == "sun") {
			auto direction = entity.getValueVec3("direction");
			auto color = entity.getValueVec3("color");

			if(!(direction && color)) {
				std::cerr << "Error parsing sun data.\n";
				continue;
			}
			
			sun.dir = glm::normalize(*direction);
			sun.color = *color / 255.0f;
		} else if(classname == "light") {
			auto origin = entity.getValueVec3("origin");
			auto color = entity.getValueVec3("color");

			if(!(origin && color)) {
				std::cerr << "Error parsing light data.\n";
				continue;
			}

			Light& light = lights.emplace_back();
			light.origin = QuakeToOpenGL(*origin);
			light.color = (*color) / 255.0f;
			light.distance = std::stof(std::string(entity.getValue("distance")));
		}

	}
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

glm::vec3 Map::QuakeToOpenGL(const glm::vec3& pos) {
	return glm::vec3(pos.x, pos.z, -pos.y);
}

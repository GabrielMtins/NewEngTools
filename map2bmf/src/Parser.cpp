#include "Parser.hpp"

#include <iostream>
#include <algorithm>
#include <fstream>
#include <cctype>

#include <cassert>

bool Parser::load(std::filesystem::path path) {
	std::ifstream file(path);

	if(!file.is_open()) {
		return false;
	}

	lines.clear();

	std::string line;

	while(std::getline(file, line)) {
		lines.push_back(line);
	}

	cleanComments();
	removeEmptyLines();

	/*
	for(auto& str : lines) {
		std::cout << str << '\n';
	}
	*/

	return true;
}

Map Parser::parse(void) const {
	Map map;
	size_t i = 0;

	while(i < lines.size()) {
		readEntity(map, i);
	}

	return map;
}

void Parser::cleanComments(void) {
	for(auto& str : lines) {
		size_t pos = str.find("//");

		if(pos == std::string::npos) {
			continue;
		}

		str = str.substr(0, pos);
	}
}

void Parser::removeEmptyLines(void) {
	lines.erase(
			std::remove_if(
				lines.begin(),
				lines.end(),
				checkEmptyLine
				),
			lines.end()
			);
}

bool Parser::checkEmptyLine(const std::string& str) {
	if(str.empty()) {
		return true;
	}

	for(const auto& c : str) {
		if(!isspace(c)) {
			return false;
		}
	}

	return true;
}

void Parser::readEntity(Map& map, size_t& i) const {
	map.entities.emplace_back();
	Entity& entity = map.entities.back();

	assert(lines[i] == "{");
	i++;

	readMembers(entity, i);
	readBrushes(map, entity, i);

	assert(lines[i] == "}");
	i++;
}

void Parser::readMembers(Entity& entity, size_t& i) const {
	while(true) {
		auto member = readMember(i);

		if(!member) {
			break;
		}

		entity.members.push_back(*member);
		i++;
	}
}

void Parser::readBrushes(Map& map, Entity& entity, size_t& i) const {
	while(true) {
		auto brush = readBrush(map, i);

		if(!brush) {
			break;
		}

		entity.brushes.push_back(*brush);
	}
}

std::optional<Entity::Member> Parser::readMember(size_t& i) const {
	if(lines[i].front() != '"') return {};

	Entity::Member member;
	std::string_view line = lines[i];

	line = line.substr(line.find("\""));

	member.first = std::string(line.substr(0, line.find("\"")));

	line = line.substr(line.find("\""));

	member.second = std::string(line.substr(0, line.find("\"")));

	return member;
}

std::optional<Brush> Parser::readBrush(Map& map, size_t& i) const {
	if(lines[i] != "{") return {};
	i++;

	Brush brush;

	while(1) {
		auto face = readFace(map, i);

		if(!face) break;

		brush.faces.push_back(*face);
		i++;
	}

	assert(lines[i] == "}");
	i++;

	return brush;
}

#define vec3_scanf_args(point) &point.x, &point.y, &point.z

std::optional<Brush::Face> Parser::readFace(Map& map, size_t& i) const {
	if(lines[i].front() != '(') return {};

	Brush::Face face;
	float rotation;
	glm::vec3 p1, p2, p3;
	char texture[256];

	sscanf(
			lines[i].c_str(),
			"( %f %f %f ) ( %f %f %f ) ( %f %f %f ) %s [ %f %f %f %f ] [ %f %f %f %f ] %f %f %f",
			vec3_scanf_args(p1),
			vec3_scanf_args(p2),
			vec3_scanf_args(p3),
			texture,
			vec3_scanf_args(face.u_axis),
			&face.uv_offset.x,
			vec3_scanf_args(face.v_axis),
			&face.uv_offset.y,
			&rotation,
			&face.uv_scale.x,
			&face.uv_scale.y
			);

	glm::vec3 normal = glm::normalize(glm::cross(p3 - p1, p2 - p1));

	face.plane = glm::vec4(normal, glm::dot(normal, p1));
	face.texture = map.getTextureId(texture);

	return face;
}

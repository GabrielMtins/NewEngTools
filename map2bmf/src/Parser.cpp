#include "Parser.hpp"

#include <iostream>
#include <algorithm>
#include <fstream>
#include <cctype>

void StringRead::setString(std::string_view view) {
	this->view = view;

	current_line = 1;
}

bool StringRead::readCharacter(char ch, bool consume) {
	jumpWhitespace();

	if(getChar() != ch) {
		return false;
	}

	if(consume) {
		consumeChar();
	}

	return true;
}

std::string StringRead::readString(void) {
	jumpWhitespace();

	std::string ret;

	while(!isspace(getChar())) {
		ret += getChar();
		consumeChar();
	}

	return ret;
}

std::string StringRead::readQuotedString(void) {
	jumpWhitespace();

	if(getChar() != '"') {
		return {};
	}

	consumeChar();

	std::string ret;

	while(!view.empty() && getChar() != '"') {
		switch(getChar()) {
			case '\\':
				if(getChar(1) == '"' || getChar(1) == '\\') {
					ret += getChar();
					consumeChar();
					ret += getChar();
					consumeChar();
				} else {
					return {};
				}
				break;

			default:
				ret += getChar();
				consumeChar();
				break;
		}
	}

	if(getChar() != '"') {
		return {};
	}

	consumeChar();

	return ret;
}

std::optional<float> StringRead::readNumber(void) {
	jumpWhitespace();

	std::string ret;

	while(!isspace(getChar())) {
		ret += getChar();
		consumeChar();
	}

	char *ptr;

	float num = strtof(ret.c_str(), &ptr);

	if(*ptr != '\0') return {};

	return num;
}

size_t StringRead::getLine(void) {
	return current_line;
}

void StringRead::jumpWhitespace(void) {
	while(isspace(getChar())) {
		consumeChar();
	}
}

char StringRead::getChar(size_t pos) const {
	if(pos >= view.size()) {
		return '\0';
	}

	return view[pos];
}

void StringRead::consumeChar(size_t num) {
	if(view.empty()) return;
	if(num >= view.size()) num = view.size();

	for(size_t i = 0; i < num; i++) {
		if(view[i] == '\n') {
			current_line++;
		}
	}

	view = view.substr(num);
}

bool Parser::load(std::filesystem::path path) {
	std::ifstream file(path);

	if(!file.is_open()) {
		return false;
	}

	std::string line;
	raw_map_data.clear();

	while(std::getline(file, line)) {
		line = cleanComment(line);

		if(!line.empty()) {
			raw_map_data += line + '\n';
			lines.push_back(line);
		}
	}

	str_read.setString(raw_map_data);

	return true;
}

const Map& Parser::parse(void) {
	map = Map();

	while(readEntity());

	return map;
}

std::string Parser::cleanComment(const std::string& str) {
	size_t pos = str.find("//");

	if(pos == std::string::npos) return str;

	return str.substr(0, pos);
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

bool Parser::readEntity() {
	if(!str_read.readCharacter('{')) {
		return false;
	}

	map.entities.emplace_back();
	readMembers();
	readBrushes();

	if(!str_read.readCharacter('}')) {
		fail("Expected }");
	}

	return true;
}

void Parser::readMembers(void) {
	Entity& current = map.entities.back();

	while(true) {
		auto member = readMember();

		if(!member) break;

		current.members.push_back(*member);
	}
}

void Parser::readBrushes() {
	Entity& current = map.entities.back();

	while(true) {
		auto brush = readBrush();

		if(!brush) break;

		current.brushes.push_back(*brush);
	}
}

std::optional<Brush> Parser::readBrush(void) {
	if(!str_read.readCharacter('{')) return {};

	Brush brush;

	while(true) {
		auto face = readFace();

		if(!face) break;

		brush.faces.push_back(*face);
	}

	if(!str_read.readCharacter('}')) {
		fail("Expected }");
	}

	return brush;
}

std::optional<Entity::Member> Parser::readMember(void) {
	if(!str_read.readCharacter('"', false)) {
		return {};
	}

	Entity::Member member;

	member.first = str_read.readQuotedString();

	if(member.first.empty()) {
		fail("Failed reading string key from entity.");
	}
	
	member.second = str_read.readQuotedString();

	return member;
}

std::optional<Brush::Face> Parser::readFace(void) {
	if(!str_read.readCharacter('(', false)) return {};
	
	Brush::Face face;
	glm::vec3 p1, p2, p3;
	glm::vec4 u_axis, v_axis;
	glm::vec2 uv_scale;
	std::string texture_name;

	p1 = readPoint();
	p2 = readPoint();
	p3 = readPoint();
	texture_name = str_read.readString();

	if(texture_name.empty()) {
		fail("Texture name is empty.");
	}

	u_axis = readAxis();
	v_axis = readAxis();

	if(!str_read.readNumber()) {
		fail("Expected rotation number.");
	}

	for(int i = 0; i < 2; i++) {
		auto f = str_read.readNumber();

		if(!f) {
			fail("Expected uv scale number.");
		}

		uv_scale[i] = *f;
	}

	glm::vec3 normal = glm::normalize(glm::cross(p3 - p1, p2 - p1));
	face.plane = glm::vec4(normal, glm::dot(normal, p1));
	face.uv_scale = uv_scale;
	face.u_axis = u_axis;
	face.v_axis = v_axis;
	face.uv_offset = glm::vec2(u_axis.w, v_axis.w);
	face.texture = map.getTextureId(texture_name);

	return face;
}

glm::vec3 Parser::readPoint(void) {
	if(!str_read.readCharacter('(')) {
		fail("Expected (");
	}

	glm::vec3 point;

	for(int i = 0; i < 3; i++) {
		auto f = str_read.readNumber();

		if(!f) {
			fail("Failed to read point.");
		}

		point[i] = *f;
	}

	if(!str_read.readCharacter(')')) {
		fail("Expected )");
	}

	point = Map::QuakeToOpenGL(point);

	return point;
}

glm::vec4 Parser::readAxis(void) {
	if(!str_read.readCharacter('[')) {
		fail("Expected [");
	}

	glm::vec4 point;

	for(int i = 0; i < 4; i++) {
		auto f = str_read.readNumber();

		if(!f) {
			fail("Failed to read point.");
		}

		point[i] = *f;
	}

	point = glm::vec4(Map::QuakeToOpenGL(point), point.w);

	if(!str_read.readCharacter(']')) {
		fail("Expected ]");
	}

	return point;
}

void Parser::fail(const std::string& message) {
	std::cerr << "Error: " << message << '\n';
	std::cerr << "Line: " << lines[str_read.getLine()] << '\n';

	exit(1);
}

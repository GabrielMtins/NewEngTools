#ifndef PARSER_HPP
#define PARSER_HPP

#include "Geometry.hpp"

#include <string>
#include <vector>
#include <filesystem>

class StringRead {
	public:
		void setString(std::string_view view);
		bool readCharacter(char ch, bool consume = true);
		std::string readString(void);
		std::string readQuotedString(void);
		std::optional<float> readNumber(void);
		size_t getLine(void);

	private:
		std::string_view view;
		size_t current_line;

		void jumpWhitespace(void);
		char getChar(size_t pos = 0) const;
		void consumeChar(size_t num = 1);
};

class Parser {
	public:
		bool load(std::filesystem::path path);
		const Map& parse(void);
		
	private:
		std::vector<std::string> lines;
		std::string raw_map_data;
		StringRead str_read;
		Map map;

		static std::string cleanComment(const std::string& str);

		static bool checkEmptyLine(const std::string& str);

		bool readEntity(void);
		void readMembers(void);
		void readBrushes(void);

		std::optional<Entity::Member> readMember(void);
		std::optional<Brush> readBrush(void);
		std::optional<Brush::Face> readFace(void);
		glm::vec3 readPoint(void);
		glm::vec4 readAxis(void);

		void fail(const std::string& message);
};

#endif

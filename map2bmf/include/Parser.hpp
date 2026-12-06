#ifndef PARSER_HPP
#define PARSER_HPP

#include "Geometry.hpp"

#include <string>
#include <vector>
#include <filesystem>

class Parser {
	public:
		bool load(std::filesystem::path path);
		Map parse(void) const;
		
	private:
		std::vector<std::string> lines;

		void cleanComments(void);
		void removeEmptyLines(void);

		static bool checkEmptyLine(const std::string& str);

		void readEntity(Map& map, size_t& i) const;
		void readMembers(Entity& entity, size_t& i) const;
		void readBrushes(Map& map, Entity& entity, size_t& i) const;

		std::optional<Entity::Member> readMember(size_t& i) const;
		std::optional<Brush> readBrush(Map& map, size_t& i) const;
		std::optional<Brush::Face> readFace(Map& map, size_t& i) const;
};

#endif

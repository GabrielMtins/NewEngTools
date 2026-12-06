#ifndef BUILDER_HPP
#define BUILDER_HPP

#include "Geometry.hpp"
#include <filesystem>

class Builder {
	public:
		WorldModel model;
		Map map;

		bool load(std::filesystem::path path);
		void build(void);

	private:
		void buildEntityModel(const Entity& entity);
		void buildBrush(const Brush& brush);
		void buildBrushFace(const Brush& brush, size_t face_index);
};

#endif

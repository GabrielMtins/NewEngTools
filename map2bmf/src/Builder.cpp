#include "Builder.hpp"
#include "Parser.hpp"

bool Builder::load(std::filesystem::path path) {
	Parser parser;

	if(!parser.load(path)) {
		return false;
	}

	map = parser.parse();

	return true;
}

void Builder::build(void) {
	model.indices.clear();
	model.vertices.clear();

	for(auto& entity : map.entities) {
		if(entity.brushes.empty()) continue;

		entity.model_offset = model.indices.size();
		buildEntityModel(entity);
	}
}		

void Builder::buildEntityModel(const Entity& entity) {
	for(const auto& brush : entity.brushes) {
		buildBrush(brush);
	}
}

void Builder::buildBrush(const Brush& brush) {
	for(size_t i = 0; i < brush.faces.size(); i++) {
		buildBrushFace(brush, i);
	}
}

void Builder::buildBrushFace(const Brush& brush, size_t face_index) {
	size_t old_size = model.vertices.size();

	auto fv = brush.getFacePoints(face_index);
	model.vertices.insert(model.vertices.end(), fv.begin(), fv.end());

	assert(fv.size() >= 3);

	for(size_t i = 1; i < fv.size() - 1; i++) {
		model.indices.push_back(old_size);
		model.indices.push_back(old_size + i);
		model.indices.push_back(old_size + i + 1);
	}
}

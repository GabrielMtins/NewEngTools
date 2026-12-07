#include "Builder.hpp"
#include "Parser.hpp"

#include <fstream>
#include <iostream>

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

		model_indices.push_back(model.indices.size());
		entity.model_index = model_indices.size() - 1;
		buildEntityModel(entity);
	}
}		

bool Builder::exportMap(std::filesystem::path path) {
	std::ofstream file(path, std::ios::binary);

	if(!file.is_open()) {
		return false;
	}

	std::string entity_str = buildEntityExportString();

	BMFheader header;
	header.num_models = model_indices.size();
	header.num_vertices = model.vertices.size();
	header.num_indices = model.indices.size();
	header.num_textures = map.textures.size();
	// TODO header.lightmap_size
	header.entity_str_len = entity_str.length();

	file.write(reinterpret_cast<char*> (&header), sizeof(header));
	file.write(reinterpret_cast<char*> (model_indices.data()), model_indices.size() * sizeof(uint32_t));
	file.write(reinterpret_cast<char*> (model.vertices.data()), model.vertices.size() * sizeof(WorldVertex));
	file.write(reinterpret_cast<char*> (model.indices.data()), model.indices.size() * sizeof(uint32_t));
	// TODO header.lightmap_size
	file.write(reinterpret_cast<char*> (entity_str.data()), entity_str.length());

	return true;
}

std::string Builder::buildEntityExportString(void) const {
	std::string entity_str;
	size_t current_model = 0;

	for(const auto& entity : map.entities) {
		entity_str += "{\n";

		for(const auto& pair : entity.members) {
			entity_str += "\"";
			entity_str += pair.first;
			entity_str += "\"";
			entity_str += " ";
			entity_str += "\"";
			entity_str += pair.second;
			entity_str += "\"";
			entity_str += '\n';
		}

		if(!entity.brushes.empty()) {
			entity_str += "\"model\" \""  + std::to_string(current_model++) + "\"\n";
		}

		entity_str += "}\n";
	}

	return entity_str;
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

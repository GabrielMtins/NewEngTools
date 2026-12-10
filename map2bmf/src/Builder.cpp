#include "Builder.hpp"
#include "Parser.hpp"

#include <fstream>
#include <iostream>

#include <xatlas.h>
#include <string.h>

bool Builder::load(std::filesystem::path path) {
	Parser parser;

	if(!parser.load(path)) {
		return false;
	}

	map = parser.parse();
	map.buildLights();

	return true;
}

void Builder::build(void) {
	model.indices.clear();
	model.vertices.clear();

	for(auto& entity : map.entities) {
		if(entity.brushes.empty()) continue;

		entity.model_index = model_data.size();
		buildEntityModel(entity);
	}
}		

bool Builder::computeLight(const std::string& filename) {
	auto [width, height] = buildLightmapUV();

	if(width == 0 || height == 0) {
		std::cerr << "FAIL" << '\n';
		return false;
	}

	Lightmap lightmap(width, height);

	lightmap.render(map, model);
	lightmap_img = lightmap.saveAsPNG();

	if(!filename.empty()) {
		lightmap.saveAsPNG(filename.c_str());
	}

	return true;
}

void Builder::applyBuildConfig(const BuildConfig& config) {
	for(auto& vertex : model.vertices) {
		vertex.diffuse_uv /= config.texture_size;
		vertex.position /= config.world_scale;
	}

	for(auto& brush : brush_data) {
		brush.aabb[0] /= config.world_scale;
		brush.aabb[1] /= config.world_scale;
	}

	for(auto& plane : planes) {
		plane.w /= config.world_scale;
	}

	for(auto& point : points) {
		point /= config.world_scale;
	}

	for(auto& entity : map.entities) {
		applyBuildConfigToEntity(entity, config);
	}
}

bool Builder::exportMap(std::filesystem::path path) {
	std::ofstream file(path, std::ios::binary);

	if(!file.is_open()) {
		return false;
	}

	std::string entity_str = buildEntityExportString();

	BMFheader header;
	header.num_models = model_data.size();
	header.num_brushes = brush_data.size();
	header.num_planes = planes.size();
	header.num_points = points.size();
	header.num_vertices = model.vertices.size();
	header.num_indices = model.indices.size();
	header.num_textures = map.textures.size();
	header.lightmap_size = lightmap_img.size();
	header.entity_str_len = entity_str.length();

	#define file_write_struct(s) file.write(reinterpret_cast<char*>(&s), sizeof(s))
	#define file_write_vector(v) if(!v.empty()) file.write(reinterpret_cast<char*>(v.data()), v.size() * sizeof(v[0]))

	file_write_struct(header);
	file_write_vector(model_data);
	file_write_vector(brush_data);
	file_write_vector(planes);
	file_write_vector(points);
	file_write_vector(model.vertices);
	file_write_vector(model.indices);
	file_write_vector(lightmap_img);
	file_write_vector(map.textures);
	file_write_vector(entity_str);

	return true;
}

void Builder::applyBuildConfigToEntity(Entity& entity, const BuildConfig& config) {
	for(auto& member : entity.members) {
		if(member.first == "color") continue;
		if(member.first == "ambient") continue;

		if(auto point = Entity::valueToVec3(member.second)) {
			member.second = Entity::vec3ToValue(Map::QuakeToOpenGL(*point) / config.world_scale);
		}
	}
}

std::string Builder::buildEntityExportString(void) const {
	std::string entity_str;
	size_t current_model = 0;

	for(const auto& entity : map.entities) {
		if(!entity.shouldExport()) {
			continue;
		}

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

std::pair<size_t, size_t> Builder::buildLightmapUV(void) {
	xatlas::MeshDecl mesh_decl;

	mesh_decl.vertexPositionData = model.vertices.data();
	mesh_decl.vertexPositionStride = sizeof(WorldVertex);
	mesh_decl.vertexCount = model.vertices.size();

	mesh_decl.indexData = model.indices.data();
	mesh_decl.indexCount = model.indices.size();
	mesh_decl.indexFormat = xatlas::IndexFormat::UInt32;

	xatlas::Atlas *atlas = xatlas::Create();

	auto err = xatlas::AddMesh(atlas, mesh_decl, 1);

	if(err != xatlas::AddMeshError::Success) {
		xatlas::Destroy(atlas);
		return {0, 0};
	}

	xatlas::ChartOptions chart_options;
	xatlas::PackOptions pack_options;

	pack_options.texelsPerUnit = 0.05f;
	pack_options.padding = 2;

	xatlas::Generate(atlas, chart_options, pack_options);

	if(atlas->width == 0 || atlas->height == 0) {
		xatlas::Destroy(atlas);
		return {0, 0};
	}

	size_t width = 64;
	size_t height = 64;

	while(width < (atlas->width + 4)) width *= 2;
	while(height < (atlas->height + 4)) height *= 2;

	const auto& output_mesh = atlas->meshes[0];
	std::vector<WorldVertex> new_vertices;
	new_vertices.reserve(output_mesh.vertexCount);

	for(size_t i = 0; i < output_mesh.vertexCount; i++) {
		const auto& out_vertex = output_mesh.vertexArray[i];

		auto& new_vertex = new_vertices.emplace_back();

		new_vertex = model.vertices[out_vertex.xref];

		new_vertex.lightmap_uv.x = (out_vertex.uv[0] + 2) / width;
		new_vertex.lightmap_uv.y = (out_vertex.uv[1] + 2) / height;
	}

	memcpy(model.indices.data(), output_mesh.indexArray, output_mesh.indexCount * sizeof(uint32_t));
	model.vertices = std::move(new_vertices);

	xatlas::Destroy(atlas);
	
	return {width, height};
}

void Builder::buildEntityModel(const Entity& entity) {
	ModelData& data = model_data.emplace_back();

	data.brush_start = brush_data.size();
	data.num_brushes = entity.brushes.size();
	data.index_start = model.indices.size();

	for(const auto& brush : entity.brushes) {
		buildBrush(brush);
	}

	data.num_indices = model.indices.size() - data.index_start;
}

void Builder::buildBrush(const Brush& brush) {
	BrushData& data = brush_data.emplace_back();

	data.plane_start = planes.size();
	data.num_planes = brush.faces.size();
	data.index_start = model.indices.size();
	data.point_start = points.size();

	data.aabb = brush.getAABB();

	for(size_t i = 0; i < brush.faces.size(); i++) {
		buildBrushFace(brush, i);
	}

	buildBrushPoints(brush);

	data.num_indices = model.indices.size() - data.index_start;
	data.num_points = points.size() - data.point_start;
}

void Builder::buildBrushPoints(const Brush& brush) {
	auto brush_points = brush.getBrushPoints();

	points.insert(points.end(), brush_points.begin(), brush_points.end());

	for(const auto& point : brush_points) {
		std::cout << point.x << ' ' << point.y << ' ' << point.z << '\n';
	}
}

void Builder::buildBrushFace(const Brush& brush, size_t face_index) {
	size_t old_size = model.vertices.size();

	auto fv = brush.getFaceVertices(face_index);

	if(fv.size() < 3) return;

	model.vertices.insert(model.vertices.end(), fv.begin(), fv.end());

	for(size_t i = 1; i < fv.size() - 1; i++) {
		model.indices.push_back(old_size);
		model.indices.push_back(old_size + i);
		model.indices.push_back(old_size + i + 1);
	}

	planes.push_back(brush.faces[face_index].plane);
}

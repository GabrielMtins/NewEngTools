#include "App.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <algorithm>

void App::run(int argc, char **argv) {
	if(argc != 3) {
		std::cerr << argv[0] << ": The program must have two arguments: input file/folder and output file.\n";
		exit(1);
	}

	if(!tryAddFiles(argv[1])) {
		std::cerr << argv[0] << ": \"" << argv[1] << "\" is neither a valid .obj file nor a directory.\n";
		exit(1);
	}

	for(const auto& i : files) {
		addObjVertices(i);
	}

	if(!writeOutput(argv[2])) {
		std::cerr << argv[0] << ": Failed to export file: " << argv[2] << '\n';
		exit(1);
	}
}

bool App::tryAddFiles(const fs::path& path) {
	if(fs::is_regular_file(path)) {
		return addFile(path);
	}

	return addFilesFromDirectory(path);
}

bool App::addFilesFromDirectory(const fs::path& path) {
	if(!fs::is_directory(path)) {
		return false;
	}

	auto dir_it = fs::directory_iterator(path);

	for(const auto& i : dir_it) {
		addFile(i.path());
	}

	std::sort(files.begin(), files.end());
	
	return !files.empty();
}

bool App::addFile(const fs::path& filename) {
	if(!fs::is_regular_file(filename)) {
		return false;
	}

	if(filename.extension() != ".obj") {
		return false;
	}

	files.emplace_back(filename);

	return true;
}

bool App::loadTexture(const fs::path& filename) {
	std::ifstream file(filename, std::ios::binary);

	if(!file.is_open()) {
		return false;
	}

	file.seekg(0, std::ios::end);
	size_t num_bytes = file.tellg();

	texture_data.clear();
	texture_data.resize(num_bytes);
	texture_size = num_bytes;

	file.seekg(0, std::ios::beg);
	file.read(texture_data.data(), num_bytes);

	return true;
}

void App::addObjVertices(const fs::path& filename) {
	if(!loadObj(filename)) {
		return;
	}

	if(texture_data.empty() && !reader.GetMaterials().empty()) {
		fs::path name = filename.parent_path() / reader.GetMaterials().front().diffuse_texname;

		if(!loadTexture(name)) {
			std::cerr << "Failed to load texture: " << name;
			exit(1);
		}
	}

	size_t added_vertices = addVertices();

	if(num_vertices == 0) {
		num_vertices = added_vertices;
	}

	if(num_vertices != added_vertices) {
		std::cerr << "New object has a diffent number of vertices than expected.\n";
	}

	num_frames++;
}

bool App::loadObj(const fs::path& filename) {
	reader_config.mtl_search_path = filename.parent_path();

	if(!reader.ParseFromFile(filename, reader_config)) {
		if(!reader.Error().empty()) {
			std::cerr << reader.Error();
		}

		return false;
	}

	if(reader.GetMaterials().size() > 1) {
		std::cout << "Warning: the object must have only one material.\n";
	}

	if(!reader.Warning().empty()) {
		std::cout << reader.Warning();
	}

	return true;
}

size_t App::addVertices(void) {
	size_t added_vertices = 0;
	auto& attrib = reader.GetAttrib();
	auto& shapes = reader.GetShapes();

	for(auto& shape : shapes) {
		size_t index_offset = 0;

		for(auto& face_vertices : shape.mesh.num_face_vertices) {
			for(size_t v = 0; v < face_vertices; v++) {
				tinyobj::index_t idx = shape.mesh.indices[index_offset + v];
				vertices.emplace_back();

				ModelVertex& vertex = vertices.back();

				std::copy_n(
						attrib.vertices.begin() + 3 * size_t(idx.vertex_index),
						3,
						vertex.pos.begin()
						);

				if(idx.normal_index >= 0) {
					std::copy_n(
							attrib.normals.begin() + 3 * size_t(idx.normal_index),
							3,
							vertex.normal.begin()
							);
				}

				if(idx.texcoord_index >= 0) {
					std::copy_n(
							attrib.texcoords.begin() + 2 * size_t(idx.texcoord_index),
							2,
							vertex.uv.begin()
							);
				}

				/* Invert y axis */
				vertex.uv[1] = 1.0f - vertex.uv[1];

				added_vertices++;
			}

			index_offset += face_vertices;
		}
	}

	return added_vertices;
}

bool App::writeOutput(const fs::path& filename) const {
	std::ofstream file(filename, std::ios::binary);

	if(!file.is_open()) {
		return false;
	}

	file.write("nmdl", 4);
	file.write(reinterpret_cast<const char *>(&num_vertices), 4);
	file.write(reinterpret_cast<const char *>(&num_frames), 4);
	file.write(reinterpret_cast<const char *>(&texture_size), 4);
	file.write(reinterpret_cast<const char *>(vertices.data()), vertices.size() * sizeof(ModelVertex));
	file.write(reinterpret_cast<const char *>(texture_data.data()), texture_size);

	return true;
}

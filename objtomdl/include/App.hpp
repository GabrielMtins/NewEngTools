#ifndef APP_HPP
#define APP_HPP

#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <cstdint>
#include <filesystem>

#include <tiny_obj_loader.h>

using Vec3 = std::array<float, 3>;
using Vec2 = std::array<float, 2>;

namespace fs = std::filesystem;

struct ModelVertex {
	Vec3 pos = {{0.0f, 0.0f, 0.0f}};
	Vec3 normal = {{0.0f, 0.0f, 0.0f}};
	Vec2 uv = {{0.0f, 0.0f}};
};

class App {
	public:
		void run(int argc, char **argv);

	private:
		std::vector<ModelVertex> vertices;
		std::vector<char> texture_data;
		std::vector<fs::path> files;

		uint32_t num_vertices = 0;
		uint32_t num_frames = 0;
		uint32_t texture_size = 0;

		tinyobj::ObjReader reader;
		tinyobj::ObjReaderConfig reader_config;

		bool tryAddFiles(const fs::path& path);
		bool addFilesFromDirectory(const fs::path& path);
		bool addFile(const fs::path& filename);
		bool loadTexture(const fs::path& filename);
		void addObjVertices(const fs::path& path);
		bool loadObj(const fs::path& path);
		size_t addVertices(void);
		bool writeOutput(const fs::path& filename) const;
};


#endif

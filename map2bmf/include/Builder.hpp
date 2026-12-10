#ifndef BUILDER_HPP
#define BUILDER_HPP

#include "Geometry.hpp"
#include "Lightmap.hpp"
#include <filesystem>

struct BuildConfig {
	float world_scale = 64.0f;
	float texture_size = 64.0f;
};

class Builder {
	public:
		WorldModel model;
		Map map;

		bool load(std::filesystem::path path);
		void build(void);
		bool computeLight(const std::string& filename = "");
		void applyBuildConfig(const BuildConfig& config = BuildConfig());

		bool exportMap(std::filesystem::path path);

	private:
		struct BMFheader {
			char magic[4] = {'n', 'b', 'm', 'f'};
			uint32_t num_models = 0;
			uint32_t num_brushes = 0;
			uint32_t num_planes = 0;
			uint32_t num_points = 0;
			uint32_t num_vertices = 0;
			uint32_t num_indices = 0;
			uint32_t lightmap_size = 0;
			uint32_t num_textures = 0;
			uint32_t entity_str_len = 0;
		};

		struct ModelData {
			uint32_t index_start;
			uint32_t num_indices;
			uint32_t brush_start;
			uint32_t num_brushes;
		};

		struct BrushData {
			uint32_t plane_start;
			uint32_t num_planes;

			uint32_t point_start;
			uint32_t num_points;

			uint32_t index_start;
			uint32_t num_indices;

			AABB aabb;
		};

		std::vector<ModelData> model_data;
		std::vector<BrushData> brush_data;
		std::vector<glm::vec4> planes;
		std::vector<glm::vec3> points;
		std::vector<char> lightmap_img;

		static void applyBuildConfigToEntity(Entity& entity, const BuildConfig& config);

		std::string buildEntityExportString(void) const;
		std::pair<size_t, size_t> buildLightmapUV(void);
		void buildEntityModel(const Entity& entity);
		void buildBrush(const Brush& brush);
		void buildBrushPoints(const Brush& brush);
		void buildBrushFace(const Brush& brush, size_t face_index);
};

#endif

#ifndef GEOMETRY_HPP
#define GEOMETRY_HPP

#include <glm/glm.hpp>
#include <vector>
#include <optional>
#include <utility>

#include <string>

using AABB = std::array<glm::vec3, 2>;

struct WorldVertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 diffuse_uv;
	glm::vec2 lightmap_uv;
	int32_t texture = 0;
};

struct WorldModel {
	std::vector<WorldVertex> vertices;
	std::vector<uint32_t> indices;
};

class Brush {
	public:
		struct Face {
			glm::vec4 plane;
			glm::vec3 u_axis, v_axis;
			glm::vec2 uv_offset;
			glm::vec2 uv_scale;
			int32_t texture = 0;
		};

		std::vector<Face> faces;

		bool isPointInsideBrush(const glm::vec3& pos) const;
		std::vector<WorldVertex> getFacePoints(size_t face_index) const;
		AABB getAABB(void) const;

	private:
		WorldVertex fromVec3ToWorldVertex(size_t face_index, const glm::vec3& point) const;
		std::vector<glm::vec3> getFaceRawPoints(size_t face_index) const;
		void orderPoints(std::vector<glm::vec3>& points, size_t face_index) const;
		std::optional<glm::vec3> getFaceIntersection(std::array<size_t, 3> face_indices) const;
};

struct Entity {
	using Member = std::pair<std::string, std::string>;
	
	std::vector<Member> members;
	std::vector<Brush> brushes;

	size_t model_index = 0;

	std::optional<std::string_view> getValue(std::string_view key) const;
	std::optional<std::string_view> getClassname(void) const;
};

struct Map {
	using TextureString = std::array<char, 64>;
	std::vector<Entity> entities;
	std::vector<TextureString> textures;

	size_t getTextureId(std::string_view texture_name);
};

#endif

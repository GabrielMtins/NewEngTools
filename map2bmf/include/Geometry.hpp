#ifndef GEOMETRY_HPP
#define GEOMETRY_HPP

#include <glm/glm.hpp>
#include <vector>
#include <optional>
#include <utility>

#include <string>

using AABB = std::array<glm::vec3, 2>;

#define WorldVertex_DefineOperatorOverload(op) \
	WorldVertex operator op(const WorldVertex& other) const { \
		return WorldVertex { \
			position    op other.position, \
			normal      op other.normal, \
			diffuse_uv  op other.diffuse_uv, \
			lightmap_uv op other.lightmap_uv, \
			texture \
		}; \
	}

#define WorldVertex_DefineOperatorOverloadFloat(op) \
	WorldVertex operator op(float other) const { \
		return WorldVertex { \
			position    op other, \
			normal      op other, \
			diffuse_uv  op other, \
			lightmap_uv op other, \
			texture \
		}; \
	}

struct WorldVertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 diffuse_uv;
	glm::vec2 lightmap_uv;
	int32_t texture = 0;

	WorldVertex lerp(const WorldVertex& to, float i) const;

	WorldVertex_DefineOperatorOverload(+);
	WorldVertex_DefineOperatorOverload(-);
	WorldVertex_DefineOperatorOverload(*);
	WorldVertex_DefineOperatorOverload(/);

	WorldVertex_DefineOperatorOverloadFloat(+);
	WorldVertex_DefineOperatorOverloadFloat(-);
	WorldVertex_DefineOperatorOverloadFloat(*);
	WorldVertex_DefineOperatorOverloadFloat(/);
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
		std::vector<glm::vec3> getBrushPoints(void) const;
		std::vector<WorldVertex> getFaceVertices(size_t face_index) const;
		AABB getAABB(void) const;
		std::optional<float> getIntersection(const glm::vec3& pos, const glm::vec3& dir) const;

	private:
		std::optional<float> getIntersectionWithFace(size_t face_index, const glm::vec3& pos, const glm::vec3& dir) const;
		WorldVertex fromVec3ToWorldVertex(size_t face_index, const glm::vec3& point) const;
		std::vector<glm::vec3> getFaceRawPoints(size_t face_index) const;
		void orderPoints(std::vector<glm::vec3>& points, size_t face_index) const;
		std::optional<glm::vec3> getFaceIntersection(std::array<size_t, 3> face_indices) const;
		bool isPointInsideBrush(const glm::vec3& point, const std::array<size_t, 3>& face_indices) const;
};

struct Entity {
	using Member = std::pair<std::string, std::string>;
	
	std::vector<Member> members;
	std::vector<Brush> brushes;

	size_t model_index = 0;

	std::optional<float> getIntersection(const glm::vec3& pos, const glm::vec3& dir) const;
	bool shouldExport(void) const;
	bool shouldAppear(void) const;
	std::string_view getValue(std::string_view key) const;
	std::string_view getClassname(void) const;
	std::optional<glm::vec3> getValueVec3(std::string_view key) const;

	static std::optional<glm::vec3> valueToVec3(const std::string& value);
	static std::string vec3ToValue(const glm::vec3& vec);
};

struct Map {
	struct Light {
		glm::vec3 origin;
		glm::vec3 color;
		float distance;
	};

	using TextureString = std::array<char, 64>;

	struct {
		glm::vec3 dir = glm::vec3(0.0f);
		glm::vec3 ambient = glm::vec3(0.0f);
		glm::vec3 color = glm::vec3(0.0f);
	} sun;

	std::vector<Entity> entities;
	std::vector<TextureString> textures;
	std::vector<Light> lights;

	std::optional<float> getIntersection(const glm::vec3& pos, const glm::vec3& dir) const;
	void buildLights(void);
	size_t getTextureId(std::string_view texture_name);

	static glm::vec3 QuakeToOpenGL(const glm::vec3& pos);
};

#endif

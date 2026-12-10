#ifndef LIGHTMAP_HPP
#define LIGHTMAP_HPP

#include "Geometry.hpp"

class Lightmap {
	public:
		Lightmap(size_t width = 0, size_t height = 0);

		void setSize(size_t width, size_t height);
		void render(const Map& map, const WorldModel& world);

		void saveAsPNG(const char *filename);
		std::vector<char> saveAsPNG(void);

	private:
		using Triangle = std::array<WorldVertex, 3>;

		struct Color {
			uint8_t r = 0, g = 0, b = 0, a = 0;
		};

		using DrawCommand = std::pair<size_t, Color>;

		size_t width = 0, height = 0;

		std::vector<Color> pixels;

		Lightmap applyAA(int scale = 2) const;

		void transformTriangleCoords(Triangle& triangle);
		void renderTriangle(const Map& map, Triangle triangle);
		void computePixel(const Map& map, const WorldVertex& vertex);
		glm::vec3 computeLight(const Map& map, const WorldVertex& vertex);
		glm::vec3 getSunContribution(const Map& map, const WorldVertex& vertex);
		glm::vec3 getLightContribution(const Map& map, const WorldVertex& vertex, const Map::Light& light);

		bool inBounds(int x, int y) const;
		void setPixel(int x, int y, const Color& color);
		Color getPixel(int x, int y) const;

		void setNormPixel(int x, int y, const glm::vec4& color);
		glm::vec4 getNormPixel(int x, int y) const;

		void expandBorders(void);
		std::optional<Color> tryCopyNeighbours(int x, int y);

		static void writeFuncStbi(void *context, void *data, int size);
};

#endif

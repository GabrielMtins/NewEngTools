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
		using Color = std::array<uint8_t, 3>;
		using Triangle = std::array<WorldVertex, 3>;

		size_t width = 0, height = 0;

		std::vector<Color> pixels;

		void transformTriangleCoords(Triangle& triangle);
		void renderTriangle(const Map& map, Triangle triangle);
		void computePixel(const Map& map, const WorldVertex& vertex);
		glm::vec3 computeLight(const Map& map, const WorldVertex& vertex);
		glm::vec3 getSunContribution(const Map& map, const WorldVertex& vertex);
		glm::vec3 getLightContribution(const Map& map, const WorldVertex& vertex, const Map::Light& light);

		void setPixel(int x, int y, const Color& color);

		static void writeFuncStbi(void *context, void *data, int size);
};

#endif

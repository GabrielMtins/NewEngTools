#include "Lightmap.hpp"

#include <stb_image_write.h>
#include <string.h>

#include <iostream>

#define SwapTrianglePointCompare(triangle, i) \
	do { \
		if(triangle[i].lightmap_uv.y > triangle[i + 1].lightmap_uv.y) { \
			std::swap(triangle[i], triangle[i + 1]); \
		} \
	} while(0)

#define SortTriangle(triangle) \
	do { \
		SwapTrianglePointCompare(triangle, 0); \
		SwapTrianglePointCompare(triangle, 1); \
		SwapTrianglePointCompare(triangle, 0); \
	} while(0)

Lightmap::Lightmap(size_t width, size_t height) :
	width(width),
	height(height),
	pixels(std::vector<Color>(width * height))
{
}

void Lightmap::setSize(size_t width, size_t height) {
	this->width = width;
	this->height = height;

	pixels.resize(width * height);
}

void Lightmap::render(const Map& map, const WorldModel& world) {
	const int aa_scale = 2;

	setSize(width * aa_scale, height * aa_scale);

	for(size_t i = 0; i < world.indices.size(); i += 3) {
		renderTriangle(
				map,
				{{
				world.vertices[world.indices[i]],
				world.vertices[world.indices[i + 1]],
				world.vertices[world.indices[i + 2]],
				}}
				);
	}

	*this = applyAA(aa_scale);

	expandBorders();
}

void Lightmap::saveAsPNG(const char *filename) {
	stbi_write_png(filename, width, height, 4, pixels.data(), width * 4);
}

std::vector<char> Lightmap::saveAsPNG(void) {
	if(width * height == 0) return {};

	std::vector<char> img;

	stbi_write_png_to_func(
			writeFuncStbi,
			&img,
			width, height, 4,
			pixels.data(),
			width * 4
			);

	return img;
}

Lightmap Lightmap::applyAA(int scale) const {
	Lightmap other(width / scale, height / scale);

	for(size_t j = 0; j < other.height; j++) {
		for(size_t i = 0; i < other.width; i++) {
			int count = 0;
			glm::vec4 color = glm::vec4(0.0f);

			for(int k = 0; k < scale * scale; k++) {
				glm::vec4 current = getNormPixel(i * scale + k % scale, j * scale + k / scale);

				if(current.a < 0.1f) continue;
				
				color += current;
				count++;
			}

			if(count == 0) continue;

			color /= count;

			other.setNormPixel(i, j, color);
		}
	}

	return other;
}

void Lightmap::transformTriangleCoords(Triangle& triangle) {
	for(auto& p : triangle) {
		p.lightmap_uv *= glm::vec2(width, height);
	}
}

void Lightmap::renderTriangle(const Map& map, Triangle triangle) {
	transformTriangleCoords(triangle);
	SortTriangle(triangle);

	int d1, d2, dt;

	d1 = triangle[1].lightmap_uv.y - triangle[0].lightmap_uv.y;
	d2 = triangle[2].lightmap_uv.y - triangle[1].lightmap_uv.y;
	dt = d1 + d2;

	if(dt == 0) return;

	WorldVertex left = triangle[0], right = triangle[0];

	WorldVertex dleft = (triangle[1] - triangle[0]) / d1;
	WorldVertex dright = (triangle[2] - triangle[0]) / dt;

	for(int j = 0; j < d1; j++) {
		WorldVertex cleft = left, cright = right;

		cleft.lightmap_uv = glm::floor(cleft.lightmap_uv);
		cright.lightmap_uv = glm::floor(cright.lightmap_uv);

		if(cleft.lightmap_uv.x > cright.lightmap_uv.x) {
			std::swap(cleft, cright);
		}

		int dx = (cright.lightmap_uv - cleft.lightmap_uv).x;

		WorldVertex dleftright = (cright - cleft) / dx;

		for(int i = 0; i < dx; i++) {
			computePixel(map, cleft);

			cleft = cleft + dleftright;
		}

		left = left + dleft;
		right = right + dright;
	}

	left = triangle[1];
	dleft = (triangle[2] - triangle[1]) / d2;

	for(int j = 0; j < d2; j++) {
		WorldVertex cleft = left, cright = right;

		cleft.lightmap_uv = glm::floor(cleft.lightmap_uv);
		cright.lightmap_uv = glm::floor(cright.lightmap_uv);

		if(cleft.lightmap_uv.x > cright.lightmap_uv.x) {
			std::swap(cleft, cright);
		}

		int dx = (cright.lightmap_uv - cleft.lightmap_uv).x;

		WorldVertex dleftright = (cright - cleft) / dx;

		for(int i = 0; i < dx; i++) {
			computePixel(map, cleft);

			cleft = cleft + dleftright;
		}

		left = left + dleft;
		right = right + dright;
	}
}

void Lightmap::computePixel(const Map& map, const WorldVertex& vertex) {
	glm::vec3 light = computeLight(map, vertex);

	light = glm::max(glm::vec3(0.0f), light);
	light = glm::min(glm::vec3(1.0f), light);

	light *= 255;

	Color color = {
		(uint8_t) light.x, (uint8_t) light.y, (uint8_t) light.z, 0xff
	};

	setPixel(
			int(vertex.lightmap_uv.x),
			int(vertex.lightmap_uv.y),
			color
			);
}

glm::vec3 Lightmap::computeLight(const Map& map, const WorldVertex& vertex) {
	glm::vec3 color = map.sun.ambient;

	color += getSunContribution(map, vertex);

	for(const auto& light : map.lights) {
		color += getLightContribution(map, vertex, light);
	}

	return color;
}

glm::vec3 Lightmap::getSunContribution(const Map& map, const WorldVertex& vertex) {
	float sun_dot = -glm::dot(vertex.normal, map.sun.dir);

	if(sun_dot < 0.0f) return {};

	glm::vec3 pos = vertex.position;
	glm::vec3 dir = -map.sun.dir;

	pos += vertex.normal * 0.01f;

	auto intersection = map.getIntersection(pos, dir);

	if(intersection) {
		return {};
	}

	return map.sun.color * sun_dot;
}

glm::vec3 Lightmap::getLightContribution(const Map& map, const WorldVertex& vertex, const Map::Light& light) {
	glm::vec3 pos = vertex.position + vertex.normal * 0.01f;
	glm::vec3 dir = light.origin - pos;

	float distance = glm::length(dir);

	if(distance > light.distance) {
		return {};
	}

	float light_dot = glm::dot(dir, vertex.normal) / distance;

	if(light_dot < 0.0f) return {};

	auto intersection = map.getIntersection(pos, dir);

	if(intersection && *intersection < 1.0f) {
		return {};
	}

	float intensity = 0.1f * light.distance * light.distance / (distance * distance);

	return light.color * light_dot * intensity;
}

bool Lightmap::inBounds(int x, int y) const {
	if(x < 0 || y < 0 || x >= (int) width || y >= (int) height) return false;

	return true;
}

void Lightmap::setPixel(int x, int y, const Color& color) {
	if(!inBounds(x, y)) return;

	pixels[x + y * width] = color;
}

Lightmap::Color Lightmap::getPixel(int x, int y) const {
	if(!inBounds(x, y)) return Color();

	return pixels[x + y * width];
}

void Lightmap::setNormPixel(int x, int y, const glm::vec4& color) {
	glm::vec4 transformed = glm::max(glm::min(color, glm::vec4(1.0f)), glm::vec4(0.0f)) * 255.0f;

	Color pixel_color = {
		uint8_t(transformed.r),
		uint8_t(transformed.g),
		uint8_t(transformed.b),
		uint8_t(transformed.a),
	};

	setPixel(x, y, pixel_color);
}

glm::vec4 Lightmap::getNormPixel(int x, int y) const {
	Color color = getPixel(x, y);

	return glm::vec4(
			(float) color.r / 255,
			(float) color.g / 255,
			(float) color.b / 255,
			(float) color.a / 255
			);
}

void Lightmap::expandBorders(void) {
	std::vector<DrawCommand> commands;

	for(size_t j = 0; j < height; j++) {
		for(size_t i = 0; i < width; i++) {
			auto color = tryCopyNeighbours(i, j);

			if(!color) continue;

			commands.push_back(std::make_pair(i + j * width, *color));
		}
	}

	for(const auto& [pixel, color] : commands) {
		pixels[pixel] = color;
	}
}

std::optional<Lightmap::Color> Lightmap::tryCopyNeighbours(int x, int y) {
	Color color = getPixel(x, y);

	if(color.a != 0) return {};

	constexpr std::array<std::pair<int, int>, 4> neighbours = {{
		{-1, 0},
		{+1, 0},
		{0, -1},
		{0, +1},
	}};

	for(auto [dx, dy] : neighbours) {
		Color neighbour_color = getPixel(x + dx, y + dy);

		if(neighbour_color.a != 0) {
			return neighbour_color;
		}
	}

	return {};
}

void Lightmap::writeFuncStbi(void *context, void *data, int size) {
	auto vec = (std::vector<char> *) context;
	size_t old_size = vec->size();

	vec->resize(vec->size() + size);

	memcpy(vec->data() + old_size, data, size);
}

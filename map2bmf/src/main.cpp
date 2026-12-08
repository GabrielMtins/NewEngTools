#include <iostream>

#include "Geometry.hpp"
#include "Parser.hpp"
#include "Builder.hpp"
#include "Lightmap.hpp"

// TODO:
// - add parser for lights
// - detect if a value on keyvalue pair in entity is a vec3 and convert to
// OpenGL coordinates (except if it is color, of course)
// - fix software rendering of triangles
// - Create App class, add command line arguments

int main(void) {
	Builder builder;
	builder.load("test2.map");
	builder.build();
	builder.computeLight();
	builder.applyBuildConfig();

	builder.exportMap("./test.bin");

	for(const auto &i : builder.model.vertices) {
		std::cout << i.position.x << ' ' << i.position.y << ' ' << i.position.z << '\n';
	}

	return 0;
}

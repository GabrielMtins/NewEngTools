#include <iostream>

#include "Geometry.hpp"
#include "Parser.hpp"
#include "Builder.hpp"

glm::vec4 planes[] = {
	glm::vec4(-1.0f, 0.0f, 0.0f, 0.0f),
	glm::vec4(0.0f, -1.0f, 0.0f, 0.0f),
	glm::vec4(0.0f, 0.0f, -1.0f, 0.0f),
	glm::vec4(+1.0f, 0.0f, 0.0f, 1.0f),
	glm::vec4(0.0f, +1.0f, 0.0f, 1.0f),
	glm::vec4(0.0f, 0.0f, +1.0f, 1.0f),
};

int main(void) {
	Builder builder;
	builder.load("test.map");
	builder.build();

	for(auto& i : builder.model.vertices) {
		std::cout << i.position.x << ' ' << i.position.y << ' ' << i.position.z << '\n';
	}

	return 0;
}

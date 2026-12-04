cmake_minimum_required(VERSION 3.16)
project(objtomdl)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE all_SRCS
		"${PROJECT_SOURCE_DIR}/src/*.cpp"
		"${PROJECT_SOURCE_DIR}/src/*.c"
		)

add_executable(
	${PROJECT_NAME}
	${all_SRCS}
)

target_include_directories(${PROJECT_NAME} PRIVATE
	"${PROJECT_SOURCE_DIR}/include/"
	"${PROJECT_SOURCE_DIR}/../external/tinyobjloader/"
	"${PROJECT_SOURCE_DIR}/../external/stb/"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
	m
)

target_compile_options(${PROJECT_NAME} PRIVATE 
	-Wall
	-Wextra
	-Wpedantic
)

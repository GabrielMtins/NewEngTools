cmake_minimum_required(VERSION 3.16)
project(map2bmf)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE all_SRCS
		"${PROJECT_SOURCE_DIR}/src/*.cpp"
		"${PROJECT_SOURCE_DIR}/src/*.c"
		)
	
file(GLOB external_SRCS
	"${PROJECT_SOURCE_DIR}/../external/xatlas/source/xatlas/xatlas.cpp"
)

add_executable(
	${PROJECT_NAME}
	${all_SRCS}
	${external_SRCS}
)

target_include_directories(${PROJECT_NAME} PRIVATE
	"${PROJECT_SOURCE_DIR}/include"
	"${PROJECT_SOURCE_DIR}/../external/glm"
	"${PROJECT_SOURCE_DIR}/../external/stb"
	"${PROJECT_SOURCE_DIR}/../external/CLI11/include"
	"${PROJECT_SOURCE_DIR}/../external/xatlas/source/xatlas"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
	m
)

target_compile_options(${PROJECT_NAME} PRIVATE 
	-Wall
	-Wextra
	-Wpedantic
)

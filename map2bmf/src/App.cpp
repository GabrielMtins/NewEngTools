#include "App.hpp"

#include "CLI/CLI.hpp"

int App::run(int argc, char **argv) {
	if(init(argc, argv) != 0) {
		return 1;
	}

	if(!builder.load(input_file)) {
		std::cerr << argv[0] << ": Failed to load input file: " << input_file << '\n';
		return 1;
	}

	builder.build();

	if(!no_lights) {
		if(!builder.computeLight(export_lightmap_file)) {
			std::cerr << argv[0] << ": Failed to compute lights.\n";
		}
	}

	builder.applyBuildConfig(build_config);

	builder.exportMap(output_file);

	return 0;
}

int App::init(int argc, char **argv) {
	CLI::App app{"A compiler to .nbmf map format."};
	argv = app.ensure_utf8(argv);

	app.add_option("-i", input_file, "Input file (a Valve 220 .map)");
	app.add_option("-o", output_file, "Output file (compiled map)");

	app.add_option("--world-scale", build_config.world_scale, "World scale, default: 64");
	app.add_option("--texture-size", build_config.texture_size, "Texture size, default: 64");
	app.add_option("--export-lightmap", export_lightmap_file, "Export lightmap as a .png");

	app.add_flag("--no-lights", no_lights, "Do not perform light calculations.");


	if(argc == 1) {
		std::cout << argv[0] << ": Include a input file.\n";
		std::cout << app.help();

		return 1;
	}
	
	CLI11_PARSE(app, argc, argv);

	return 0;
}

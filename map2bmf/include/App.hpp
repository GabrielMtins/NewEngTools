#ifndef APP_HPP
#define APP_HPP

#include "Builder.hpp"

class App {
	public:
		int run(int argc, char **argv);
	
	private:
		Builder builder;
		BuildConfig build_config;
		std::string input_file;
		std::string output_file = "a.nbmf";
		std::string export_lightmap_file;

		bool no_lights = false;

		int init(int argc, char **argv);
};

#endif

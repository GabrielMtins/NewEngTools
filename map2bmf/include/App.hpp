#ifndef APP_HPP
#define APP_HPP

#include "Parser.hpp"
#include "Builder.hpp"

class App {
	public:
		void run(int argc, char **argv);
	
	private:
		Parser parser;
};

#endif

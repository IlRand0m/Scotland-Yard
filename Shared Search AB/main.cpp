#include "pch.h"

#include <cstdlib>

#include <exception>
#include <iostream>
#include <string>

#include <gsl/span>

#include "EngineInfo.h"
#include "SYIEngine.h"
#include "util.h"


int main(int argc, const char* const argv[]) try {
	std::cout << engine_info() << std::endl;

	SYIEngine syi{ gsl::span<const char* const>{ argv, util::narrow<std::size_t>(argc) } };

	syi.loop();

	return EXIT_SUCCESS;
} catch (const std::exception& e) {
	std::cout << "\n\nException in Main:\n" << e.what() << std::endl;
	return EXIT_FAILURE;
}

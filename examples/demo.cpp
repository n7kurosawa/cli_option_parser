/*
About: cli_option_parser demo program
Lisence: CC0

This program demonstrates all major features of the cli_option_parser library.
*/

#include <iostream>
#include <vector>

#include "../cli_option_parser.hpp"

int main(int argc, const char* argv[])
{
	cli_option_parser::Parser p("demo");
	p.enable_posix_short_combination();
	p.enable_equals_value();

	// Scalar options
	std::string host = "localhost";
	int port = 8080;
	double timeout = 30.0;

	p.add_option("--host").store(host).help("server host name");
	p.add_option("--port", "-p").store(port).help("server port number");
	p.add_option("--timeout", "-t").store(timeout).help("connection timeout in seconds");

	// Required option
	std::string token;
	p.add_option("--token", "-k").store(token).required().help("API authentication token (required)");

	// Flag options
	bool verbose = false;
	bool dry_run = false;

	p.add_option("--verbose", "-v").flag().store(verbose).help("enable verbose output");
	p.add_option("--dry-run", "-n").flag().store(dry_run).help("simulate without making changes");

	// Bool option (non-flag, takes true/false)
	bool compress = true;
	p.add_option("--compress", "-c").store(compress).help("enable compression (true/false)");

	// Positional arguments
	std::string source;
	std::string destination;
	p.add_positional("source").store(source).help("source file path");
	p.add_positional("destination").store(destination).help("destination file path");

	// Rest arguments
	std::vector<std::string> extras;
	p.add_rest("extra").store_multi(extras).help("additional files to process");

	// Help option
	p.add_option("--help", "-h").flag().help("show this help message and exit");

	if (!p.parse(argc, argv) || p.present("-h")) {
		if (p.present("-h")) {
			std::cout << p.help();
			return 0;
		} else {
			std::cerr << p.last_error() << std::endl;
			return 1;
		}
	}
	if (!p.do_action()) {
		std::cerr << p.last_error() << std::endl;
		return 1;
	}

	std::cout << "Configuration:\n"
			  << "  host:        " << host << "\n"
			  << "  port:        " << port << "\n"
			  << "  timeout:     " << timeout << "\n"
			  << "  token:       " << token << "\n"
			  << "  verbose:     " << (verbose ? "true" : "false") << "\n"
			  << "  dry-run:     " << (dry_run ? "true" : "false") << "\n"
			  << "  compress:    " << (compress ? "true" : "false") << "\n"
			  << "  source:      " << source << "\n"
			  << "  destination: " << destination << "\n"
			  << "  extras:      " << extras.size() << " file(s)\n";

	for (const auto& e : extras) {
		std::cout << "    - " << e << "\n";
	}

	return 0;
}

/*
About: cli_option_parser unit tests
Lisence: CC0

This program is unit tests of cli_option_parser library.
*/

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include "doctest.h"
#include <cstdio>
#include <iostream>

#include "../cli_option_parser.hpp"

TEST_CASE("positional arguments")
{
	const char* argv[] = { "progname", "a", "b", "1", "2" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;

	std::string x;
	std::string y;
	std::vector<int> zs;

	p.add_positional("x").store(x);
	p.add_positional("y").store(y);
	p.add_rest("").store_multi(zs);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(x == "a");
	CHECK(y == "b");
	CHECK(zs.size() == 2);
	CHECK(zs[0] == 1);
	CHECK(zs[1] == 2);
}

TEST_CASE("long and short options")
{
	const char* argv[] = {
		"progname",
		"--x",
		"a",
		"-y",
		"b",
	};
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;

	std::string x;
	std::string y;
	std::string z = "def";

	p.add_option("--x", "-x").store(x);
	p.add_option("-y").store(y);
	p.add_option("-z").store(z);

	REQUIRE(p.parse(argc, argv));

	CHECK((bool)p.present("--x"));
	CHECK((bool)p.present("-y"));
	CHECK(!(bool)p.present("-z"));

	REQUIRE(p.do_action());

	CHECK(x == "a");
	CHECK(y == "b");
	CHECK(z == "def");
}

TEST_CASE("unknown option returns false")
{
	const char* argv[] = { "progname", "--unknown" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_option("--x").store(x);

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("missing option value returns false")
{
	const char* argv[] = { "progname", "--x" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_option("--x").store(x);

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("too few positional arguments returns false")
{
	const char* argv[] = { "progname" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_positional("x").store(x);

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("too many positional arguments returns false without rest")
{
	const char* argv[] = { "progname", "extra" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("invalid integer value returns false from do_action")
{
	const char* argv[] = { "progname", "--num", "abc" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	int num = 0;
	p.add_option("--num").store(num);

	REQUIRE(p.parse(argc, argv));
	CHECK(!p.do_action());
	CHECK(p.last_error() != "");
}

TEST_CASE("verbatim positional after double dash")
{
	const char* argv[] = { "progname", "--", "--not-an-option" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_positional("x").store(x);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(x == "--not-an-option");
}

TEST_CASE("required option present")
{
	const char* argv[] = { "progname", "--req", "val" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string req;
	p.add_option("--req").store(req).required();

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(req == "val");
}

TEST_CASE("required option missing returns false")
{
	const char* argv[] = { "progname" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string req;
	p.add_option("--req").store(req).required();

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("count method")
{
	const char* argv[] = { "progname", "--x", "a", "--x", "b", "--y", "c" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::vector<std::string> xs;
	std::string y, z;
	p.add_option("--x").store_multi(xs);
	p.add_option("--y").store(y);
	p.add_option("--z").store(z);

	REQUIRE(p.parse(argc, argv));

	CHECK(p.count("--x") == 2);
	CHECK(p.count("--y") == 1);
	CHECK(p.count("--z") == 0);
}

TEST_CASE("DefinitionError on invalid long name")
{
	cli_option_parser::Parser p;
	std::string x;

	CHECK_THROWS_AS(p.add_option("x").store(x), std::runtime_error);
	CHECK_THROWS_AS(p.add_option("-").store(x), std::runtime_error);
}

TEST_CASE("DefinitionError on duplicate option name")
{
	cli_option_parser::Parser p;
	std::string x, y;
	p.add_option("--x").store(x);

	CHECK_THROWS_AS(p.add_option("--x").store(y), std::runtime_error);
}

TEST_CASE("DefinitionError on duplicate alias")
{
	cli_option_parser::Parser p;
	std::string x, y;
	p.add_option("--x", "-x").store(x);

	CHECK_THROWS_AS(p.add_option("--y", "-x").store(y), std::runtime_error);
}

TEST_CASE("bool option case-insensitive")
{
	const char* argv[] = {
		"progname",
		"--a",
		"true",
		"--b",
		"TRUE",
		"--c",
		"TrUe",
		"--d",
		"false",
		"--e",
		"FALSE",
		"--f",
		"FaLsE",
	};
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	bool a = false, b = false, c = false, d = true, e = true, f = true;
	p.add_option("--a").store(a);
	p.add_option("--b").store(b);
	p.add_option("--c").store(c);
	p.add_option("--d").store(d);
	p.add_option("--e").store(e);
	p.add_option("--f").store(f);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(a == true);
	CHECK(b == true);
	CHECK(c == true);
	CHECK(d == false);
	CHECK(e == false);
	CHECK(f == false);
}

TEST_CASE("bool option invalid value returns false from do_action")
{
	const char* argv[] = { "progname", "--flag", "maybe" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	bool flag = false;
	p.add_option("--flag").store(flag);

	REQUIRE(p.parse(argc, argv));
	CHECK(!p.do_action());
	CHECK(p.last_error() != "");
}

TEST_CASE("POSIX short combination disabled by default")
{
	const char* argv[] = { "progname", "-abc" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.add_option("--a", "-a").flag();

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("POSIX short combination with flags")
{
	const char* argv[] = { "progname", "-abc" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_posix_short_combination();

	bool a = false, b = false, c = false;
	p.add_option("--a", "-a").flag().store(a);
	p.add_option("--b", "-b").flag().store(b);
	p.add_option("--c", "-c").flag().store(c);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(a == true);
	CHECK(b == true);
	CHECK(c == true);
}

TEST_CASE("POSIX short combination with non-flag falls back")
{
	const char* argv[] = { "progname", "-abc", "val" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_posix_short_combination();

	bool a = false, b = false;
	std::string c, abc;
	p.add_option("--a", "-a").flag().store(a);
	p.add_option("--b", "-b").flag().store(b);
	p.add_option("--c", "-c").store(c);
	p.add_option("--abc", "-abc").store(abc);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(a == false);
	CHECK(b == false);
	CHECK(c == "");
	CHECK(abc == "val");
}

TEST_CASE("POSIX short combination unknown option returns false")
{
	const char* argv[] = { "progname", "-abx" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_posix_short_combination();

	p.add_option("--a", "-a").flag();
	p.add_option("--b", "-b").flag();

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("equals value notation disabled by default")
{
	const char* argv[] = { "progname", "--x=a" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_option("--x").store(x);

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("equals value notation with long option")
{
	const char* argv[] = { "progname", "--x=hello" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_equals_value();

	std::string x;
	p.add_option("--x").store(x);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(x == "hello");
}

TEST_CASE("equals value notation with short alias")
{
	const char* argv[] = { "progname", "-x=world" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_equals_value();

	std::string x;
	p.add_option("--x", "-x").store(x);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(x == "world");
}

TEST_CASE("equals value notation with multi")
{
	const char* argv[] = { "progname", "--x=a", "--x=b" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_equals_value();

	std::vector<std::string> xs;
	p.add_option("--x").store_multi(xs);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(xs.size() == 2);
	CHECK(xs[0] == "a");
	CHECK(xs[1] == "b");
}

TEST_CASE("equals value notation with non-flag bool store")
{
	const char* argv[] = { "progname", "--flag=true" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_equals_value();

	bool flag = false;
	p.add_option("--flag").store(flag);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(flag == true);
}

TEST_CASE("equals value with flag option returns false")
{
	const char* argv[] = { "progname", "--flag=true" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	p.enable_equals_value();

	p.add_option("--flag").flag();

	CHECK(!p.parse(argc, argv));
	CHECK(p.last_error() != "");
}

TEST_CASE("out_of_range numeric value returns false from do_action")
{
	const char* argv[] = { "progname", "--num", "999999999999999999999999999999" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	int num = 0;
	p.add_option("--num").store(num);

	REQUIRE(p.parse(argc, argv));
	CHECK(!p.do_action());
	CHECK(p.last_error() != "");
}

TEST_CASE("hidden option excluded from help output")
{
	cli_option_parser::Parser p("prog");
	p.add_option("--visible").help("shown option");
	p.add_option("--hidden").hidden().help("not shown");

	std::string h = p.help();
	CHECK(h.find("--visible") != std::string::npos);
	CHECK(h.find("--hidden") == std::string::npos);
}

TEST_CASE("hidden option still parses normally")
{
	const char* argv[] = { "progname", "--hidden", "val" };
	int argc = sizeof(argv) / sizeof(char*);

	cli_option_parser::Parser p;
	std::string x;
	p.add_option("--hidden").hidden().store(x);

	REQUIRE(p.parse(argc, argv));
	REQUIRE(p.do_action());

	CHECK(x == "val");
}

TEST_CASE("hidden option shown when show_hidden is true")
{
	cli_option_parser::Parser p("prog");
	p.add_option("--visible").help("shown option");
	p.add_option("--hidden").hidden().help("not shown");

	std::string h = p.help(true);
	CHECK(h.find("--visible") != std::string::npos);
	CHECK(h.find("--hidden") != std::string::npos);
}



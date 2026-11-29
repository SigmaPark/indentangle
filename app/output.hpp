#pragma once

#include <string>
#include <vector>

#include "cli.hpp"
#include "indentangle/score.hpp"

namespace idt{
	struct File_result{
		std::string path;
		Report now;
	};

	auto Fixed2(double const x)->std::string;
	auto Shortest(double const x)->std::string;
	void Print_quickfix(std::vector<File_result> const &results, Options const &opt);
}

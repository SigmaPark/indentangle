#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "cli.hpp"
#include "run.hpp"

namespace idt{
	struct Entry{
		std::size_t file;
		std::size_t block;
		Touched const *touched;
	};

	auto Touched_entries(File_result const &r, std::size_t const file)->std::vector<Entry>;

	auto Listing(
		std::vector<File_result> const &results, Options const &opt
	)->std::vector<Entry>;

	auto Fixed2(double const x)->std::string;
	auto Shortest(double const x)->std::string;
	void Print_quickfix(std::vector<File_result> const &results, Options const &opt);
}

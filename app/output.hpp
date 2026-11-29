#pragma once

#include <array>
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

	struct Totals{
		std::size_t cells;
		double debt;
	};

	struct Tally{
		Totals now;
		Totals base;
		std::array<std::size_t, 4> changes;
	};

	auto Tally_of(std::vector<File_result> const &results)->Tally;
	auto Score_of(Totals const &t)->double;
	auto Change_word(Change const change)->std::string;
	auto Touched_entries(File_result const &r, std::size_t const file)->std::vector<Entry>;

	auto Ranked(
		std::vector<File_result> const &results, Options const &opt
	)->std::vector<Entry>;

	auto Listing(
		std::vector<File_result> const &results, Options const &opt
	)->std::vector<Entry>;

	auto Fixed2(double const x)->std::string;
	auto Shortest(double const x)->std::string;
	void Print_quickfix(std::vector<File_result> const &results, Options const &opt);
}

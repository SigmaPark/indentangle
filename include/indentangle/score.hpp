#pragma once

#include <cstddef>
#include <vector>

#include "indentangle/block.hpp"
#include "indentangle/census.hpp"
#include "indentangle/profile.hpp"

namespace idt{
	struct Params{
		double a0;
		double p;
	};

	struct Scored_block{
		Block block;
		std::size_t cells;
		std::size_t area;
		double score;
		double debt;
	};

	struct Report{
		std::vector<Scored_block> blocks;
		std::size_t cells;
		double score;
		double debt;
		Census census;
	};

	auto Default_params()->Params;
	auto Whole_file()->Line_span;
	auto Block_score(double const area, Params const &params)->double;

	auto Evaluate(
		std::vector<Line_info> const &infos, std::vector<Block> const &blocks,
		Line_span const range, Params const &params
	)->Report;

	auto Measure(Lines const &lines, Line_span const range, Params const &params)->Report;
}

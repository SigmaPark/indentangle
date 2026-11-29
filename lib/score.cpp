#include "indentangle/score.hpp"

#include <algorithm>
#include <cmath>

namespace idt{
	static auto Ratio(double const area, Params const &params)->double;

	static auto Code_prefix(std::vector<Line_info> const &infos)->std::vector<std::size_t>;

	static auto Cells_in(
		std::vector<std::size_t> const &prefix, Block const &block, Line_span const range
	)->std::size_t;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Ratio(double const area, Params const &params)->double{
	return std::pow(area / params.a0, params.p);
}

auto idt::Code_prefix(std::vector<Line_info> const &infos)->std::vector<std::size_t>{
	std::vector<std::size_t> prefix(infos.size() + 1, 0);

	for(std::size_t i = 0; i < infos.size(); ++i){
		prefix[i + 1] = prefix[i] + (infos[i].kind == Line_kind::code ? 1 : 0);
	}

	return prefix;
}

auto idt::Cells_in(
	std::vector<std::size_t> const &prefix, Block const &block, Line_span const range
)->std::size_t{
	std::size_t cells = 0;

	for(Line_span const &span : block.spans){
		std::size_t const lo = std::max(span.first, range.first);
		std::size_t const hi = std::min(span.last, range.last);

		cells += lo > hi ? 0 : prefix[hi + 1] - prefix[lo];
	}

	return cells;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Default_params()->Params{
	return Params{ 600.0, 2.0 };
}

auto idt::Whole_file()->Line_span{
	return Line_span{ 0, No_line };
}

auto idt::Block_score(double const area, Params const &params)->double{
	return 100.0 - 100.0 * Ratio(area, params);
}

auto idt::Evaluate(
	std::vector<Line_info> const &infos, std::vector<Block> const &blocks,
	Line_span const range, Params const &params
)->Report{
	std::vector<std::size_t> const prefix = Code_prefix(infos);
	Report report{ {}, 0, 100.0, 0.0, Take_census(infos) };

	for(Block const &block : blocks){
		std::size_t const cells = Cells_in(prefix, block, range);
		std::size_t const area = block.depth * block.length;
		double const ratio = Ratio( static_cast<double>(area), params );
		double const debt = 100.0 * static_cast<double>(cells) * ratio;

		report.blocks.push_back(Scored_block{ block, cells, area, 100.0 - 100.0 * ratio, debt });
		report.cells += cells;
		report.debt += debt;
	}

	report.score
	= report.cells == 0 ? 100.0
	: 100.0 - report.debt / static_cast<double>(report.cells);

	return report;
}

auto idt::Measure(Lines const &lines, Line_span const range, Params const &params)->Report{
	std::vector<Line_info> const infos = Profile(lines);

	return Evaluate(  infos, Aggregate( Blocks(infos) ), range, params  );
}

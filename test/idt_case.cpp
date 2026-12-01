#include "idt_case.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

auto idtt::Kinds(idt::Lines const &lines)->std::vector<idt::Line_kind>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<idt::Line_kind> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->idt::Line_kind{ return info.kind; }
	);

	return out;
}

auto idtt::Depths(idt::Lines const &lines)->std::vector<std::size_t>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<std::size_t> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->std::size_t{ return info.depth; }
	);

	return out;
}

auto idtt::Codes(idt::Lines const &lines)->std::vector<std::string>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<std::string> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->std::string{ return info.code; }
	);

	return out;
}

auto idtt::Shapes(idt::Lines const &lines)->std::vector<Shape>{
	std::vector<idt::Block> const blocks = idt::Blocks( idt::Profile(lines) );
	std::vector<Shape> out;

	std::transform(
		blocks.cbegin(), blocks.cend(), std::back_inserter(out),
		[](idt::Block const &b)->Shape{
			return{ b.depth, b.length, b.spans.front().first, b.spans.back().last };
		}
	);

	return out;
}

auto idtt::Headers(idt::Lines const &lines)->std::vector<std::size_t>{
	std::vector<idt::Block> const blocks = idt::Blocks( idt::Profile(lines) );
	std::vector<std::size_t> out;

	std::transform(
		blocks.cbegin(), blocks.cend(), std::back_inserter(out),
		[](idt::Block const &b)->std::size_t{ return b.header; }
	);

	return out;
}

auto idtt::Near(double const x, double const y)->bool{ return std::fabs(x - y) < 0.005; }

auto idtt::Run(idt::Lines const &lines)->idt::Report{
	return idt::Measure(lines, idt::Whole_file(), idt::Default_params());
}

auto idtt::Same_values(idt::Report const &x, idt::Report const &y)->bool{
	auto const  
		same_block_f
		= [](idt::Scored_block const &a, idt::Scored_block const &b)->bool{
			return
				a.block.depth == b.block.depth && a.block.length == b.block.length
				&& a.cells == b.cells && a.area == b.area && a.debt == b.debt
			;
		}
	;

	return
		x.cells == y.cells && x.debt == y.debt && x.score == y.score
		&& x.blocks.size() == y.blocks.size()
		&& std::equal(x.blocks.cbegin(), x.blocks.cend(), y.blocks.cbegin(), same_block_f)
	;
}

auto idtt::Function_body(std::size_t const depth, std::size_t const length)->idt::Lines{
	idt::Lines lines( length, std::string(depth, '\t') + "step();" );

	lines.insert(lines.begin(), "void f(){");
	lines.push_back("}");

	return lines;
}

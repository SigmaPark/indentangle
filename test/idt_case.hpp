#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "indentangle/block.hpp"
#include "indentangle/profile.hpp"
#include "indentangle/score.hpp"

namespace idtt{
	auto Kinds(idt::Lines const &lines)->std::vector<idt::Line_kind>;
	auto Depths(idt::Lines const &lines)->std::vector<std::size_t>;
	auto Codes(idt::Lines const &lines)->std::vector<std::string>;

	using Shape = std::array<std::size_t, 4>;

	auto Shapes(idt::Lines const &lines)->std::vector<Shape>;
	auto Headers(idt::Lines const &lines)->std::vector<std::size_t>;

	auto Near(double const x, double const y)->bool;
	auto Run(idt::Lines const &lines)->idt::Report;
	auto Same_values(idt::Report const &x, idt::Report const &y)->bool;
	auto Function_body(std::size_t const depth, std::size_t const length)->idt::Lines;
}

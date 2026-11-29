#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "indentangle/block.hpp"
#include "indentangle/profile.hpp"

namespace idtt{
	auto Kinds(idt::Lines const &lines)->std::vector<idt::Line_kind>;
	auto Depths(idt::Lines const &lines)->std::vector<std::size_t>;
	auto Codes(idt::Lines const &lines)->std::vector<std::string>;

	using Shape = std::array<std::size_t, 4>;

	auto Shapes(idt::Lines const &lines)->std::vector<Shape>;
	auto Headers(idt::Lines const &lines)->std::vector<std::size_t>;
}

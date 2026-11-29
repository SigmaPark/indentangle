#pragma once

#include <cstddef>
#include <vector>

#include "indentangle/profile.hpp"

namespace idtt{
	auto Kinds(idt::Lines const &lines)->std::vector<idt::Line_kind>;
	auto Depths(idt::Lines const &lines)->std::vector<std::size_t>;
	auto Codes(idt::Lines const &lines)->std::vector<std::string>;
}

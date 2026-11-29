#pragma once

#include <cstddef>
#include <vector>

#include "indentangle/profile.hpp"

namespace idt{
	struct Census{
		std::size_t code_lines;
		std::size_t macro_lines;
		std::size_t functions;
	};

	auto Take_census(std::vector<Line_info> const &infos)->Census;
	auto Count_functions(std::vector<Line_info> const &infos)->std::size_t;
}

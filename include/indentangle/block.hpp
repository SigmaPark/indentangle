#pragma once

#include <cstddef>
#include <vector>

#include "indentangle/profile.hpp"

namespace idt{
	inline std::size_t constexpr No_line = static_cast<std::size_t>(-1);

	struct Line_span{
		std::size_t first;
		std::size_t last;
	};

	struct Block{
		std::size_t depth;
		std::size_t length;
		std::vector<Line_span> spans;
		std::size_t header;
	};

	auto Blocks(std::vector<Line_info> const &infos)->std::vector<Block>;
}

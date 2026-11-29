#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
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
		std::uint64_t hash;
		std::uint64_t anchor;
		std::string scope;
	};

	auto Blocks(std::vector<Line_info> const &infos)->std::vector<Block>;
	auto Aggregate(std::vector<Block> const &blocks)->std::vector<Block>;
}

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "indentangle/score.hpp"

namespace idt{
	struct Options{
		std::vector<std::string> targets;
		bool recur;
		std::optional<std::size_t> top;
		std::optional<Line_span> range;
		Params params;
		std::optional<std::string> against;
		bool json;
		bool gate;
	};

	auto Parse_args(std::vector<std::string> const &args)->std::optional<Options>;
	void Print_usage();
}

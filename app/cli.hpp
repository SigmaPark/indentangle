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
		Params params;
	};

	auto Parse_args(std::vector<std::string> const &args)->std::optional<Options>;
	void Print_usage();
}

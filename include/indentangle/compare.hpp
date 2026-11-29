#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "indentangle/score.hpp"

namespace idt{
	enum class Change{ grown, shrunk, added, same };

	struct Touched{
		std::size_t now;
		Change change;
		std::optional<std::size_t> base;
	};

	struct Delta{
		std::vector<Touched> touched;
		std::vector<std::size_t> unmatched_base;
	};

	auto Compare(Report const &base, Report const &now)->Delta;
}

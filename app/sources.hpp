#pragma once

#include <optional>
#include <string>
#include <vector>

#include "indentangle/profile.hpp"

namespace idt{
	auto Read_lines(std::string const &path)->std::optional<Lines>;

	auto Expand_targets(
		std::vector<std::string> const &targets, bool const recur
	)->std::optional< std::vector<std::string> >;
}

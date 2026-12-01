#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cli.hpp"
#include "indentangle/compare.hpp"
#include "indentangle/score.hpp"

namespace idt{
	struct File_result{
		std::string path;
		Report now;
		std::optional<Report> base;
		Delta delta;
		bool fresh;
	};

	struct Run{
		std::vector<File_result> results;
		bool failed;
	};

	auto Measure_files(std::vector<std::string> const &files, Options const &opt)->Run;
}

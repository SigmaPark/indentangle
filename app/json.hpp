#pragma once

#include <vector>

#include "cli.hpp"
#include "run.hpp"

namespace idt{
	void Print_json(std::vector<File_result> const &results, Options const &opt);
}

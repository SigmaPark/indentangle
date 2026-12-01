#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace idt{
	using Lines = std::vector<std::string>;

	enum class Line_kind{ code, blank, comment, preproc, macro, literal_body, access_label };

	struct Line_info{
		Line_kind kind;
		std::size_t depth;
		std::string code;
	};

	auto is_transparent(Line_kind const kind)->bool;
	auto Profile(Lines const &lines)->std::vector<Line_info>;
}

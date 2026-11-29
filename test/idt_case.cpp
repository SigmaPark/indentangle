#include "idt_case.hpp"

#include <algorithm>
#include <iterator>

auto idtt::Kinds(idt::Lines const &lines)->std::vector<idt::Line_kind>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<idt::Line_kind> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->idt::Line_kind{ return info.kind; }
	);

	return out;
}

auto idtt::Depths(idt::Lines const &lines)->std::vector<std::size_t>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<std::size_t> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->std::size_t{ return info.depth; }
	);

	return out;
}

auto idtt::Codes(idt::Lines const &lines)->std::vector<std::string>{
	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<std::string> out;

	std::transform(
		infos.cbegin(), infos.cend(), std::back_inserter(out),
		[](idt::Line_info const &info)->std::string{ return info.code; }
	);

	return out;
}

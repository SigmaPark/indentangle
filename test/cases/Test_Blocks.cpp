#include "Test_Blocks.hpp"

#include <numeric>

#include "../idt_case.hpp"

using idt::Lines;
using idtt::Shape;

static auto Nested_scopes()->void{
	Lines const lines{
		"void f(){", "\tint x;", "\tif(x){", "\t\tg();", "\t}", "}"
	};

	H2U_ASSERT( idtt::Shapes(lines) == std::vector<Shape>{  { 1, 4, 1, 4 }, { 2, 1, 3, 3 }  } );
	H2U_ASSERT( idtt::Headers(lines) == std::vector<std::size_t>{ 0, 2 } );
}

static auto Depth_jump()->void{
	Lines const lines{ "f(){", "\t\t\ta();", "\t\t\tb();", "}" };

	std::vector<Shape> const want{  { 1, 2, 1, 2 }, { 2, 2, 1, 2 }, { 3, 2, 1, 2 }  };

	H2U_ASSERT( idtt::Shapes(lines) == want );
	H2U_ASSERT( idtt::Headers(lines) == std::vector<std::size_t>{ 0, 0, 0 } );
}

static auto Transparent_bridge()->void{
	Lines const lines{ "void f(){", "\ta();", "", "// c", "#if X", "\tb();", "}" };

	H2U_ASSERT( idtt::Shapes(lines) == std::vector<Shape>{  { 1, 2, 1, 5 }  } );
}

static auto Siblings()->void{
	Lines const lines{ "void f(){", "\ta();", "}", "", "void g(){", "\tb();", "\tc();", "}" };

	H2U_ASSERT( idtt::Shapes(lines) == std::vector<Shape>{  { 1, 1, 1, 1 }, { 1, 2, 5, 6 }  } );
	H2U_ASSERT( idtt::Headers(lines) == std::vector<std::size_t>{ 0, 4 } );
}

static auto Block_at_file_head()->void{
	Lines const lines{ "\ta();", "b();" };

	H2U_ASSERT( idtt::Shapes(lines) == std::vector<Shape>{  { 1, 1, 0, 0 }  } );
	H2U_ASSERT( idtt::Headers(lines) == std::vector<std::size_t>{ idt::No_line } );
}

static auto No_code()->void{
	Lines const lines{ "", "// only", "#pragma once" };

	H2U_ASSERT( idtt::Shapes(lines).empty() );
}

static auto Length_sum_is_cells()->void{
	Lines const lines{
		"namespace n{", "\tvoid f(){", "\t\tif(x){", "\t\t\t\tg();", "\t\t}", "", "\t\th();", "\t}",
		"}"
	};

	std::vector<idt::Line_info> const infos = idt::Profile(lines);
	std::vector<idt::Block> const blocks = idt::Blocks(infos);

	std::size_t const  
		cells
		= std::accumulate(
			infos.cbegin(), infos.cend(), std::size_t(0),
			[](std::size_t const sum, idt::Line_info const &info)->std::size_t{
				return sum + (info.kind == idt::Line_kind::code ? info.depth : 0);
			}
		)
	;

	std::size_t const  
		length_sum
		= std::accumulate(
			blocks.cbegin(), blocks.cend(), std::size_t(0),
			[](std::size_t const sum, idt::Block const &b)->std::size_t{ return sum + b.length; }
		)
	;

	H2U_ASSERT(cells == length_sum);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Blocks,){
	::Nested_scopes,
	::Depth_jump,
	::Transparent_bridge,
	::Siblings,
	::Block_at_file_head,
	::No_code,
	::Length_sum_is_cells
};

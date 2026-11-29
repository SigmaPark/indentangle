#include "Test_Blocks.hpp"

#include <cstdint>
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

static auto Hashes(Lines const &lines)->std::vector<std::uint64_t>{
	std::vector<idt::Block> const blocks = idt::Blocks( idt::Profile(lines) );
	std::vector<std::uint64_t> out;

	for(idt::Block const &b : blocks){
		out.push_back(b.hash);
	}

	return out;
}

static auto Anchors(Lines const &lines)->std::vector<std::uint64_t>{
	std::vector<idt::Block> const blocks = idt::Blocks( idt::Profile(lines) );
	std::vector<std::uint64_t> out;

	for(idt::Block const &b : blocks){
		out.push_back(b.anchor);
	}

	return out;
}

static auto Hash_ignores_format()->void{
	Lines const base{ "void f(){", "\tint x = g( 1, 2 );", "\tif(x){", "\t\th(x);", "\t}", "}" };

	Lines const reformatted{
		"void f(){", "\tint  x=g(1,2); // why", "", "\tif( x ){", "\t\th( x );", "\t}", "}"
	};

	H2U_ASSERT( Hashes(base) == Hashes(reformatted) );
	H2U_ASSERT( Anchors(base) == Anchors(reformatted) );
}

static auto Hash_sees_content()->void{
	Lines const base{ "void f(){", "\tg(\"a b\");", "}" };
	Lines const changed{ "void f(){", "\tg(\"a  b\");", "}" };
	Lines const deeper{ "void f(){", "\t\tg(\"a b\");", "}" };

	H2U_ASSERT( Hashes(base) != Hashes(changed) );
	H2U_ASSERT( Hashes(base).front() != Hashes(deeper).back() );
}

static auto Anchor_follows_headers()->void{
	Lines const base{ "void f(){", "\tif(x){", "\t\tg();", "\t}", "}" };
	Lines const renamed{ "void k(){", "\tif(x){", "\t\tg();", "\t}", "}" };

	H2U_ASSERT( Hashes(base) == Hashes(renamed) );
	H2U_ASSERT( Anchors(base)[0] != Anchors(renamed)[0] );
	H2U_ASSERT( Anchors(base)[1] != Anchors(renamed)[1] );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Blocks,){
	::Nested_scopes,
	::Depth_jump,
	::Transparent_bridge,
	::Siblings,
	::Block_at_file_head,
	::No_code,
	::Length_sum_is_cells,
	::Hash_ignores_format,
	::Hash_sees_content,
	::Anchor_follows_headers
};

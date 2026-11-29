#include "Test_Aggregate.hpp"

#include "../idt_case.hpp"

using idt::Lines;

static auto Scope_lines(std::string const &head, std::size_t const n)->Lines{
	Lines lines(n, "\tint v;");

	lines.insert(lines.begin(), head);
	lines.push_back("}");

	return lines;
}

static auto Joined(std::vector<Lines> const &parts)->Lines{
	Lines out;

	for(Lines const &part : parts){
		out.insert(out.end(), part.cbegin(), part.cend());
	}

	return out;
}

static auto Split_namespace()->void{
	Lines const whole = Scope_lines("namespace n{", 300);

	Lines const half = Scope_lines("namespace n{", 150);
	Lines const split = Joined({  half, { "int between;" }, half  });

	idt::Report const a = idtt::Run(whole), b = idtt::Run(split);

	H2U_ASSERT(b.blocks.size() == 1);
	H2U_ASSERT(b.blocks.front().block.spans.size() == 2);
	H2U_ASSERT(b.blocks.front().block.length == 300);
	H2U_ASSERT(a.debt == b.debt);
	H2U_ASSERT( idtt::Near(b.debt, 7500.00) );
}

static auto Distinct_namespaces()->void{
	Lines const a = Scope_lines("namespace a{", 10), b = Scope_lines("namespace b{", 10);
	Lines const lines = Joined({ a, b });

	H2U_ASSERT( idtt::Run(lines).blocks.size() == 2 );
}

static auto Anonymous_and_extern()->void{
	Lines const anonymous = Scope_lines("namespace{", 5), spaced = Scope_lines("namespace {", 5);
	Lines const c_linkage = Scope_lines("extern \"C\" {", 4);
	Lines const tight = Scope_lines("extern \"C\"{", 4);
	Lines const lines = Joined({ anonymous, c_linkage, spaced, tight });

	idt::Report const report = idtt::Run(lines);

	H2U_ASSERT(report.blocks.size() == 2);
	H2U_ASSERT(report.blocks[0].block.length == 10);
	H2U_ASSERT(report.blocks[1].block.length == 8);
	H2U_ASSERT(report.blocks[0].block.scope == "n:");
	H2U_ASSERT(report.blocks[1].block.scope == "e:C");
}

static auto Nested_paths()->void{
	Lines const once{ "namespace a{", "\tnamespace b{", "\t\tint x;", "\t}", "\tint y;", "}" };
	Lines const inline_once{ "inline namespace a{", "\tnamespace c{", "\t\tint z;", "\t}", "}" };
	idt::Report const report = idtt::Run( Joined({ once, once, inline_once }) );

	H2U_ASSERT(report.blocks.size() == 3);
	H2U_ASSERT(report.blocks[0].block.scope == "n:a");
	H2U_ASSERT(report.blocks[0].block.length == 11);
	H2U_ASSERT(report.blocks[0].block.spans.size() == 3);
	H2U_ASSERT(report.blocks[1].block.scope == "n:a/n:b");
	H2U_ASSERT(report.blocks[1].block.length == 2);
	H2U_ASSERT(report.blocks[2].block.scope == "n:a/n:c");
}

static auto Inner_blocks_stay()->void{
	Lines const part{ "namespace n{", "\tvoid f(){", "\t\tg();", "\t}", "}" };
	idt::Report const report = idtt::Run( Joined({ part, part }) );

	H2U_ASSERT(report.blocks.size() == 3);
	H2U_ASSERT(report.blocks[0].block.length == 6);
	H2U_ASSERT(report.blocks[1].block.scope.empty());
	H2U_ASSERT(report.blocks[2].block.scope.empty());
}

static auto Classes_are_not_merged()->void{
	Lines const s = Scope_lines("struct S{", 5);
	Lines const lines = Joined({  s, s, { "// namespace x{" }  });

	H2U_ASSERT( idtt::Run(lines).blocks.size() == 2 );
}

static auto Qualified_name()->void{
	Lines const tight = Scope_lines("namespace a::b{", 3);
	Lines const spaced = Scope_lines("namespace a::b {", 3);
	Lines const lines = Joined({ tight, spaced });
	idt::Report const report = idtt::Run(lines);

	H2U_ASSERT(report.blocks.size() == 1);
	H2U_ASSERT(report.blocks.front().block.scope == "n:a::b");
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Aggregate,){
	::Split_namespace,
	::Distinct_namespaces,
	::Anonymous_and_extern,
	::Nested_paths,
	::Inner_blocks_stay,
	::Classes_are_not_merged,
	::Qualified_name
};

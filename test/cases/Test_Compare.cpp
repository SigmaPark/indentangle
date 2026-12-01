#include "Test_Compare.hpp"

#include <cmath>

#include "../idt_case.hpp"
#include "indentangle/compare.hpp"

using idt::Change;
using idt::Lines;

struct Diff{
	idt::Report base;
	idt::Report now;
	idt::Delta delta;
};

static auto Diff_of(Lines const &base, Lines const &now)->Diff{
	idt::Report const b = idtt::Run(base), n = idtt::Run(now);

	return Diff{ b, n, idt::Compare(b, n) };
}

static auto Changes(Diff const &d)->std::vector<Change>{
	std::vector<Change> out;

	for(idt::Touched const &t : d.delta.touched){
		out.push_back(t.change);
	}

	return out;
}

static auto Reconstructs(Diff const &d)->bool{
	double gained = 0.0, lost = 0.0;

	for(idt::Touched const &t : d.delta.touched){
		gained += d.now.blocks[t.now].debt;
	}

	for(std::size_t const i : d.delta.unmatched_base){
		lost += d.base.blocks[i].debt;
	}

	double const change = d.now.debt - d.base.debt;

	return std::fabs(change - gained + lost) < 0.000001;
}

static Lines const Base{
	"int helper(int v){", "\treturn v + 1;", "}", "", "void run(int x){", "\tint y = x;", "",
	"\tif(y > 0){", "\t\tuse(y);", "\t\tlog(y);", "\t}", "", "\tfinish(y);", "}"
};

static auto Comment_and_blank_only()->void{
	Lines const now{
		"// helpers", "int helper(int v){", "\treturn v + 1; // plus one", "}", "", "",
		"void run(int x){", "\tint y = x;", "", "\t/* check */", "\tif(y > 0){", "", "\t\tuse(y);",
		"\t\tlog(y);", "\t}", "", "\tfinish(y);", "}"
	};

	Diff const d = Diff_of(Base, now);

	H2U_ASSERT(d.delta.touched.empty());
	H2U_ASSERT(d.delta.unmatched_base.empty());
}

static auto Reformat_only()->void{
	Lines const now{
		"int helper(int v){", "\treturn v+1;", "}", "", "void run(int x){", "\tint y=x;", "",
		"\tif( y > 0 ){", "\t\tuse( y );", "\t\tlog(y);", "\t}", "", "\tfinish(y) ;", "}"
	};

	H2U_ASSERT( Diff_of(Base, now).delta.touched.empty() );
}

static auto Rename_only()->void{
	Lines now = Base;

	now[0] = "int helper_renamed(int v){";
	now[4] = "void execute(int x){";

	Diff const d = Diff_of(Base, now);

	H2U_ASSERT(d.delta.touched.empty());
	H2U_ASSERT(d.delta.unmatched_base.empty());
}

static auto Move_whole_function()->void{
	Lines const now{
		"void run(int x){", "\tint y = x;", "", "\tif(y > 0){", "\t\tuse(y);", "\t\tlog(y);", "\t}",
		"", "\tfinish(y);", "}", "", "int helper(int v){", "\treturn v + 1;", "}"
	};

	H2U_ASSERT( Diff_of(Base, now).delta.touched.empty() );
}

static auto One_added_line()->void{
	Lines now = Base;

	now.insert(now.begin() + 10, "\t\ttrace(y);");

	Diff const d = Diff_of(Base, now);

	H2U_ASSERT( Changes(d) == std::vector<Change>{ Change::grown, Change::grown } );
	H2U_ASSERT(d.now.blocks[ d.delta.touched[0].now ].block.depth == 1);
	H2U_ASSERT(d.now.blocks[ d.delta.touched[1].now ].block.depth == 2);
	H2U_ASSERT(d.delta.touched[0].base.has_value());
	H2U_ASSERT( Reconstructs(d) );
}

static auto Shrunk_same_and_added()->void{
	Lines now = Base;

	now.erase(now.begin() + 9);
	now[1] = "\treturn v + 2;";
	now.insert(now.end(), { "", "void extra(){", "\tdo_it();", "}" });

	Diff const d = Diff_of(Base, now);

	std::vector<Change> const want{ Change::same, Change::shrunk, Change::shrunk, Change::added };

	H2U_ASSERT( Changes(d) == want );
	H2U_ASSERT(!d.delta.touched.back().base.has_value());
	H2U_ASSERT( Reconstructs(d) );
}

static auto Removed_function()->void{
	Lines const now(Base.begin() + 4, Base.end());
	Diff const d = Diff_of(Base, now);

	H2U_ASSERT(d.delta.touched.empty());
	H2U_ASSERT(d.delta.unmatched_base.size() == 1);
	H2U_ASSERT( Reconstructs(d) );
}

static auto Duplicates_count()->void{
	Lines const one{ "void f(){", "\tg();", "}" };
	Lines const two{ "void f(){", "\tg();", "}", "void h(){", "\tg();", "}" };
	Diff const d = Diff_of(one, two);

	H2U_ASSERT( Changes(d) == std::vector<Change>{ Change::added } );
	H2U_ASSERT(d.delta.touched.front().now == 1);
}

static auto Namespace_block_is_touched()->void{
	Lines const base{ "namespace n{", "\tvoid f(){", "\t\tg();", "\t}", "}" };
	Lines const now{ "namespace n{", "\tvoid f2(){", "\t\tg();", "\t}", "}" };
	Diff const d = Diff_of(base, now);

	H2U_ASSERT( Changes(d) == std::vector<Change>{ Change::same } );
	H2U_ASSERT(!d.now.blocks[d.delta.touched.front().now].block.scope.empty());
}

static auto Large_edit_reconstructs()->void{
	Lines now = Base;

	now.insert(now.begin() + 8, { "\t\tfor(int i = 0; i < y; ++i){", "\t\t\tstep(i);", "\t\t}" });
	now.erase(now.begin() + 1);
	now.insert(now.begin() + 1, "\tint w = v * 2;");

	H2U_ASSERT(  Reconstructs( Diff_of(Base, now) )  );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Compare,){
	::Comment_and_blank_only,
	::Reformat_only,
	::Rename_only,
	::Move_whole_function,
	::One_added_line,
	::Shrunk_same_and_added,
	::Removed_function,
	::Duplicates_count,
	::Namespace_block_is_touched,
	::Large_edit_reconstructs
};

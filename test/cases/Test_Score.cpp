#include "Test_Score.hpp"

#include <numeric>

#include "../idt_case.hpp"

using idt::Lines;

static auto Debt_identities()->void{
	Lines const lines{
		"void f(){", "\tint x;", "\tif(x){", "\t\tg();", "\t\tfor(;;){", "\t\t\th();", "\t\t}",
		"\t}", "}", "void k(){", "\tm();", "}"
	};

	idt::Report const report = idtt::Run(lines);

	double const  
		debt_sum
		= std::accumulate(
			report.blocks.cbegin(), report.blocks.cend(), 0.0,
			[](double const sum, idt::Scored_block const &b)->double{ return sum + b.debt; }
		)
	;

	std::size_t const  
		length_sum
		= std::accumulate(
			report.blocks.cbegin(), report.blocks.cend(), std::size_t(0),
			[](std::size_t const sum, idt::Scored_block const &b)->std::size_t{
				return sum + b.block.length;
			}
		)
	;

	H2U_ASSERT(report.debt == debt_sum);
	H2U_ASSERT(report.cells == length_sum);
	H2U_ASSERT(report.cells == 13);
	H2U_ASSERT( report.score == 100.0 - report.debt / static_cast<double>(report.cells) );
}

static auto Debt_from_score()->void{
	idt::Report const report = idtt::Run( idtt::Function_body(2, 150) );
	idt::Scored_block const &deep = report.blocks.back();

	H2U_ASSERT(deep.area == 300);
	H2U_ASSERT(  idtt::Near( deep.debt, deep.cells * (100.0 - deep.score) )  );
	H2U_ASSERT( idtt::Near(deep.debt, 3750.00) );
}

static auto Empty_file()->void{
	idt::Report const report = idtt::Run(Lines{ "", "// c", "int x;" });

	H2U_ASSERT(report.blocks.empty());
	H2U_ASSERT(report.cells == 0);
	H2U_ASSERT(report.debt == 0.0);
	H2U_ASSERT(report.score == 100.0);
}

static auto No_dilution()->void{
	Lines lines = idtt::Function_body(1, 300);
	double const before = idtt::Run(lines).blocks.front().debt;

	for(int i = 0; i < 100; ++i){
		lines.insert(lines.end(), { "void g(){", "\tstep();", "}" });
	}

	idt::Report const after = idtt::Run(lines);

	H2U_ASSERT(after.blocks.front().debt == before);
	H2U_ASSERT(after.debt > before);
	H2U_ASSERT(  after.score > idtt::Run( idtt::Function_body(1, 300) ).score  );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Score,){
	::Debt_identities,
	::Debt_from_score,
	::Empty_file,
	::No_dilution
};

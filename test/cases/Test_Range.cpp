#include "Test_Range.hpp"

#include "../idt_case.hpp"

using idt::Line_span;
using idt::Lines;

static auto Measured(Lines const &lines, Line_span const range)->idt::Report{
	return idt::Measure(lines, range, idt::Default_params());
}

static auto Whole_range_is_no_range()->void{
	Lines const lines = idtt::Function_body(2, 30);

	idt::Report const whole = idtt::Run(lines);
	idt::Report const ranged = Measured(lines, Line_span{ 0, lines.size() - 1 });

	H2U_ASSERT( idtt::Same_values(whole, ranged) );
}

static auto Area_is_not_cut()->void{
	Lines const lines = idtt::Function_body(1, 300);
	idt::Report const report = Measured(lines, Line_span{ 10, 19 });
	idt::Scored_block const &b = report.blocks.front();

	H2U_ASSERT(b.area == 300);
	H2U_ASSERT(b.cells == 10);
	H2U_ASSERT( idtt::Near(b.score, 75.00) );
	H2U_ASSERT( idtt::Near(b.debt, 250.00) );
	H2U_ASSERT(report.cells == 10);
	H2U_ASSERT( idtt::Near(report.score, 75.00) );
}

static auto Range_outside_blocks()->void{
	Lines const lines{ "int a;", "void f(){", "\tg();", "}", "int b;" };
	idt::Report const report = Measured(lines, Line_span{ 4, 4 });

	H2U_ASSERT(report.cells == 0);
	H2U_ASSERT(report.debt == 0.0);
	H2U_ASSERT(report.score == 100.0);
	H2U_ASSERT(report.blocks.size() == 1);
	H2U_ASSERT(report.blocks.front().cells == 0);
}

static auto Weighted_by_cells()->void{
	Lines const lines{
		"void f(){", "\ta();", "\tif(x){", "\t\tb();", "\t\tc();", "\t}", "\td();", "}"
	};

	idt::Report const report = Measured(lines, Line_span{ 3, 5 });

	H2U_ASSERT(report.cells == 5);
	H2U_ASSERT(report.blocks[0].cells == 3);
	H2U_ASSERT(report.blocks[1].cells == 2);
	H2U_ASSERT(report.score == 100.0 - report.debt / 5.0);
}

static auto Merged_spans()->void{
	Lines const lines{
		"namespace n{", "\tint a;", "\tint b;", "}", "int c;", "namespace n{", "\tint d;", "}"
	};

	idt::Report const report = Measured(lines, Line_span{ 2, 6 });

	H2U_ASSERT(report.blocks.size() == 1);
	H2U_ASSERT(report.blocks.front().area == 3);
	H2U_ASSERT(report.blocks.front().cells == 2);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Range,){
	::Whole_range_is_no_range,
	::Area_is_not_cut,
	::Range_outside_blocks,
	::Weighted_by_cells,
	::Merged_spans
};

#include "Test_Holes.hpp"

#include "../idt_case.hpp"

using idt::Lines;

static auto Blank_and_comment_lines()->void{
	Lines const base{ "void f(){", "\ta();", "\tif(x){", "\t\tb();", "\t}", "\tc();", "}" };

	Lines const holed{
		"void f(){", "", "\ta();", "", "\t// why", "\tif(x){", "", "\t\tb();", "\t\t/* note",
		"\t\t   more */", "\t}", "", "\tc();", "}"
	};

	H2U_ASSERT(  idtt::Same_values( idtt::Run(base), idtt::Run(holed) )  );
}

static auto Column_zero_comment_and_directive()->void{
	Lines const base{ "void f(){", "\ta();", "\tb();", "\tc();", "}" };

	Lines const holed{
		"void f(){", "\ta();", "// split?", "\tb();", "#if 1", "\tc();", "#endif", "}"
	};

	H2U_ASSERT(  idtt::Same_values( idtt::Run(base), idtt::Run(holed) )  );
}

static auto Raw_string_close_at_column_zero()->void{
	Lines const indented{
		"void f(){", "\tauto s = R\"(", "\t\tbody", "\t)\";", "\tg();", "}"
	};

	Lines const holed{ "void f(){", "\tauto s = R\"(", "body", ")\";", "\tg();", "}" };

	H2U_ASSERT(  idtt::Same_values( idtt::Run(indented), idtt::Run(holed) )  );
	H2U_ASSERT( idtt::Run(holed).blocks.size() == 1 );
}

static auto Repeated_access_label()->void{
	Lines const base{
		"class A{", "public:", "\tvoid f();", "\tvoid g();", "\tvoid h();", "", "private:",
		"\tint _x;", "};"
	};

	Lines const holed{
		"class A{", "public:", "\tvoid f();", "", "public:", "\tvoid g();", "", "public:",
		"\tvoid h();", "", "private:", "\tint _x;", "};"
	};

	H2U_ASSERT(  idtt::Same_values( idtt::Run(base), idtt::Run(holed) )  );
	H2U_ASSERT( idtt::Run(holed).blocks.size() == 1 );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Holes,){
	::Blank_and_comment_lines,
	::Column_zero_comment_and_directive,
	::Raw_string_close_at_column_zero,
	::Repeated_access_label
};

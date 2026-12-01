#include "Test_Profile.hpp"

#include "../idt_case.hpp"

using idt::Line_kind;
using idt::Lines;

static auto Depth_units()->void{
	Lines const lines = { "a();", "\tb();", "    c();", "\t    d();", "      e();", "  \tf();" };

	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 0, 1, 1, 2, 1, 1 } );
}

static auto Line_kinds()->void{
	Lines const lines{
		"class A{", "public:", "\tint x;", "", "\t// note", "#if X", "\tint y; // tail", "};"
	};

	std::vector<Line_kind> const want{
		Line_kind::code, Line_kind::access_label, Line_kind::code, Line_kind::blank,
		Line_kind::comment, Line_kind::preproc, Line_kind::code, Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
}

static auto Access_label_forms()->void{
	Lines const lines{
		"\tprivate: // x", "\tpublic: int x;", "\tprotected :", "\tcase 1:", "\tdefault:"
	};

	std::vector<Line_kind> const want{
		Line_kind::access_label, Line_kind::code, Line_kind::access_label, Line_kind::code,
		Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
}

static auto Block_comment_lines()->void{
	Lines const lines = { "void f(){", "\t/* start", "end */", "\tg();", "}" };

	std::vector<Line_kind> const want{
		Line_kind::code, Line_kind::comment, Line_kind::comment, Line_kind::code, Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 0, 0, 0, 1, 0 } );
}

static auto Code_after_comment_close()->void{
	Lines const lines = { "void f(){", "\t\tg(); /* a", "b */ h();", "\t\tk();", "}" };

	std::vector<Line_kind> const want{
		Line_kind::code, Line_kind::code, Line_kind::code, Line_kind::code, Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 0, 2, 2, 2, 0 } );
}

static auto Raw_string_lines()->void{
	Lines const lines = { "void f(){", "\tauto s = R\"(", "body", ")\";", "\tg();", "}" };

	std::vector<Line_kind> const want{
		Line_kind::code, Line_kind::code, Line_kind::literal_body, Line_kind::code,
		Line_kind::code, Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 0, 1, 1, 1, 1, 0 } );
}

static auto Raw_string_close_alone()->void{
	Lines const lines = { "\tf(", "\t\tR\"x(", "a )\" b", ")x\"", "\t);" };

	std::vector<Line_kind> const want{
		Line_kind::code, Line_kind::code, Line_kind::literal_body, Line_kind::literal_body,
		Line_kind::code
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
}

static auto Continued_string()->void{
	Lines const lines = { "\ts = \"abc\\", "def\";", "\tt();" };

	H2U_ASSERT(
		idtt::Kinds(lines)
		== std::vector<Line_kind>{ Line_kind::code, Line_kind::code, Line_kind::code }
	);

	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 1, 1, 1 } );
}

static auto Normalized_code()->void{
	Lines const lines{
		"\tf( a ,  b );", "\treturn  x;", "\tg(\"a  b\");", "\ts = \"http://x\"; // c",
		"\tint x = 1'000; /* c */", "\tchar c = ' ';"
	};

	std::vector<std::string> const want{
		"f(a,b);", "return x;", "g(\"a  b\");", "s=\"http://x\";", "int x=1'000;", "char c=' ';"
	};

	H2U_ASSERT( idtt::Codes(lines) == want );
}

static auto Directive_continuation()->void{
	Lines const lines = { "#define M(x) \\", "\tdo_it(x)", "void f();" };

	H2U_ASSERT(
		idtt::Kinds(lines)
		== std::vector<Line_kind>{ Line_kind::macro, Line_kind::macro, Line_kind::code }
	);
}

static auto Directive_kinds()->void{
	Lines const lines{
		"#  define X 1", "#if defined(X)", "#include \"a.h\" \\", "\tmore", "#defined_not", "#endif"
	};

	std::vector<Line_kind> const want{
		Line_kind::macro, Line_kind::preproc, Line_kind::preproc, Line_kind::preproc,
		Line_kind::preproc, Line_kind::preproc
	};

	H2U_ASSERT( idtt::Kinds(lines) == want );
}

static auto Line_comment_continuation()->void{
	Lines const lines = { "// a \\", "b();", "c();" };

	H2U_ASSERT(
		idtt::Kinds(lines)
		== std::vector<Line_kind>{ Line_kind::comment, Line_kind::comment, Line_kind::code }
	);
}

static auto Transparent_depth()->void{
	Lines const lines = { "", "\t\ta();", "", "\tb();", "" };

	H2U_ASSERT( idtt::Depths(lines) == std::vector<std::size_t>{ 0, 2, 1, 1, 0 } );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Profile,){
	::Depth_units,
	::Line_kinds,
	::Access_label_forms,
	::Block_comment_lines,
	::Code_after_comment_close,
	::Raw_string_lines,
	::Raw_string_close_alone,
	::Continued_string,
	::Normalized_code,
	::Directive_continuation,
	::Directive_kinds,
	::Line_comment_continuation,
	::Transparent_depth
};

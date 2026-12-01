#include "Test_Census.hpp"

#include "../idt_case.hpp"

using idt::Lines;

static auto Functions_of(Lines const &lines)->std::size_t{
	return idt::Count_functions( idt::Profile(lines) );
}

static auto Plain_definitions()->void{
	Lines const lines{ "void f(){", "\tg();", "}", "auto h(int x)->int{", "\treturn x;", "}" };

	H2U_ASSERT( Functions_of(lines) == 2 );
}

static auto Declarations_are_not_definitions()->void{
	Lines const lines{
		"void f();", "auto g()->int;", "virtual void h() = 0;", "S() = default;",
		"#define F(x) void x(){}", "extern int x;"
	};

	H2U_ASSERT( Functions_of(lines) == 0 );
}

static auto Control_statements()->void{
	Lines const lines{
		"void f(){", "\tif(x){", "\t}", "\telse if(y){", "\t}", "\tfor(int i = 0; i < n; ++i){",
		"\t}", "\twhile(z){", "\t}", "\tswitch(w){", "\t}", "\ttry{", "\t}", "\tcatch(...){",
		"\t}", "\tif constexpr(B){", "\t}", "}"
	};

	H2U_ASSERT( Functions_of(lines) == 1 );
}

static auto Lambdas()->void{
	Lines const lines{
		"void f(){", "\tauto g = [](int x){ return x; };", "\tauto h = [&]{ return 1; };",
		"\tstd::sort(", "\t\ta, b,", "\t\t[](int p, int q)->bool{", "\t\t\treturn p < q;", "\t\t}",
		"\t);", "}"
	};

	H2U_ASSERT( Functions_of(lines) == 1 );
}

static auto Class_members()->void{
	Lines const lines{
		"class A{", "public:", "\tA() : _v(0){}", "", "\tA(int x)", "\t: _v(x), _w{ 1 }{", "\t}",
		"", "\tauto value() const noexcept->int{ return _v; }", "\tvoid set(int v){ _v = v; }",
		"\tvoid reset() noexcept(true){ _v = 0; }", "", "private:", "\tint _v, _w;", "};"
	};

	H2U_ASSERT( Functions_of(lines) == 5 );
}

static auto Multi_line_signature()->void{
	Lines const lines{
		"template<class T>", "auto Foo<T>::bar(", "\tint a, int b", ")->std::vector<T>{",
		"\treturn{};", "}"
	};

	H2U_ASSERT( Functions_of(lines) == 1 );
}

static auto Operators()->void{
	Lines const lines{
		"auto operator==(A const &x) const->bool{ return true; }",
		"auto operator()(int x)->int{ return x; }",
		"auto operator[](int i)->int &{ return a[i]; }",
		"operator bool() const{ return true; }"
	};

	H2U_ASSERT( Functions_of(lines) == 4 );
}

static auto Literals_are_opaque()->void{
	Lines const lines{
		"void f(){", "\tputs(\"g(){\");", "\tchar const c = '(';", "\tauto s = R\"x(h(){)x\";", "}"
	};

	H2U_ASSERT( Functions_of(lines) == 1 );
}

static auto Code_line_count()->void{
	Lines const lines{ "// c", "void f(){", "", "\tg();", "#if X", "}" };

	idt::Census const census = idt::Take_census( idt::Profile(lines) );

	H2U_ASSERT(census.code_lines == 3);
	H2U_ASSERT(census.macro_lines == 0);
	H2U_ASSERT(census.functions == 1);
}

static auto Macro_line_count()->void{
	Lines const lines{
		"#define ONE 1", "#define BODY(x) \\", "\tdo{ \\", "\t\tx; \\", "\t}while(0)",
		"#if ONE", "#endif", "void f(){", "\tBODY(g());", "}"
	};

	idt::Census const census = idt::Take_census( idt::Profile(lines) );

	H2U_ASSERT(census.macro_lines == 5);
	H2U_ASSERT(census.code_lines == 3);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Census,){
	::Plain_definitions,
	::Declarations_are_not_definitions,
	::Control_statements,
	::Lambdas,
	::Class_members,
	::Multi_line_signature,
	::Operators,
	::Literals_are_opaque,
	::Code_line_count,
	::Macro_line_count
};

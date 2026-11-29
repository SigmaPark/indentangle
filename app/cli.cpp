#include "cli.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>

namespace idt{
	static auto Parse_count(std::string const &s)->std::optional<std::size_t>;

	static auto Take_value(
		std::vector<std::string> const &args, std::size_t &i
	)->std::optional<std::string>;

	static auto Apply_top(std::string const &value, Options &o)->bool;

	static auto Apply_option(
		std::vector<std::string> const &args, std::size_t &i, Options &o
	)->bool;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Parse_count(std::string const &s)->std::optional<std::size_t>{
	auto const  
		is_digit_f
		= [](char const c)->bool{ return std::isdigit( static_cast<unsigned char>(c) ) != 0; }
	;

	if( s.empty() || s.size() > 18 || !std::all_of(s.cbegin(), s.cend(), is_digit_f) ){
		return std::nullopt;
	}

	return static_cast<std::size_t>( std::stoull(s) );
}

auto idt::Take_value(
	std::vector<std::string> const &args, std::size_t &i
)->std::optional<std::string>{
	if(i + 1 >= args.size()){
		std::cerr << "error: " << args[i] << " requires a value\n";

		return std::nullopt;
	}

	return args[++i];
}

auto idt::Apply_top(std::string const &value, Options &o)->bool{
	std::optional<std::size_t> const n = Parse_count(value);

	if(value != "all" && !n){
		std::cerr << "error: invalid --top value: " << value << "\n";

		return false;
	}

	o.top = n;

	return true;
}

auto idt::Apply_option(
	std::vector<std::string> const &args, std::size_t &i, Options &o
)->bool{
	std::string const &a = args[i];

	if(a == "-r"){
		o.recur = true;

		return true;
	}

	if(a == "--top"){
		std::optional<std::string> const v = Take_value(args, i);

		return v && Apply_top(*v, o);
	}

	std::cerr << "error: unknown option: " << a << "\n";

	return false;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Parse_args(std::vector<std::string> const &args)->std::optional<Options>{
	Options o{ {}, false, std::size_t(10), Default_params() };

	for(std::size_t i = 0; i < args.size(); ++i){
		bool const option = args[i].size() > 1 && args[i].front() == '-';

		if( option && !Apply_option(args, i, o) ){
			return std::nullopt;
		}

		if(!option){
			o.targets.push_back(args[i]);
		}
	}

	if(o.targets.empty()){
		return std::nullopt;
	}

	return o;
}

void idt::Print_usage(){
	std::cerr
	<< "usage:\n"
	<< "  indentangle <file|directory>... [-r] [--top <N|all>]\n";
}

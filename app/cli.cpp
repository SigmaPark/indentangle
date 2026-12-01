#include "cli.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace idt{
	static auto Parse_count(std::string const &s)->std::optional<std::size_t>;

	static auto Take_value(
		std::vector<std::string> const &args, std::size_t &i
	)->std::optional<std::string>;

	static auto Parse_range(std::string const &s)->std::optional<Line_span>;
	static auto Parse_positive(std::string const &s)->std::optional<double>;
	static auto Apply_top(std::string const &value, Options &o)->bool;
	static auto Apply_range(std::string const &value, Options &o)->bool;

	static auto Apply_param(
		std::string const &name, std::string const &value, double &param
	)->bool;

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

auto idt::Parse_range(std::string const &s)->std::optional<Line_span>{
	std::size_t const colon = s.find(':');

	if(colon == std::string::npos){
		return std::nullopt;
	}

	std::string const head = s.substr(0, colon), tail = s.substr(colon + 1);
	std::optional<std::size_t> const start = head.empty() ? std::size_t(1) : Parse_count(head);
	std::optional<std::size_t> const end = tail.empty() ? No_line : Parse_count(tail);

	if(!start || !end || *start == 0 || *end == 0 || *start > *end){
		return std::nullopt;
	}

	return Line_span{ *start - 1, *end == No_line ? No_line : *end - 1 };
}

auto idt::Parse_positive(std::string const &s)->std::optional<double>{
	char *end = nullptr;
	double const v = s.empty() ? 0.0 : std::strtod(s.c_str(), &end);
	bool const whole = end != nullptr && *end == '\0';

	return whole && std::isfinite(v) && v > 0.0 ? std::optional<double>(v) : std::nullopt;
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

auto idt::Apply_range(std::string const &value, Options &o)->bool{
	o.range = Parse_range(value);

	if(!o.range){
		std::cerr << "error: invalid -b range: " << value << "\n";
	}

	return o.range.has_value();
}

auto idt::Apply_param(
	std::string const &name, std::string const &value, double &param
)->bool{
	std::optional<double> const v = Parse_positive(value);

	if(!v){
		std::cerr << "error: invalid " << name << " value: " << value << "\n";

		return false;
	}

	param = *v;

	return true;
}

auto idt::Apply_option(
	std::vector<std::string> const &args, std::size_t &i, Options &o
)->bool{
	std::string const &a = args[i];

	if(a == "-r" || a == "--json" || a == "--gate"){
		bool &flag = a == "-r" ? o.recur : a == "--json" ? o.json : o.gate;

		flag = true;

		return true;
	}

	if(a == "--top"){
		std::optional<std::string> const v = Take_value(args, i);

		return v && Apply_top(*v, o);
	}

	if(a == "--a0" || a == "--p"){
		std::optional<std::string> const v = Take_value(args, i);

		return v && Apply_param(a, *v, a == "--a0" ? o.params.a0 : o.params.p);
	}

	if(a == "--against"){
		std::optional<std::string> const v = Take_value(args, i);

		o.against = v;

		return v.has_value();
	}

	if(a == "-b"){
		if(i + 1 >= args.size()){
			std::cerr << "error: -b requires a range argument (e.g. 3:50, 3:, :50)\n";

			return false;
		}

		return Apply_range(args[++i], o);
	}

	std::cerr << "error: unknown option: " << a << "\n";

	return false;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Parse_args(std::vector<std::string> const &args)->std::optional<Options>{
	Options o{
		{}, false, std::size_t(10), std::nullopt, Default_params(), std::nullopt, false, false
	};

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
	<< "  indentangle <file|directory>... [-r] [--top <N|all>] [--a0 <x>] [--p <x>]\n"
	<< "  indentangle <file> -b <start>:<end>    (e.g. 3:50, 3:, :50)\n"
	<< "  indentangle <file|directory>... --against <baseline-dir> [--json] [--gate]\n";
}

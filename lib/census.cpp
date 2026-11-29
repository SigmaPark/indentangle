#include "indentangle/census.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace idt{
	using Tokens = std::vector<std::string>;

	static std::size_t constexpr Npos = static_cast<std::size_t>(-1);

	static auto is_word_char(char const c)->bool;
	static auto is_digit(char const c)->bool;
	static auto is_word(std::string const &token)->bool;
	static auto is_one_of(std::string const &token, std::vector<std::string> const &set)->bool;
	static auto Raw_close(std::string const &code, std::size_t const quote)->std::string;
	static auto Literal_stop(std::string const &code, std::size_t const quote)->std::size_t;
	static auto Word_stop(std::string const &code, std::size_t const from)->std::size_t;
	static void Lex(std::string const &code, Tokens &out);
	static auto Lex_all(std::vector<Line_info> const &infos)->Tokens;

	static auto Match(
		Tokens const &toks, std::size_t const open, std::string const &left,
		std::string const &right
	)->std::size_t;

	static auto Skip_angles(Tokens const &toks, std::size_t const from)->std::size_t;
	static auto is_callee(Tokens const &toks, std::size_t const paren)->bool;
	static auto Skip_trailing_return(Tokens const &toks, std::size_t const from)->std::size_t;
	static auto Init_list_body(Tokens const &toks, std::size_t const from)->std::size_t;
	static auto Body_brace(Tokens const &toks, std::size_t const from)->std::size_t;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::is_word_char(char const c)->bool{
	return std::isalnum( static_cast<unsigned char>(c) ) != 0 || c == '_';
}

auto idt::is_digit(char const c)->bool{ return std::isdigit( static_cast<unsigned char>(c) ) != 0; }

auto idt::is_word(std::string const &token)->bool{
	return !token.empty() && is_word_char(token.front()) && !is_digit(token.front());
}

auto idt::is_one_of(std::string const &token, std::vector<std::string> const &set)->bool{
	return std::find(set.cbegin(), set.cend(), token) != set.cend();
}

auto idt::Raw_close(std::string const &code, std::size_t const quote)->std::string{
	std::size_t start = quote;

	while( start > 0 && is_word_char(code[start - 1]) ){
		--start;
	}

	std::string const prefix = code.substr(start, quote - start);
	std::size_t const open = code.find('(', quote);

	bool const  
		raw
		= code[quote] == '"' && open != std::string::npos
		&& is_one_of(prefix, { "R", "LR", "uR", "UR", "u8R" })
	;

	return raw ? ")" + code.substr(quote + 1, open - quote - 1) + "\"" : std::string();
}

auto idt::Literal_stop(std::string const &code, std::size_t const quote)->std::size_t{
	std::string const close = Raw_close(code, quote);

	if(!close.empty()){
		std::size_t const end = code.find(close, quote);

		return end == std::string::npos ? code.size() : end + close.size();
	}

	for(std::size_t i = quote + 1; i < code.size(); ++i){
		if(code[i] == '\\'){
			++i;
		}
		else if(code[i] == code[quote]){
			return i + 1;
		}
	}

	return code.size();
}

auto idt::Word_stop(std::string const &code, std::size_t const from)->std::size_t{
	bool const number = is_digit(code[from]);
	std::size_t i = from;

	while(  i < code.size() && ( is_word_char(code[i]) || (number && code[i] == '\'') )  ){
		++i;
	}

	return i;
}

void idt::Lex(std::string const &code, Tokens &out){
	std::size_t i = 0;

	while(i < code.size()){
		char const c = code[i];
		std::string const pair = code.substr(i, 2);

		if(c == ' '){
			++i;
		}
		else if(c == '"' || c == '\''){
			std::size_t const stop = Literal_stop(code, i);

			out.push_back( std::string(2, c) );
			i = stop;
		}
		else if( is_word_char(c) ){
			std::size_t const stop = Word_stop(code, i);

			out.push_back( code.substr(i, stop - i) );
			i = stop;
		}
		else if(pair == "->" || pair == "::"){
			out.push_back(pair);
			i += 2;
		}
		else{
			out.push_back( std::string(1, c) );
			++i;
		}
	}
}

auto idt::Lex_all(std::vector<Line_info> const &infos)->Tokens{
	Tokens toks;

	for(Line_info const &info : infos){
		Lex(info.code, toks);
	}

	return toks;
}

auto idt::Match(
	Tokens const &toks, std::size_t const open, std::string const &left,
	std::string const &right
)->std::size_t{
	std::size_t level = 0;

	for(std::size_t i = open; i < toks.size(); ++i){
		level += toks[i] == left ? 1 : 0;
		level -= toks[i] == right ? 1 : 0;

		if(level == 0){
			return i;
		}
	}

	return Npos;
}

auto idt::Skip_angles(Tokens const &toks, std::size_t const from)->std::size_t{
	return from < toks.size() && toks[from] == "<" ? Match(toks, from, "<", ">") : from;
}

auto idt::is_callee(Tokens const &toks, std::size_t const paren)->bool{
	static std::vector<std::string> const  
		Keywords{
			"if", "for", "while", "switch", "catch", "return", "sizeof", "alignof", "decltype",
			"noexcept", "throw", "static_assert", "alignas", "typeid", "constexpr", "new",
			"delete", "case", "and", "or", "not", "co_await", "co_return", "co_yield"
		}
	;

	if(paren == 0){
		return false;
	}

	std::string const &prev = toks[paren - 1];

	if( is_word(prev) ){
		return !is_one_of(prev, Keywords);
	}

	if(prev == ">"){
		return true;
	}

	std::size_t const reach = std::min<std::size_t>(paren, 3);

	for(std::size_t back = 2; back <= reach; ++back){
		if(toks[paren - back] == "operator"){
			return prev != "]" || toks[paren - 2] == "[";
		}
	}

	return false;
}

auto idt::Skip_trailing_return(Tokens const &toks, std::size_t const from)->std::size_t{
	std::size_t k = from;

	while( k < toks.size() && !is_one_of(toks[k], { "{", ";", "=" }) ){
		k = toks[k] == "(" ? Match(toks, k, "(", ")") : k;

		if(k == Npos){
			return Npos;
		}

		++k;
	}

	return k;
}

auto idt::Init_list_body(Tokens const &toks, std::size_t const from)->std::size_t{
	std::size_t k = from;

	while(k < toks.size()){
		std::size_t const name = k;

		while(  k < toks.size() && ( is_word(toks[k]) || toks[k] == "::" )  ){
			k = Skip_angles(toks, k + 1);
		}

		if( k == name || k >= toks.size() || k == Npos || (toks[k] != "(" && toks[k] != "{") ){
			return Npos;
		}

		k = toks[k] == "(" ? Match(toks, k, "(", ")") : Match(toks, k, "{", "}");

		if(k == Npos || k + 1 >= toks.size()){
			return Npos;
		}

		if(toks[k + 1] == "{"){
			return k + 1;
		}

		if(toks[k + 1] != ","){
			return Npos;
		}

		k += 2;
	}

	return Npos;
}

auto idt::Body_brace(Tokens const &toks, std::size_t const from)->std::size_t{
	static std::vector<std::string> const  
		Qualifiers{ "const", "volatile", "override", "final", "mutable", "&" }
	;

	std::size_t k = from;

	while(k < toks.size() && k != Npos){
		std::string const &t = toks[k];

		if(t == "{"){
			return k;
		}
		else if( is_one_of(t, Qualifiers) ){
			++k;
		}
		else if(t == "noexcept" || t == "throw"){
			bool const args = k + 1 < toks.size() && toks[k + 1] == "(";
			std::size_t const close = args ? Match(toks, k + 1, "(", ")") : k;

			k = close == Npos ? Npos : close + 1;
		}
		else if(t == "->"){
			k = Skip_trailing_return(toks, k + 1);
		}
		else if(t == ":"){
			return Init_list_body(toks, k + 1);
		}
		else{
			return Npos;
		}
	}

	return Npos;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Take_census(std::vector<Line_info> const &infos)->Census{
	auto const  
		count_f
		= [&infos](Line_kind const kind)->std::size_t{
			return
				std::count_if(
					infos.cbegin(), infos.cend(),
					[kind](Line_info const &info)->bool{ return info.kind == kind; }
				)
			;
		}
	;

	return Census{ count_f(Line_kind::code), count_f(Line_kind::macro), Count_functions(infos) };
}

auto idt::Count_functions(std::vector<Line_info> const &infos)->std::size_t{
	Tokens const toks = Lex_all(infos);
	std::size_t count = 0, i = 0;

	while(i < toks.size()){
		std::size_t const  
			close
			= toks[i] == "(" && is_callee(toks, i) ? Match(toks, i, "(", ")") : Npos
		;

		std::size_t const body = close == Npos ? Npos : Body_brace(toks, close + 1);

		count += body == Npos ? 0 : 1;
		i = body == Npos ? i + 1 : body + 1;
	}

	return count;
}

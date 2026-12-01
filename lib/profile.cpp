#include "indentangle/profile.hpp"

#include <algorithm>
#include <cctype>
#include <optional>

namespace idt{
	enum class Carry{ none, block_comment, raw_string, string, line_comment };

	struct Scan_carry{
		Carry kind;
		std::string delim;
	};

	struct Line_scan{
		std::string code;
		bool has_code;
		bool closed;
		Scan_carry carry;
	};

	class Code_writer;
	class Line_scanner;

	static auto is_ident_char(char const c)->bool;
	static auto is_blank_char(char const c)->bool;
	static auto is_blank_line(std::string const &line)->bool;
	static auto is_directive(std::string const &line)->bool;
	static auto Directive_kind(std::string const &line)->Line_kind;
	static auto is_access_label(std::string const &code)->bool;
	static auto Ident_run_before(std::string const &line, std::size_t const pos)->std::string;

	static auto Literal_end(
		std::string const &line, std::size_t const from, char const quote
	)->std::size_t;

	static auto Raw_delimiter(
		std::string const &line, std::size_t const quote
	)->std::optional<std::string>;

	static auto Scan_line(std::string const &line, Scan_carry const &in)->Line_scan;
	static auto Leading_depth(std::string const &line)->std::size_t;

	static auto Kind_of(
		std::string const &line, Line_scan const &scan, Carry const incoming,
		std::optional<Line_kind> const directive
	)->Line_kind;

	static void Fill_transparent_depths(std::vector<Line_info> &infos);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

class idt::Code_writer{
public:
	void space(){ _pending = true; }

	void put(char const c){
		if( _pending && !_text.empty() && is_ident_char(_text.back()) && is_ident_char(c) ){
			_text.push_back(' ');
		}

		_text.push_back(c);
		_pending = false;
	}

	void verbatim(std::string const &s){
		_text += s;
		_pending = false;
	}

	auto text() const->std::string const &{ return _text; }

private:
	std::string _text;
	bool _pending = false;
};
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

class idt::Line_scanner{
public:
	Line_scanner(std::string const &line, Scan_carry const &carry) : _line(line), _carry(carry){}

	auto done() const->bool{ return _pos >= _line.size(); }

	void step(){
		switch(_carry.kind){
		case Carry::line_comment:
			_pos = _line.size();
			break;

		case Carry::block_comment:
			_step_block_comment();
			break;

		case Carry::raw_string:
			_step_raw_string();
			break;

		case Carry::string:
			_step_string();
			break;

		case Carry::none:
			_step_code();
			break;
		}
	}

	auto result() const->Line_scan{
		bool const continues = !_line.empty() && _line.back() == '\\';
		bool const lined = _carry.kind == Carry::string || _carry.kind == Carry::line_comment;

		return
			Line_scan{
				_writer.text(), _has_code, _closed,
				lined && !continues ? Scan_carry{ Carry::none, "" } : _carry
			}
		;
	}

private:
	std::string const &_line;
	Scan_carry _carry;
	Code_writer _writer = {};
	std::size_t _pos = 0;
	bool _has_code = false, _closed = false;

	void _close_carry(std::size_t const end){
		_pos = end;
		_carry = Scan_carry{ Carry::none, "" };
		_closed = true;
	}

	void _step_block_comment(){
		std::size_t const end = _line.find("*/", _pos);

		if(end == std::string::npos){
			_pos = _line.size();

			return;
		}

		_writer.space();
		_close_carry(end + 2);
	}

	void _step_raw_string(){
		std::string const close = ")" + _carry.delim + "\"";
		std::size_t const end = _line.find(close, _pos);
		std::size_t const stop = end == std::string::npos ? _line.size() : end + close.size();

		_writer.verbatim( _line.substr(_pos, stop - _pos) );

		if(end == std::string::npos){
			_pos = stop;
		}
		else{
			_close_carry(stop);
		}
	}

	void _step_string(){
		std::size_t const end = Literal_end(_line, _pos, '"');
		std::size_t const stop = end == std::string::npos ? _line.size() : end;

		_writer.verbatim( _line.substr(_pos, stop - _pos) );

		if(end == std::string::npos){
			_pos = stop;
		}
		else{
			_close_carry(stop);
		}
	}

	void _step_code(){
		char const c = _line[_pos];
		char const next = _pos + 1 < _line.size() ? _line[_pos + 1] : '\0';

		if( is_blank_char(c) ){
			_writer.space();
			++_pos;
		}
		else if(c == '/' && next == '/'){
			_writer.space();
			_carry = Scan_carry{ Carry::line_comment, "" };
			_pos = _line.size();
		}
		else if(c == '/' && next == '*'){
			_writer.space();
			_carry = Scan_carry{ Carry::block_comment, "" };
			_pos += 2;
		}
		else if(c == '"'){
			_open_quote();
		}
		else if(c == '\''){
			_open_char();
		}
		else{
			_has_code = true;
			_writer.put(c);
			++_pos;
		}
	}

	void _open_quote(){
		std::optional<std::string> const delim = Raw_delimiter(_line, _pos);

		_has_code = true;
		_writer.put('"');

		if(delim){
			_writer.verbatim(*delim + "(");
			_carry = Scan_carry{ Carry::raw_string, *delim };
			_pos += delim->size() + 2;
		}
		else{
			_carry = Scan_carry{ Carry::string, "" };
			++_pos;
		}
	}

	void _open_char(){
		std::string const run = Ident_run_before(_line, _pos);

		_has_code = true;
		_writer.put('\'');

		if(  !run.empty() && std::isdigit( static_cast<unsigned char>(run.front()) ) != 0  ){
			++_pos;

			return;
		}

		std::size_t const end = Literal_end(_line, _pos + 1, '\'');
		std::size_t const stop = end == std::string::npos ? _line.size() : end;

		_writer.verbatim( _line.substr(_pos + 1, stop - _pos - 1) );
		_pos = stop;
	}
};
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::is_ident_char(char const c)->bool{
	return std::isalnum( static_cast<unsigned char>(c) ) != 0 || c == '_';
}

auto idt::is_blank_char(char const c)->bool{
	return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v';
}

auto idt::is_blank_line(std::string const &line)->bool{
	return std::all_of(line.cbegin(), line.cend(), is_blank_char);
}

auto idt::is_directive(std::string const &line)->bool{
	auto const head = std::find_if_not(line.cbegin(), line.cend(), is_blank_char);

	return head != line.cend() && *head == '#';
}

auto idt::Directive_kind(std::string const &line)->Line_kind{
	std::size_t const found = line.find_first_not_of( " \t", line.find('#') + 1 );
	auto const word = line.cbegin() + std::min(found, line.size());
	auto const end = std::find_if_not(word, line.cend(), is_ident_char);

	return std::string(word, end) == "define" ? Line_kind::macro : Line_kind::preproc;
}

auto idt::is_access_label(std::string const &code)->bool{
	return code == "public:" || code == "protected:" || code == "private:";
}

auto idt::Ident_run_before(std::string const &line, std::size_t const pos)->std::string{
	auto const rbegin = std::make_reverse_iterator(line.cbegin() + pos);
	auto const rend = std::find_if_not(rbegin, line.crend(), is_ident_char);

	return std::string(rend.base(), line.cbegin() + pos);
}

auto idt::Literal_end(
	std::string const &line, std::size_t const from, char const quote
)->std::size_t{
	for(std::size_t i = from; i < line.size(); ++i){
		if(line[i] == '\\'){
			++i;
		}
		else if(line[i] == quote){
			return i + 1;
		}
	}

	return std::string::npos;
}

auto idt::Raw_delimiter(
	std::string const &line, std::size_t const quote
)->std::optional<std::string>{
	std::string const prefix = Ident_run_before(line, quote);

	if(prefix != "R" && prefix != "LR" && prefix != "uR" && prefix != "UR" && prefix != "u8R"){
		return std::nullopt;
	}

	std::size_t const open = line.find('(', quote + 1);

	if(open == std::string::npos || open - quote - 1 > 16){
		return std::nullopt;
	}

	std::string const delim = line.substr(quote + 1, open - quote - 1);

	bool const  
		valid
		= std::none_of(
			delim.cbegin(), delim.cend(),
			[](char const c)->bool{ return is_blank_char(c) || c == ')' || c == '\\' || c == '"'; }
		)
	;

	return valid ? std::optional<std::string>(delim) : std::nullopt;
}

auto idt::Scan_line(std::string const &line, Scan_carry const &in)->Line_scan{
	Line_scanner scanner(line, in);

	while(!scanner.done()){
		scanner.step();
	}

	return scanner.result();
}

auto idt::Leading_depth(std::string const &line)->std::size_t{
	std::size_t depth = 0, spaces = 0;

	for( auto it = line.cbegin(); it != line.cend() && (*it == '\t' || *it == ' '); ++it ){
		bool const tab = *it == '\t';

		depth += tab || spaces == 3 ? 1 : 0;
		spaces = tab || spaces == 3 ? 0 : spaces + 1;
	}

	return depth;
}

auto idt::Kind_of(
	std::string const &line, Line_scan const &scan, Carry const incoming,
	std::optional<Line_kind> const directive
)->Line_kind{
	bool const in_literal = incoming != Carry::none;

	if(directive){
		return *directive;
	}

	if( !in_literal && is_directive(line) ){
		return Directive_kind(line);
	}

	if(scan.has_code){
		return
			!in_literal && is_access_label(scan.code) ? Line_kind::access_label
			: Line_kind::code
		;
	}

	if(!in_literal){
		return is_blank_line(line) ? Line_kind::blank : Line_kind::comment;
	}

	return
		incoming == Carry::raw_string || incoming == Carry::string ? Line_kind::literal_body
		: Line_kind::comment
	;
}

void idt::Fill_transparent_depths(std::vector<Line_info> &infos){
	std::vector< std::optional<std::size_t> > before(infos.size());
	std::optional<std::size_t> last, next;

	for(std::size_t i = 0; i < infos.size(); ++i){
		before[i] = last;
		last = infos[i].kind == Line_kind::code ? std::optional<std::size_t>(infos[i].depth) : last;
	}

	for(std::size_t i = infos.size(); i-- > 0;){
		if(infos[i].kind == Line_kind::code){
			next = infos[i].depth;
		}
		else{
			infos[i].depth = before[i] && next ? std::min(*before[i], *next) : 0;
		}
	}
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::is_transparent(Line_kind const kind)->bool{ return kind != Line_kind::code; }

auto idt::Profile(Lines const &lines)->std::vector<Line_info>{
	std::vector<Line_info> infos;
	Scan_carry carry{ Carry::none, "" };
	std::optional<Line_kind> directive;
	std::size_t last_code_depth = 0, literal_depth = 0;

	infos.reserve(lines.size());

	for(std::string const &line : lines){
		bool const in_literal = carry.kind != Carry::none;
		Line_scan const scan = Scan_line(line, carry);
		Line_kind const kind = Kind_of(line, scan, carry.kind, directive);
		bool const is_code = kind == Line_kind::code;
		std::size_t const depth = !is_code ? 0 : in_literal ? literal_depth : Leading_depth(line);

		last_code_depth = is_code ? depth : last_code_depth;

		literal_depth
		= scan.carry.kind != Carry::none && (!in_literal || scan.closed) ? last_code_depth
		: literal_depth;

		bool const continued = !line.empty() && line.back() == '\\';
		bool const in_directive = kind == Line_kind::preproc || kind == Line_kind::macro;

		directive = in_directive && continued ? std::optional<Line_kind>(kind) : std::nullopt;
		carry = scan.carry;
		infos.push_back(Line_info{ kind, depth, is_code ? scan.code : std::string() });
	}

	Fill_transparent_depths(infos);

	return infos;
}

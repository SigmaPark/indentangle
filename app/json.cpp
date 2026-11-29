#include "json.hpp"

#include <cstdio>
#include <iostream>
#include <string>

#include "output.hpp"

namespace idt{
	class Json_writer;

	static auto Quoted(std::string const &s)->std::string;
	static auto Hex(std::uint64_t const v)->std::string;
	static auto Pair(std::string const &first, std::string const &second)->std::string;
	static void Write_summary(Json_writer &w, Report const &r);
	static void Write_spans(Json_writer &w, Block const &b);
	static void Write_base_block(Json_writer &w, Scored_block const &b);
	static void Write_block(Json_writer &w, File_result const &r, Entry const &e);

	static void Write_file(
		Json_writer &w, File_result const &r, std::vector<Entry> const &listing,
		std::size_t const file
	);

	static void Write_total(
		Json_writer &w, std::vector<File_result> const &results, Options const &opt
	);

	static void Write_head(Json_writer &w, Options const &opt);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

class idt::Json_writer{
public:
	explicit Json_writer(std::ostream &out) : _out(out){}

	auto object()->Json_writer &{ return _open("{", "}"); }
	auto array()->Json_writer &{ return _open("[", "]"); }

	auto close()->Json_writer &{
		Level const level = _levels.back();

		_levels.pop_back();

		if(!level.first){
			_newline();
		}

		_out << level.closing;

		return *this;
	}

	auto key(std::string const &k)->Json_writer &{
		_item();
		_out << Quoted(k) << ": ";
		_after_key = true;

		return *this;
	}

	auto raw(std::string const &v)->Json_writer &{
		_item();
		_out << v;

		return *this;
	}

	auto text(std::string const &v)->Json_writer &{ return raw( Quoted(v) ); }

private:
	struct Level{
		std::string closing;
		bool first;
	};

	std::ostream &_out;
	std::vector<Level> _levels = {};
	bool _after_key = false;

	auto _open(std::string const &opening, std::string const &closing)->Json_writer &{
		_item();
		_out << opening;
		_levels.push_back(Level{ closing, true });

		return *this;
	}

	void _item(){
		if(_after_key || _levels.empty()){
			_after_key = false;

			return;
		}

		_out << (_levels.back().first ? "" : ",");
		_levels.back().first = false;
		_newline();
	}

	void _newline(){ _out << "\n" << std::string(_levels.size() * 2, ' '); }
};
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Quoted(std::string const &s)->std::string{
	std::string out = "\"";

	for(char const c : s){
		unsigned char const u = static_cast<unsigned char>(c);
		char buf[8];

		std::snprintf(buf, sizeof buf, "\\u%04x", u);

		out
		+= c == '"' ? std::string("\\\"")
		: c == '\\' ? std::string("\\\\")
		: u < 0x20 ? std::string(buf)
		: std::string(1, c);
	}

	return out + "\"";
}

auto idt::Hex(std::uint64_t const v)->std::string{
	char buf[32];

	std::snprintf( buf, sizeof buf, "%016llx", static_cast<unsigned long long>(v) );

	return buf;
}

auto idt::Pair(std::string const &first, std::string const &second)->std::string{
	return "[" + first + ", " + second + "]";
}

void idt::Write_summary(Json_writer &w, Report const &r){
	w.key("code_lines").raw( std::to_string(r.census.code_lines) );
	w.key("cells").raw( std::to_string(r.cells) );
	w.key("blocks_count").raw( std::to_string(r.blocks.size()) );
	w.key("score").raw( Fixed2(r.score) );
	w.key("debt").raw( Fixed2(r.debt) );
	w.key("functions").raw( std::to_string(r.census.functions) );
	w.key("macro_lines").raw( std::to_string(r.census.macro_lines) );
}

void idt::Write_spans(Json_writer &w, Block const &b){
	w.key("spans").array();

	for(Line_span const &span : b.spans){
		w.raw(  Pair( std::to_string(span.first + 1), std::to_string(span.last + 1) )  );
	}

	w.close();
}

void idt::Write_base_block(Json_writer &w, Scored_block const &b){
	w.object();
	w.key("line").raw( std::to_string(b.block.spans.front().first + 1) );
	w.key("depth").raw( std::to_string(b.block.depth) );
	w.key("length").raw( std::to_string(b.block.length) );
	w.key("area").raw( std::to_string(b.area) );
	w.key("debt").raw( Fixed2(b.debt) );
	w.close();
}

void idt::Write_block(Json_writer &w, File_result const &r, Entry const &e){
	Scored_block const &b = r.now.blocks[e.block];
	bool const headed = b.block.header != No_line;

	w.object();
	w.key("line").raw( std::to_string(b.block.spans.front().first + 1) );
	w.key("depth").raw( std::to_string(b.block.depth) );
	w.key("length").raw( std::to_string(b.block.length) );
	w.key("cells").raw( std::to_string(b.cells) );
	Write_spans(w, b.block);
	w.key("area").raw( std::to_string(b.area) );
	w.key("score").raw( Fixed2(b.score) );
	w.key("debt").raw( Fixed2(b.debt) );
	w.key("state").raw(  e.touched ? Quoted( Change_word(e.touched->change) ) : "null"  );
	w.key("header").raw( headed ? std::to_string(b.block.header + 1) : "null" );
	w.key("scope").raw(b.block.scope.empty() ? "false" : "true");
	w.key("hash").text( Hex(b.block.hash) );
	w.key("base");

	if(e.touched && e.touched->base){
		Write_base_block(w, r.base->blocks[*e.touched->base]);
	}
	else{
		w.raw("null");
	}

	w.close();
}

void idt::Write_file(
	Json_writer &w, File_result const &r, std::vector<Entry> const &listing,
	std::size_t const file
){
	w.object();
	w.key("path").text(r.path);
	Write_summary(w, r.now);
	w.key("base");

	if(r.base && !r.fresh){
		w.object();
		Write_summary(w, *r.base);
		w.close();
	}
	else{
		w.raw("null");
	}

	w.key("blocks").array();

	for(Entry const &e : listing){
		if(e.file == file){
			Write_block(w, r, e);
		}
	}

	w.close();
	w.key("removed").array();

	for(std::size_t const i : r.delta.removed){
		Write_base_block(w, r.base->blocks[i]);
	}

	w.close();
	w.close();
}

void idt::Write_total(
	Json_writer &w, std::vector<File_result> const &results, Options const &opt
){
	Tally const tally = Tally_of(results);
	std::array<std::size_t, 4> const &n = tally.changes;

	w.key("total").object();
	w.key("files").raw( std::to_string(results.size()) );
	w.key("cells").raw( std::to_string(tally.now.cells) );
	w.key("score").raw(  Fixed2( Score_of(tally.now) )  );
	w.key("debt").raw( Fixed2(tally.now.debt) );
	w.key("base");

	if(opt.against){
		w.object();
		w.key("cells").raw( std::to_string(tally.base.cells) );
		w.key("score").raw(  Fixed2( Score_of(tally.base) )  );
		w.key("debt").raw( Fixed2(tally.base.debt) );
		w.close();
		w.key("touched").object();
		w.key("count").raw( std::to_string(n[0] + n[1] + n[2] + n[3]) );
		w.key("grown").raw( std::to_string(n[0]) );
		w.key("shrunk").raw( std::to_string(n[1]) );
		w.key("new").raw( std::to_string(n[2]) );
		w.key("same").raw( std::to_string(n[3]) );
		w.close();
	}
	else{
		w.raw("null");
		w.key("touched").raw("null");
	}

	w.close();
}

void idt::Write_head(Json_writer &w, Options const &opt){
	w.key("tool").text("indentangle");
	w.key("version").text("0.3.0");
	w.key("params").object();
	w.key("a0").raw( Shortest(opt.params.a0) );
	w.key("p").raw( Shortest(opt.params.p) );
	w.close();
	w.key("against").raw( opt.against ? Quoted(*opt.against) : "null" );
	w.key("range");

	if(opt.range){
		std::size_t const last = opt.range->last;
		std::string const end = last == No_line ? "null" : std::to_string(last + 1);

		w.raw(  Pair( std::to_string(opt.range->first + 1), end )  );
	}
	else{
		w.raw("null");
	}
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

void idt::Print_json(std::vector<File_result> const &results, Options const &opt){
	std::vector<Entry> listing = Ranked(results, opt);
	Json_writer w(std::cout);

	if(opt.top && *opt.top < listing.size()){
		listing.resize(*opt.top);
	}

	w.object();
	Write_head(w, opt);
	w.key("files").array();

	for(std::size_t f = 0; f < results.size(); ++f){
		Write_file(w, results[f], listing, f);
	}

	w.close();
	Write_total(w, results, opt);
	w.key("gate").object();
	w.key("enabled").raw("false");
	w.key("floor").raw("150");
	w.key("failed").array().close();
	w.close();
	w.close();
	std::cout << "\n";
}

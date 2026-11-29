#include "output.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>

namespace idt{
	struct Entry{
		std::size_t file;
		std::size_t block;
	};

	static auto Listing(
		std::vector<File_result> const &results, Options const &opt
	)->std::vector<Entry>;

	static auto Shape(Scored_block const &b)->std::string;
	static void Print_block(File_result const &r, Scored_block const &b, Options const &opt);
	static void Print_file(File_result const &r);
	static void Print_total(std::vector<File_result> const &results, Options const &opt);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Listing(
	std::vector<File_result> const &results, Options const &opt
)->std::vector<Entry>{
	std::vector<Entry> entries;

	for(std::size_t f = 0; f < results.size(); ++f){
		for(std::size_t b = 0; b < results[f].now.blocks.size(); ++b){
			if(results[f].now.blocks[b].cells != 0){
				entries.push_back(Entry{ f, b });
			}
		}
	}

	auto const  
		block_f
		= [&results](Entry const &e)->Scored_block const &{
			return results[e.file].now.blocks[e.block];
		}
	;

	std::stable_sort(
		entries.begin(), entries.end(),
		[&block_f, &results](Entry const &x, Entry const &y)->bool{
			double const dx = block_f(x).debt, dy = block_f(y).debt;
			std::string const &px = results[x.file].path, &py = results[y.file].path;

			return dx != dy ? dx > dy : px != py ? px < py : x.block < y.block;
		}
	);

	if(opt.top && *opt.top < entries.size()){
		entries.resize(*opt.top);
	}

	return entries;
}

auto idt::Shape(Scored_block const &b)->std::string{
	std::size_t const parts = b.block.spans.size();

	return
		std::to_string(b.block.depth) + "x" + std::to_string(b.block.length)
		+ ( parts > 1 ? "(" + std::to_string(parts) + ")" : std::string() )
	;
}

void idt::Print_block(File_result const &r, Scored_block const &b, Options const &opt){
	std::cout
	<< r.path << ":" << b.block.spans.front().first + 1 << ":1: [indentangle] " << Shape(b)
	<< " a=" << b.area << " s=" << Fixed2(b.score) << " debt=" << Fixed2(b.debt);

	if(opt.range){
		std::cout << " cells=" << b.cells;
	}

	std::cout << "\n";
}

void idt::Print_file(File_result const &r){
	std::cout
	<< "[indentangle] " << r.path << " score " << Fixed2(r.now.score)
	<< " debt " << Fixed2(r.now.debt) << " cells " << r.now.cells
	<< " blocks " << r.now.blocks.size() << " lines " << r.now.census.code_lines
	<< " functions " << r.now.census.functions << " macro " << r.now.census.macro_lines << "\n";
}

void idt::Print_total(std::vector<File_result> const &results, Options const &opt){
	double debt = 0.0;
	std::size_t cells = 0;

	for(File_result const &r : results){
		debt += r.now.debt;
		cells += r.now.cells;
	}

	double const score = cells == 0 ? 100.0 : 100.0 - debt / static_cast<double>(cells);

	std::cout
	<< "[indentangle] " << results.size() << " file(s), score " << Fixed2(score)
	<< " debt " << Fixed2(debt) << " cells " << cells
	<< ", a0=" << Shortest(opt.params.a0) << " p=" << Shortest(opt.params.p) << "\n";
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Fixed2(double const x)->std::string{
	char buf[64];

	std::snprintf(buf, sizeof buf, "%.2f", x);

	std::string const s = buf;

	return s == "-0.00" ? "0.00" : s;
}

auto idt::Shortest(double const x)->std::string{
	char buf[64];

	std::snprintf(buf, sizeof buf, "%g", x);

	return buf;
}

void idt::Print_quickfix(std::vector<File_result> const &results, Options const &opt){
	for( Entry const &e : Listing(results, opt) ){
		Print_block(results[e.file], results[e.file].now.blocks[e.block], opt);
	}

	for(File_result const &r : results){
		Print_file(r);
	}

	Print_total(results, opt);
}

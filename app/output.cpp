#include "output.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <iterator>

namespace idt{
	static auto Shape(Scored_block const &b)->std::string;
	static auto Summary_values(Report const &r)->std::vector<std::string>;
	static void Print_block(File_result const &r, Entry const &e, Options const &opt);
	static void Print_file(File_result const &r);
	static void Print_total(std::vector<File_result> const &results, Options const &opt);
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Score_of(Totals const &t)->double{
	return t.cells == 0 ? 100.0 : 100.0 - t.debt / static_cast<double>(t.cells);
}

auto idt::Shape(Scored_block const &b)->std::string{
	std::size_t const parts = b.block.spans.size();

	return
		std::to_string(b.block.depth) + "x" + std::to_string(b.block.length)
		+ ( parts > 1 ? "(" + std::to_string(parts) + ")" : std::string() )
	;
}

auto idt::Change_word(Change const change)->std::string{
	switch(change){
	case Change::grown:
		return "grown";

	case Change::shrunk:
		return "shrunk";

	case Change::added:
		return "new";

	case Change::same:
		return "same";
	}

	return "";
}

auto idt::Summary_values(Report const &r)->std::vector<std::string>{
	return
		{
			Fixed2(r.score), Fixed2(r.debt), std::to_string(r.cells),
			std::to_string(r.blocks.size()), std::to_string(r.census.code_lines),
			std::to_string(r.census.functions), std::to_string(r.census.macro_lines)
		}
	;
}

void idt::Print_block(File_result const &r, Entry const &e, Options const &opt){
	Scored_block const &b = r.now.blocks[e.block];

	std::cout
	<< r.path << ":" << b.block.spans.front().first + 1 << ":1: [indentangle] "
	<< ( e.touched ? Change_word(e.touched->change) + " " : std::string() ) << Shape(b)
	<< " a=" << b.area << " s=" << Fixed2(b.score) << " debt=" << Fixed2(b.debt);

	if(opt.range){
		std::cout << " cells=" << b.cells;
	}

	if(e.touched && e.touched->base){
		Scored_block const &was = r.base->blocks[*e.touched->base];

		std::cout << " was " << Shape(was) << " a=" << was.area << " debt=" << Fixed2(was.debt);
	}

	std::cout << "\n";
}

void idt::Print_file(File_result const &r){
	static char const * const  
		Names[]
		= { "score", "debt", "cells", "blocks", "lines", "functions", "macro" }
	;

	std::vector<std::string> const now = Summary_values(r.now);
	std::vector<std::string> const base = r.base ? Summary_values(*r.base) : now;

	std::cout << "[indentangle] " << r.path;

	for(std::size_t i = 0; i < now.size(); ++i){
		std::string const from = r.base ? base[i] + " -> " : std::string();

		std::cout << " " << Names[i] << " " << from << now[i];
	}

	std::cout << "\n";
}

void idt::Print_total(std::vector<File_result> const &results, Options const &opt){
	Tally const tally = Tally_of(results);
	std::array<std::size_t, 4> const &counts = tally.changes;

	auto const  
		pair_f
		= [&opt](std::string const &b, std::string const &n)->std::string{
			return opt.against ? b + " -> " + n : n;
		}
	;

	std::cout
	<< "[indentangle] " << results.size() << " file(s), score "
	<< pair_f(  Fixed2( Score_of(tally.base) ), Fixed2( Score_of(tally.now) )  )
	<< " debt " << pair_f( Fixed2(tally.base.debt), Fixed2(tally.now.debt) )
	<< " cells " << pair_f( std::to_string(tally.base.cells), std::to_string(tally.now.cells) );

	if(opt.against){
		std::cout
		<< ", touched " << counts[0] + counts[1] + counts[2] + counts[3] << " block(s): "
		<< counts[0] << " grown, " << counts[1] << " shrunk, " << counts[2] << " new, "
		<< counts[3] << " same";
	}

	std::cout << ", a0=" << Shortest(opt.params.a0) << " p=" << Shortest(opt.params.p) << "\n";
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Tally_of(std::vector<File_result> const &results)->Tally{
	Tally tally{  Totals{ 0, 0.0 }, Totals{ 0, 0.0 }, { 0, 0, 0, 0 }  };

	for(File_result const &r : results){
		tally.now = Totals{ tally.now.cells + r.now.cells, tally.now.debt + r.now.debt };

		tally.base
		= r.base ? Totals{ tally.base.cells + r.base->cells, tally.base.debt + r.base->debt }
		: tally.base;

		for( Entry const &e : Touched_entries(r, 0) ){
			++tally.changes[static_cast<std::size_t>(e.touched->change)];
		}
	}

	return tally;
}

auto idt::Touched_entries(File_result const &r, std::size_t const file)->std::vector<Entry>{
	std::vector<Entry> entries;

	for(Touched const &t : r.delta.touched){
		if(r.now.blocks[t.now].block.scope.empty()){
			entries.push_back(Entry{ file, t.now, &t });
		}
	}

	return entries;
}

auto idt::Ranked(
	std::vector<File_result> const &results, Options const &opt
)->std::vector<Entry>{
	std::vector<Entry> entries;

	for(std::size_t f = 0; f < results.size(); ++f){
		std::vector<Entry> const touched = Touched_entries(results[f], f);

		for(std::size_t b = 0; !opt.against && b < results[f].now.blocks.size(); ++b){
			if(results[f].now.blocks[b].cells != 0){
				entries.push_back(Entry{ f, b, nullptr });
			}
		}

		entries.insert(entries.end(), touched.cbegin(), touched.cend());
	}

	std::stable_sort(
		entries.begin(), entries.end(),
		[&results](Entry const &x, Entry const &y)->bool{
			double const dx = results[x.file].now.blocks[x.block].debt;
			double const dy = results[y.file].now.blocks[y.block].debt;
			std::string const &px = results[x.file].path, &py = results[y.file].path;

			return dx != dy ? dx > dy : px != py ? px < py : x.block < y.block;
		}
	);

	return entries;
}

auto idt::Listing(
	std::vector<File_result> const &results, Options const &opt
)->std::vector<Entry>{
	std::vector<Entry> const ranked = Ranked(results, opt);
	std::vector<Entry> entries;

	std::copy_if(
		ranked.cbegin(), ranked.cend(), std::back_inserter(entries),
		[](Entry const &e)->bool{ return !e.touched || e.touched->change != Change::same; }
	);

	if(opt.top && *opt.top < entries.size()){
		entries.resize(*opt.top);
	}

	return entries;
}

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
		Print_block(results[e.file], e, opt);
	}

	for(File_result const &r : results){
		Print_file(r);
	}

	Print_total(results, opt);
}

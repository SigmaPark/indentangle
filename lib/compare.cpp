#include "indentangle/compare.hpp"

#include <cstdint>
#include <deque>
#include <map>
#include <utility>

namespace idt{
	using Identity = std::pair<std::size_t, std::uint64_t>;
	using Anchor_map = std::map< std::uint64_t, std::vector<std::size_t> >;

	struct Matching{
		std::vector<bool> kept;
		std::vector<std::size_t> unmatched_base;
	};

	static auto Identity_of(Scored_block const &b)->Identity;
	static auto Match_identities(Report const &base, Report const &now)->Matching;
	static auto Ordinals(Report const &report)->std::vector<std::size_t>;
	static auto By_anchor(Report const &report)->Anchor_map;
	static auto Change_of(Scored_block const &base, Scored_block const &now)->Change;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Identity_of(Scored_block const &b)->Identity{
	return Identity{ b.block.depth, b.block.hash };
}

auto idt::Match_identities(Report const &base, Report const &now)->Matching{
	std::map< Identity, std::deque<std::size_t> > pool;
	std::vector<bool> consumed(base.blocks.size(), false);
	Matching m{ std::vector<bool>(now.blocks.size(), false), {} };

	for(std::size_t i = 0; i < base.blocks.size(); ++i){
		pool[ Identity_of(base.blocks[i]) ].push_back(i);
	}

	for(std::size_t j = 0; j < now.blocks.size(); ++j){
		std::deque<std::size_t> &left = pool[ Identity_of(now.blocks[j]) ];

		if(!left.empty()){
			m.kept[j] = true;
			consumed[left.front()] = true;
			left.pop_front();
		}
	}

	for(std::size_t i = 0; i < base.blocks.size(); ++i){
		if(!consumed[i]){
			m.unmatched_base.push_back(i);
		}
	}

	return m;
}

auto idt::Ordinals(Report const &report)->std::vector<std::size_t>{
	std::map<std::uint64_t, std::size_t> seen;
	std::vector<std::size_t> ordinals;

	for(Scored_block const &b : report.blocks){
		ordinals.push_back(seen[b.block.anchor]++);
	}

	return ordinals;
}

auto idt::By_anchor(Report const &report)->Anchor_map{
	Anchor_map found;

	for(std::size_t i = 0; i < report.blocks.size(); ++i){
		std::uint64_t const anchor = report.blocks[i].block.anchor;

		found[anchor].push_back(i);
	}

	return found;
}

auto idt::Change_of(Scored_block const &base, Scored_block const &now)->Change{
	return
		now.area > base.area ? Change::grown
		: now.area < base.area ? Change::shrunk
		: Change::same
	;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Compare(Report const &base, Report const &now)->Delta{
	Matching const matching = Match_identities(base, now);
	std::vector<std::size_t> const ordinals = Ordinals(now);
	Anchor_map const anchors = By_anchor(base);
	Delta delta{ {}, matching.unmatched_base };

	for(std::size_t j = 0; j < now.blocks.size(); ++j){
		if(matching.kept[j]){
			continue;
		}

		auto const found = anchors.find(now.blocks[j].block.anchor);
		bool const paired = found != anchors.end() && ordinals[j] < found->second.size();

		std::optional<std::size_t> const  
			pair
			= paired ? std::optional<std::size_t>( found->second.at(ordinals[j]) ) : std::nullopt
		;

		Change const change = pair ? Change_of(base.blocks[*pair], now.blocks[j]) : Change::added;

		delta.touched.push_back(Touched{ j, change, pair });
	}

	return delta;
}

#include "indentangle/block.hpp"

#include <algorithm>

namespace idt{
	struct Open_block{
		std::size_t first;
		std::size_t ordinal;
		std::size_t header;
	};
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Blocks(std::vector<Line_info> const &infos)->std::vector<Block>{
	std::vector<Open_block> stack;
	std::vector<Block> blocks;
	std::size_t ordinal = 0, previous = No_line;

	auto const  
		close_f
		= [&stack, &blocks](std::size_t const last, std::size_t const last_ordinal){
			Open_block const top = stack.back();

			stack.pop_back();

			Block block{ stack.size() + 1, last_ordinal - top.ordinal + 1, {}, top.header };

			block.spans.push_back(Line_span{ top.first, last });
			blocks.push_back(block);
		}
	;

	for(std::size_t i = 0; i < infos.size(); ++i){
		if(infos[i].kind != Line_kind::code){
			continue;
		}

		while(stack.size() > infos[i].depth){
			close_f(previous, ordinal - 1);
		}

		while(stack.size() < infos[i].depth){
			stack.push_back(Open_block{ i, ordinal, previous });
		}

		previous = i;
		++ordinal;
	}

	while(!stack.empty()){
		close_f(previous, ordinal - 1);
	}

	std::sort(
		blocks.begin(), blocks.end(),
		[](Block const &x, Block const &y)->bool{
			return
				x.spans.front().first != y.spans.front().first
				? x.spans.front().first < y.spans.front().first
				: x.depth < y.depth
			;
		}
	);

	return blocks;
}

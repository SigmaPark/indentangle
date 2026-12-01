#include "indentangle/block.hpp"

#include "hash.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <utility>

namespace idt{
	struct Open_block{
		std::size_t first;
		std::size_t ordinal;
		std::size_t header;
		std::uint64_t anchor;
		std::string scope;
	};

	static auto is_name_char(char const c)->bool;
	static auto Scope_name(std::string const &code)->std::optional<std::string>;

	static auto Anchor_of(
		std::vector<Line_info> const &infos, std::vector<Open_block> const &stack,
		std::size_t const header
	)->std::uint64_t;

	static auto Content_hash(
		std::vector<Line_info> const &infos, std::size_t const depth, Line_span const span
	)->std::uint64_t;

	static auto Scope_of(
		std::vector<Line_info> const &infos, std::vector<Open_block> const &stack,
		std::size_t const header
	)->std::string;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::is_name_char(char const c)->bool{
	return std::isalnum( static_cast<unsigned char>(c) ) != 0 || c == '_' || c == ':' || c == ' ';
}

auto idt::Scope_name(std::string const &code)->std::optional<std::string>{
	if(code.empty() || code.back() != '{'){
		return std::nullopt;
	}

	std::string const whole = code.substr(0, code.size() - 1);
	std::string const body = whole.rfind("inline ", 0) == 0 ? whole.substr(7) : whole;

	if(body == "extern\"C\"" || body == "extern\"C++\""){
		return "e:" + body.substr(7, body.size() - 8);
	}

	if(body == "namespace"){
		return std::string("n:");
	}

	bool const  
		named
		= body.rfind("namespace ", 0) == 0
		&& std::all_of(body.cbegin() + 10, body.cend(), is_name_char)
	;

	return named ? std::optional<std::string>( "n:" + body.substr(10) ) : std::nullopt;
}

auto idt::Anchor_of(
	std::vector<Line_info> const &infos, std::vector<Open_block> const &stack,
	std::size_t const header
)->std::uint64_t{
	std::uint64_t const outer = stack.empty() ? 0 : stack.back().anchor;
	std::string const head = header == No_line ? std::string() : infos[header].code;

	return Fnv1a().add(outer).add(stack.size() + 1).add(head).value();
}

auto idt::Content_hash(
	std::vector<Line_info> const &infos, std::size_t const depth, Line_span const span
)->std::uint64_t{
	Fnv1a h;

	h.add(depth);

	for(std::size_t i = span.first; i <= span.last; ++i){
		if(infos[i].kind == Line_kind::code){
			h.add(infos[i].code);
		}
	}

	return h.value();
}

auto idt::Scope_of(
	std::vector<Line_info> const &infos, std::vector<Open_block> const &stack,
	std::size_t const header
)->std::string{
	if(header == No_line || infos[header].depth != stack.size()){
		return std::string();
	}

	std::optional<std::string> const name = Scope_name(infos[header].code);

	if(!name){
		return std::string();
	}

	if(stack.empty()){
		return *name;
	}

	std::string const &outer = stack.back().scope;

	return
		outer.empty() ? "#" + std::to_string(stack.back().first) + "/" + *name
		: outer + "/" + *name
	;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Blocks(std::vector<Line_info> const &infos)->std::vector<Block>{
	std::vector<Open_block> stack;
	std::vector<Block> blocks;
	std::size_t ordinal = 0, previous = No_line;

	auto const  
		close_f
		= [&infos, &stack, &blocks](std::size_t const last, std::size_t const last_ordinal){
			Open_block const top = stack.back();
			std::size_t const depth = stack.size();
			Line_span const span{ top.first, last };

			stack.pop_back();

			blocks.push_back(
				Block{
					depth, last_ordinal - top.ordinal + 1, { span }, top.header,
					Content_hash(infos, depth, span), top.anchor, top.scope
				}
			);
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
			std::uint64_t const anchor = Anchor_of(infos, stack, previous);
			std::string const scope = Scope_of(infos, stack, previous);

			stack.push_back(Open_block{ i, ordinal, previous, anchor, scope });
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

auto idt::Aggregate(std::vector<Block> const &blocks)->std::vector<Block>{
	std::vector<Block> merged;
	std::map< std::pair<std::size_t, std::string>, std::size_t > slot;

	for(Block const &block : blocks){
		auto const found = slot.find({ block.depth, block.scope });

		if(block.scope.empty() || found == slot.end()){
			slot.emplace( std::make_pair(block.depth, block.scope), merged.size() );
			merged.push_back(block);

			continue;
		}

		Block &into = merged[found->second];

		into.length += block.length;
		into.spans.insert(into.spans.end(), block.spans.cbegin(), block.spans.cend());
		into.hash = Fnv1a().add(into.hash).add(block.hash).value();
	}

	return merged;
}

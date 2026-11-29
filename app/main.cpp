#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "cli.hpp"
#include "output.hpp"
#include "sources.hpp"

auto main(int const argc, char const * const *argv)->int{
	std::optional<idt::Options> const opt = idt::Parse_args({ argv + 1, argv + argc });

	if(!opt){
		idt::Print_usage();

		return 2;
	}

	if( !idt::is_valid_combination(*opt) ){
		return 2;
	}

	std::optional< std::vector<std::string> > const  
		files = idt::Expand_targets(opt->targets, opt->recur)
	;

	if(!files){
		return 2;
	}

	std::vector<idt::File_result> results;
	bool unreadable = false;

	for(std::string const &path : *files){
		std::optional<idt::Lines> const lines = idt::Read_lines(path);

		if(!lines){
			std::cerr << "error: cannot read: " << path << "\n";
			unreadable = true;

			continue;
		}

		idt::Line_span const range = opt->range.value_or(idt::Whole_file());
		idt::Report const now = idt::Measure(*lines, range, opt->params);

		results.push_back(idt::File_result{ path, now });
	}

	idt::Print_quickfix(results, *opt);

	return unreadable ? 2 : 0;
}

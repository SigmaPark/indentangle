#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "cli.hpp"
#include "json.hpp"
#include "output.hpp"
#include "run.hpp"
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

	if(opt->gate){
		std::cerr << "note: --gate is accepted but not enforced yet\n";
	}

	idt::Run const run = idt::Measure_files(*files, *opt);

	opt->json ? idt::Print_json(run.results, *opt) : idt::Print_quickfix(run.results, *opt);

	return run.failed ? 2 : 0;
}

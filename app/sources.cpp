#include "sources.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

namespace idt{
	static auto is_target_source(fs::path const &p)->bool;
	static auto Collect_sources(fs::path const &dir, bool const recur)->std::vector<std::string>;
	static auto Combination_error(Options const &opt)->std::string;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::is_target_source(fs::path const &p)->bool{
	if( std::error_code ec; !fs::is_regular_file(p, ec) ){
		return false;
	}

	std::string ext = p.extension().string();

	std::transform(
		ext.cbegin(), ext.cend(), ext.begin(),
		[](char const c)->char{
			return static_cast<char>(  std::tolower( static_cast<unsigned char>(c) )  );
		}
	);

	return ext == ".cpp" || ext == ".hpp" || ext == ".cu" || ext == ".cuh" || ext == ".h";
}

auto idt::Collect_sources(fs::path const &dir, bool const recur)->std::vector<std::string>{
	auto const  
		gather_f
		= [](auto it)->std::vector<std::string>{
			std::vector<std::string> out;

			for( decltype(it) const end; it != end; ++it ){
				if( is_target_source(it->path()) ){
					out.push_back(it->path().generic_string());
				}
			}

			std::sort(out.begin(), out.end());

			return out;
		}
	;

	std::error_code ec;

	return
		recur ? gather_f( fs::recursive_directory_iterator(dir, ec) )
		: gather_f( fs::directory_iterator(dir, ec) )
	;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Read_lines(std::string const &path)->std::optional<Lines>{
	std::ifstream in(path, std::ios::binary);

	if(!in){
		return std::nullopt;
	}

	Lines lines;

	for( std::string line; std::getline(in, line); lines.push_back(line) ){
		if(!line.empty() && line.back() == '\r'){
			line.pop_back();
		}
	}

	if( !lines.empty() && lines.front().rfind("\xEF\xBB\xBF", 0) == 0 ){
		lines.front().erase(0, 3);
	}

	return lines;
}

auto idt::Combination_error(Options const &opt)->std::string{
	std::error_code ec;

	auto const  
		absolute_f
		= [](std::string const &t)->bool{ return fs::path(t).is_absolute(); }
	;

	if( opt.against && !fs::is_directory(*opt.against, ec) ){
		return "--against requires a directory: " + *opt.against;
	}

	if( opt.against && std::any_of(opt.targets.cbegin(), opt.targets.cend(), absolute_f) ){
		return "--against requires relative target paths";
	}

	if(opt.gate && !opt.against){
		return "--gate requires --against";
	}

	if(!opt.range){
		return std::string();
	}

	return
		opt.recur ? "-b cannot be combined with -r"
		: opt.against ? "-b cannot be combined with --against"
		: opt.targets.size() != 1 ? "-b requires exactly one file"
		: fs::is_directory(opt.targets.front(), ec) ? "-b requires a file, not a directory"
		: ""
	;
}

auto idt::is_valid_combination(Options const &opt)->bool{
	std::string const error = Combination_error(opt);

	if(!error.empty()){
		std::cerr << "error: " << error << "\n";
	}

	return error.empty();
}

auto idt::Expand_targets(
	std::vector<std::string> const &targets, bool const recur
)->std::optional< std::vector<std::string> >{
	std::vector<std::string> files;
	bool any_directory = false;

	for(std::string const &target : targets){
		std::error_code ec;

		if( fs::is_regular_file(target, ec) ){
			files.push_back(target);
		}
		else if( fs::is_directory(target, ec) ){
			std::vector<std::string> const found = Collect_sources(target, recur);

			files.insert(files.end(), found.cbegin(), found.cend());
			any_directory = true;
		}
		else{
			std::cerr << "error: no such file or directory: " << target << "\n";

			return std::nullopt;
		}
	}

	if(recur && !any_directory){
		std::cerr << "error: -r requires a directory\n";

		return std::nullopt;
	}

	return files;
}

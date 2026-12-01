#include "run.hpp"

#include <filesystem>
#include <iostream>
#include <system_error>

#include "sources.hpp"

namespace fs = std::filesystem;

namespace idt{
	static auto Measure_path(
		std::string const &path, Line_span const range, Params const &params
	)->std::optional<Report>;

	static auto Measure_one(
		std::string const &path, Options const &opt
	)->std::optional<File_result>;
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Measure_path(
	std::string const &path, Line_span const range, Params const &params
)->std::optional<Report>{
	std::optional<Lines> const lines = Read_lines(path);

	if(!lines){
		std::cerr << "error: cannot read: " << path << "\n";

		return std::nullopt;
	}

	return Measure(*lines, range, params);
}

auto idt::Measure_one(
	std::string const &path, Options const &opt
)->std::optional<File_result>{
	Line_span const range = opt.range.value_or(Whole_file());
	std::optional<Report> const now = Measure_path(path, range, opt.params);

	if(!now){
		return std::nullopt;
	}

	if(!opt.against){
		return File_result{ path, *now, std::nullopt, {}, false };
	}

	std::string const base_path = ( fs::path(*opt.against) / path ).generic_string();
	std::error_code ec;
	bool const fresh = !fs::exists(base_path, ec);

	std::optional<Report> const  
		base
		= fresh ? Measure(Lines{}, Whole_file(), opt.params)
		: Measure_path(base_path, Whole_file(), opt.params)
	;

	if(!base){
		return std::nullopt;
	}

	return File_result{ path, *now, base, Compare(*base, *now), fresh };
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

auto idt::Measure_files(std::vector<std::string> const &files, Options const &opt)->Run{
	Run run{ {}, false };

	for(std::string const &path : files){
		std::optional<File_result> const r = Measure_one(path, opt);

		if(r){
			run.results.push_back(*r);
		}

		run.failed = run.failed || !r;
	}

	return run;
}

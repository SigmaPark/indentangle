cmake_minimum_required(VERSION 3.16)

project(indentangle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

foreach(cfg ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${cfg} CFG)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG} ${CMAKE_BINARY_DIR})
endforeach()

function(indentangle_strict_warnings target)
	if(MSVC)
		target_compile_options(${target} PRIVATE /utf-8 /W4 /WX)
	else()
		target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
	endif()
endfunction()

add_subdirectory(lib)
add_subdirectory(app)

option(BUILD_INDENTANGLE_TEST_PROJ "Build Indentangle's How2use-based test suite" OFF)

if(BUILD_INDENTANGLE_TEST_PROJ)
	enable_testing()
	add_subdirectory(test)
endif()

include(FetchContent)

FetchContent_Declare(
	How2use
	GIT_REPOSITORY https://github.com/SigmaPark/How2use.git
	GIT_TAG v2.4.0
)

set(BUILD_HOW2USE_TEST_PROJ OFF CACHE BOOL "Disable How2use's own guide build" FORCE)
FetchContent_MakeAvailable(How2use)

file(
	GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
)

add_executable(indentangle_test ${TEST_SOURCES})

target_include_directories(indentangle_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(indentangle_test PRIVATE indentangle_lib How2use_lib)

if(MSVC)
	target_compile_options(indentangle_test PRIVATE /utf-8 /W4)
else()
	target_compile_options(indentangle_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME unit COMMAND indentangle_test)

find_package(Python3 COMPONENTS Interpreter QUIET)

file(
	GLOB FIXTURES CONFIGURE_DEPENDS LIST_DIRECTORIES true
	RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures
	${CMAKE_CURRENT_SOURCE_DIR}/fixtures/*
)

foreach(case IN LISTS FIXTURES)
	if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${case})
		add_test(
			NAME fixture.${case}
			COMMAND
				${CMAKE_COMMAND}
				-DBIN=$<TARGET_FILE:indentangle>
				-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${case}
				-DDST=${CMAKE_CURRENT_BINARY_DIR}/fixtures/${case}
				-DPYTHON=${Python3_EXECUTABLE}
				-P ${CMAKE_CURRENT_SOURCE_DIR}/run_fixture.cmake
		)
	endif()
endforeach()

add_test(
	NAME self
	COMMAND
		${CMAKE_COMMAND}
		-DBIN=$<TARGET_FILE:indentangle>
		-DROOT=${PROJECT_SOURCE_DIR}
		-P ${CMAKE_CURRENT_SOURCE_DIR}/self_check.cmake
)

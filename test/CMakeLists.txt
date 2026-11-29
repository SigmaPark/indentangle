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

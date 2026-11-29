file(REMOVE_RECURSE "${DST}")
file(MAKE_DIRECTORY "${DST}")
file(GLOB_RECURSE inputs RELATIVE "${SRC}" "${SRC}/*.in")

foreach(rel IN LISTS inputs)
	string(REGEX REPLACE "\\.in$" "" out "${rel}")
	configure_file("${SRC}/${rel}" "${DST}/${out}" COPYONLY)
endforeach()

set(args "")

if(EXISTS "${SRC}/args.txt")
	file(STRINGS "${SRC}/args.txt" args)
endif()

execute_process(
	COMMAND "${BIN}" ${args}
	WORKING_DIRECTORY "${DST}"
	OUTPUT_VARIABLE out
	ERROR_VARIABLE err
	RESULT_VARIABLE code
)

file(WRITE "${DST}/actual.txt" "${out}")
file(WRITE "${DST}/actual_stderr.txt" "${err}")

if(DEFINED ENV{INDENTANGLE_UPDATE_GOLDEN})
	file(WRITE "${SRC}/expected.txt" "${out}")
	file(WRITE "${SRC}/expected_stderr.txt" "${err}")
	file(WRITE "${SRC}/expected_exit.txt" "${code}\n")
endif()

file(STRINGS "${SRC}/expected_exit.txt" want_code)

if(NOT code EQUAL want_code)
	message(FATAL_ERROR "exit code ${code}, expected ${want_code}\n${err}")
endif()

foreach(name "" "_stderr")
	execute_process(
		COMMAND "${CMAKE_COMMAND}" -E compare_files
		"${SRC}/expected${name}.txt" "${DST}/actual${name}.txt"
		RESULT_VARIABLE differs
	)

	if(NOT differs EQUAL 0)
		message(FATAL_ERROR "${DST}/actual${name}.txt differs from expected${name}.txt")
	endif()
endforeach()

list(FIND args "--json" json_at)

if(PYTHON AND NOT json_at EQUAL -1)
	execute_process(
		COMMAND "${PYTHON}" -m json.tool "${DST}/actual.txt"
		OUTPUT_QUIET
		RESULT_VARIABLE invalid
	)

	if(NOT invalid EQUAL 0)
		message(FATAL_ERROR "--json output is not valid JSON")
	endif()
endif()

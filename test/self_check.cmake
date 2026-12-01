foreach(round first second)
	execute_process(
		COMMAND "${BIN}" app lib include test -r --top all
		WORKING_DIRECTORY "${ROOT}"
		OUTPUT_VARIABLE ${round}
		RESULT_VARIABLE code
	)

	if(NOT code EQUAL 0)
		message(FATAL_ERROR "measuring the own sources failed with ${code}")
	endif()
endforeach()

if(NOT first STREQUAL second)
	message(FATAL_ERROR "two runs over the own sources differ")
endif()

string(FIND "${first}" " s=-" negative)

if(NOT negative EQUAL -1)
	message(FATAL_ERROR "a block of the own sources scores below zero")
endif()

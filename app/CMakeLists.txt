file(
	GLOB APP_SOURCES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
)

add_executable(indentangle ${APP_SOURCES})

target_link_libraries(indentangle PRIVATE indentangle_lib)

indentangle_strict_warnings(indentangle)

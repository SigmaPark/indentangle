file(
	GLOB LIB_SOURCES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
	${PROJECT_SOURCE_DIR}/include/indentangle/*.hpp
)

add_library(indentangle_lib STATIC ${LIB_SOURCES})

target_include_directories(indentangle_lib PUBLIC ${PROJECT_SOURCE_DIR}/include)

indentangle_strict_warnings(indentangle_lib)

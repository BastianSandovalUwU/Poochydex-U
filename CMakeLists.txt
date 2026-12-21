cmake_minimum_required(VERSION 3.13)

project(poochydex_u LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME})
wut_create_rpx(${PROJECT_NAME})
wut_create_wuhb(${PROJECT_NAME}
	NAME      "Poochydex U"
	SHORTNAME "Poochydex U"
)
dkp_target_generate_symbol_list(${PROJECT_NAME})

set_target_properties(${PROJECT_NAME} PROPERTIES
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
)

target_compile_options(${PROJECT_NAME} PRIVATE
	-Wall
	$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL    REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(JANSSON REQUIRED IMPORTED_TARGET jansson)
# libcurl.pc does not declare brotli, but the library was built with it.
pkg_check_modules(BROTLI  REQUIRED IMPORTED_TARGET libbrotlidec)

# Generates cacert_pem.h with the root certificates embedded in the executable.
dkp_add_embedded_binary_library(${PROJECT_NAME}_certs
	data/cacert.pem
)

target_link_libraries(${PROJECT_NAME} PRIVATE
	PkgConfig::CURL
	PkgConfig::JANSSON
	PkgConfig::BROTLI
	${PROJECT_NAME}_certs
)

target_include_directories(${PROJECT_NAME} PRIVATE source)

target_sources(${PROJECT_NAME} PRIVATE
	source/main.cpp
	source/net/http.cpp
)

cmake_minimum_required(VERSION 3.13)

project(poochydex_u LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME})
wut_create_rpx(${PROJECT_NAME})
wut_create_wuhb(${PROJECT_NAME}
	NAME      "Poochydex U"
	SHORTNAME "Poochydex U"
	ICON      assets/icon.png
	TVSPLASH  assets/splash_tv.png
	DRCSPLASH assets/splash_gamepad.png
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
pkg_check_modules(CURL      REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(JANSSON   REQUIRED IMPORTED_TARGET jansson)
pkg_check_modules(SDL2      REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
pkg_check_modules(SDL2TTF   REQUIRED IMPORTED_TARGET SDL2_ttf)
# libcurl.pc does not declare brotli and SDL2_ttf.pc does not declare HarfBuzz, but the
# libraries were built with them.
pkg_check_modules(BROTLI    REQUIRED IMPORTED_TARGET libbrotlidec)
pkg_check_modules(HARFBUZZ  REQUIRED IMPORTED_TARGET harfbuzz)

# Generates cacert_pem.h with the root certificates, and music_ogg.h with the song. Both files are
# embedded in the executable.
dkp_add_embedded_binary_library(${PROJECT_NAME}_data
	data/cacert.pem
	data/music.ogg
)

target_link_libraries(${PROJECT_NAME} PRIVATE
	PkgConfig::SDL2IMAGE
	PkgConfig::SDL2TTF
	PkgConfig::HARFBUZZ
	PkgConfig::SDL2
	PkgConfig::CURL
	PkgConfig::JANSSON
	PkgConfig::BROTLI
	${PROJECT_NAME}_data
)

target_include_directories(${PROJECT_NAME} PRIVATE source)
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE third_party)

target_sources(${PROJECT_NAME} PRIVATE
	third_party/decoders.c
	source/main.cpp
	source/api/cry_loader.cpp
	source/api/detail_loader.cpp
	source/api/evolution_loader.cpp
	source/api/fetch.cpp
	source/api/json.cpp
	source/api/known_forms.cpp
	source/api/pokeapi.cpp
	source/api/pokemon_catalog.cpp
	source/api/pokemon_detail.cpp
	source/api/poochydex_api.cpp
	source/audio/built_in_song.cpp
	source/audio/music_stream.cpp
	source/audio/song.cpp
	source/audio/sound_decoder.cpp
	source/audio/speaker.cpp
	source/cache/sd_cache.cpp
	source/gfx/renderer.cpp
	source/gfx/shapes.cpp
	source/gfx/texture_loader.cpp
	source/input/gamepad.cpp
	source/input/touch_screen.cpp
	source/input/wireless_controllers.cpp
	source/localization/names.cpp
	source/net/http.cpp
	source/net/network.cpp
	source/platform/worker_thread.cpp
	source/ui/app.cpp
	source/ui/cry_button.cpp
	source/ui/cry_player.cpp
	source/ui/detail_card.cpp
	source/ui/detail_screen.cpp
	source/ui/detail_view.cpp
	source/ui/evolution_label.cpp
	source/ui/evolution_panel.cpp
	source/ui/failure_message.cpp
	source/ui/filter_panel.cpp
	source/ui/forms_panel.cpp
	source/ui/games_panel.cpp
	source/ui/list_screen.cpp
	source/ui/loading_spinner.cpp
	source/ui/pokeball_card.cpp
	source/ui/pokedex_entries.cpp
	source/ui/pokemon_card.cpp
	source/ui/pokemon_filter.cpp
	source/ui/pokemon_labels.cpp
	source/ui/pokemon_pictures.cpp
	source/ui/pokemon_selection.cpp
	source/ui/row_scroll.cpp
	source/ui/screen_bars.cpp
	source/ui/settings.cpp
	source/ui/stats_table.cpp
	source/ui/touch_buttons.cpp
	source/ui/tv_screen.cpp
	source/ui/type_badges.cpp
)

# The warnings of the audio decoders are not ours to fix.
set_source_files_properties(third_party/decoders.c PROPERTIES COMPILE_OPTIONS -w)

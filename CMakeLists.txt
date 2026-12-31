# GTA Liberty City Stories: the decompiled game with librw (Vulkan) and SDL2. ./build.sh, or
#   cmake -G Ninja -S . -B build -DCMAKE_TOOLCHAIN_FILE=vendor/linux64.cmake && cmake --build build --target reLCS
cmake_minimum_required(VERSION 3.20)
project(reLCS C CXX ASM)
add_compile_definitions(GTA_LCS GAME_ENV="LCS_")	# for the files that reLCS and reVCS have in common
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	add_compile_definitions(LCS_64)	# src/rw/DiscObjects.h: the data of the disc is made into objects with 64-bit pointers
endif()
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()
add_compile_options(-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=)	# messages name files below this folder, not where it was built
include(cmake/Game.cmake)
set(LCS_VENDOR vendor CACHE STRING "folder with librw, SDL2 and glslang")
add_subdirectory(${LCS_VENDOR} vendor EXCLUDE_FROM_ALL)

# the sound of the PS2 (notes/audio.md): a library of its own, without the headers, the operator new and the float rules of the game
file(GLOB sound CONFIGURE_DEPENDS src/skel/audio/*.cpp)
add_library(sound STATIC EXCLUDE_FROM_ALL ${sound})
target_compile_options(sound PRIVATE -std=gnu++17 -Wall -fno-pie -fno-exceptions -fno-rtti -fwrapv -fno-strict-aliasing)

set_source_files_properties(${LCS_ORIGINAL} pc/vu0.cpp PROPERTIES COMPILE_OPTIONS "${LCS_GAME_FLAGS}")
if(LCS_LIBM)
	set(flags ${LCS_GAME_FLAGS})
	list(REMOVE_ITEM flags ${LCS_FLOAT_FLAGS})
	set_source_files_properties(${LCS_LIBM} PROPERTIES COMPILE_OPTIONS "${flags};${LCS_LIBM_FLAGS}")
endif()

# LCS_LIBRW: the headers of src/rsl take the types of librw (rsl.h includes that of fakersl). A file of src/rsl stays out when src/fakersl has one of the same name, or when it is in the list below
set(there OFF)
foreach(d ${LCS_FAKERSL_INCLUDE})
	if(EXISTS ${d}/rslrw.h)
		set(there ON)
	endif()
endforeach()
if(NOT DEFINED LCS_FAKERSL)		# not in the cache: it changes by itself when fakersl/rslrw.h appears. -DLCS_FAKERSL=OFF or ON decides
	set(LCS_FAKERSL ${there})
endif()
set(game ${LCS_ORIGINAL})
if(LCS_FAKERSL)
	lcs_new_files(ours fakersl rw skel extras)
	list(FILTER ours EXCLUDE REGEX "/fakersl/test/")
	set(replaced BatchProgram.cpp ClearDepth.cpp DmaChannel.cpp DmaController.cpp DmaLink.cpp FullScreen.cpp Glow.cpp LastPicture.cpp MatrixState.cpp
		ProgramCode.cpp Rectangle.cpp RslLight.cpp RslMaterial.cpp StageList.cpp TexturedRectangle.cpp VertexFormat.cpp Vu0Program.cpp VuUpload.cpp)	# their functions are in other files of fakersl, or nobody calls them
	foreach(f ${ours})
		if(f MATCHES "/fakersl/([^/]*)$")
			list(APPEND replaced ${CMAKE_MATCH_1})
		endif()
	endforeach()
	foreach(f ${LCS_ORIGINAL})
		get_filename_component(n ${f} NAME)
		if(n IN_LIST replaced)
			list(REMOVE_ITEM game ${f})
		endif()
	endforeach()
	set(render ${LCS_RSL_INCLUDE} ${LCS_FAKERSL_INCLUDE})
else()
	message(FATAL_ERROR "src/fakersl is missing")
endif()
list(FILTER ours EXCLUDE REGEX "/EmptyDevice\\.cpp$|/skel/audio/")
set_source_files_properties(${ours} PROPERTIES COMPILE_OPTIONS "${LCS_NEW_FLAGS}")
set(render_files ${ours})
list(FILTER render_files INCLUDE REGEX "/(fakersl|rw)/")
if(render_files)
	set_source_files_properties(${render_files} PROPERTIES COMPILE_OPTIONS "${LCS_NEW_FLAGS};-DLCS_SYSTEM_NEW")	# game/platform.h, cmake/game_names.h
	# every draw goes through these: with the tuning for the Pentium 4 the compiler copies blocks with rep movs, which is slow on today's processors.
	# Not for the others, they get matrices of the game that are not aligned
	set(hot ${ours})
	list(FILTER hot INCLUDE REGEX "/(fakersl/Replay|rw/gfx)\\.cpp$")
	set_source_files_properties(${hot} PROPERTIES COMPILE_OPTIONS "${LCS_NEW_FLAGS};-DLCS_SYSTEM_NEW;${LCS_TUNE}")
endif()
lcs_in_constructor_order(game ${game})
if(WIN32)	# the constructors of the last object run first (lcs_in_constructor_order)
	add_executable(reLCS ${ours} pc/vu0.cpp ${LCS_LIBM} ${game})
else()
	add_executable(reLCS ${game} ${LCS_LIBM} pc/vu0.cpp ${ours})
endif()
if(WIN32)
	enable_language(RC)
	target_sources(reLCS PRIVATE package/windows/app.rc)
	target_link_options(reLCS PRIVATE -mwindows)	# no console; what it prints goes where play.exe says
endif()
option(LCS_EXACT "the last bit of every addition as on the PS2 (twice the time for the game code). OFF: only division, root and float to int as on the PS2" OFF)
if(LCS_EXACT)
	lcs_float_rules(reLCS ps2float.sed)
else()
	lcs_float_rules(reLCS ps2div.sed)
endif()
lcs_program(reLCS ${render})
target_compile_definitions(reLCS PRIVATE LCS_SDL)
if(LCS_FAKERSL)
	target_compile_definitions(reLCS PRIVATE LCS_LIBRW SDL_MAIN_HANDLED)
endif()
target_link_libraries(reLCS PRIVATE sound headless_wsi librw::librw z)	# z: the saved pictures of the menu

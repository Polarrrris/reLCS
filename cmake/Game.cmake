# Lists of files and the flags of the game. Used by CMakeLists.txt

# --- the flags with a reason. No CMAKE_CXX_STANDARD: the game is C++98 with the freedoms of its old compiler, our new code is C++17
set(LCS_ABI_FLAGS -fno-pie -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-stack-protector -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -fcheck-new)
# -fcheck-new: the operator new of peds, vehicles and objects gives nil when the pool is full. The original runs the constructor on nil all the same, which the PS2
# survives, and tests the result afterwards. With the flag the constructor is left out, so these tests work here too
if(CMAKE_SYSTEM_PROCESSOR STREQUAL aarch64)
	# for pc/ps2div-arm64.sed, which goes over every file of the program; -mearly-ra: that pass of gcc 14 does not respect -ffixed. pc/arm64_check.sh looks at the result
	list(APPEND LCS_ABI_FLAGS -mearly-ra=none -ffixed-v29 -ffixed-v30 -ffixed-v31 -ffixed-x16)
	set(LCS_TUNE)
else()
	set(LCS_TUNE -mtune=generic)
endif()
# floats: x / constant is x * (1 / constant) as on the PS2, all other divisions stay. With pc/foldplugin.cpp products are grouped as well as the old compiler did it, and the
# mathematics of the C library is the original's (libm); with pc/ps2float.S and .sed (target property LCS_EXACT, pc-ref) each addition has the last bit of the PS2
set(LCS_FLOAT_FLAGS -freciprocal-math -fdisable-tree-recip)
set(LCS_HAS_EXACT OFF)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/pc/foldplugin.cpp)
	find_program(LCS_HOST_CXX g++ REQUIRED)
	execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=plugin OUTPUT_VARIABLE plugins OUTPUT_STRIP_TRAILING_WHITESPACE)
	set(LCS_FOLDPLUGIN ${CMAKE_BINARY_DIR}/foldplugin.so)
	add_custom_command(OUTPUT ${LCS_FOLDPLUGIN} DEPENDS pc/foldplugin.cpp VERBATIM
		COMMAND ${LCS_HOST_CXX} -shared -fPIC -fno-rtti -O1 -w -DGTA_LCS -I${plugins}/include ${CMAKE_CURRENT_SOURCE_DIR}/pc/foldplugin.cpp -o ${LCS_FOLDPLUGIN})
	add_custom_target(foldplugin DEPENDS ${LCS_FOLDPLUGIN})
	set(LCS_LIBM_FLAGS -fno-math-errno)
	foreach(f sin cos tan asin acos atan atan2 exp fmod pow floor ceil)
		list(APPEND LCS_LIBM_FLAGS -fno-builtin-${f}f)
	endforeach()
	set(LCS_FLOAT_FLAGS -fplugin=${LCS_FOLDPLUGIN} ${LCS_LIBM_FLAGS})
endif()
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/pc/ps2float.S)
	set(LCS_HAS_EXACT ON)
endif()
file(GLOB LCS_LIBM CONFIGURE_DEPENDS src/libm/*.cpp)	# compiled without -ffast-math in the original too
set(LCS_GAME_FLAGS -std=gnu++98 -fpermissive -w ${LCS_ABI_FLAGS}
	${LCS_FLOAT_FLAGS}
	-ftrivial-auto-var-init=zero -fno-aggressive-loop-optimizations
	-fno-tree-vectorize -fno-tree-slp-vectorize
	-femit-class-debug-always -include ${CMAKE_CURRENT_SOURCE_DIR}/cmake/game_names.h)
if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL aarch64)
	list(APPEND LCS_GAME_FLAGS -mtune-ctrl=^sse_unaligned_load_optimal,^sse_unaligned_store_optimal)	# matrices of entities stand at 4 modulo 16
endif()
set(LCS_NEW_FLAGS -std=gnu++17 -fno-sized-deallocation -fpermissive -Wall -Wno-parentheses -Wno-class-memaccess -Wno-builtin-declaration-mismatch -Wno-sign-compare -Wno-format-truncation ${LCS_ABI_FLAGS} -fno-tree-vectorize -fno-tree-slp-vectorize
	-include ${CMAKE_CURRENT_SOURCE_DIR}/cmake/game_names.h)

# --- the decompiled files of the game: cmake/game_files.txt (path below src/). src/rsl is the render library of the original; src/fakersl stands in for a part of it, with an rsl.h of its own
file(STRINGS cmake/game_files.txt lines REGEX "^[^#]")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS cmake/game_files.txt cmake/ctor_order.txt tools/not_built.txt)
foreach(line ${lines})
	set(path ${CMAKE_CURRENT_SOURCE_DIR}/src/${line})
	get_filename_component(directory ${path} DIRECTORY)
	if(line MATCHES "^rsl/")
		set(LCS_RSL_INCLUDE ${directory})
	else()
		list(APPEND LCS_INCLUDES ${directory})
	endif()
	if(line MATCHES "\\.cpp$")
		list(APPEND LCS_ORIGINAL ${path})
	endif()
endforeach()
list(REMOVE_DUPLICATES LCS_INCLUDES)

# --- our own files in src/; the files of tools/not_built.txt are only for the comparison with the original
set(LCS_NOT_BUILT)
file(STRINGS tools/not_built.txt lines REGEX "^[^#]")
foreach(line ${lines})
	list(APPEND LCS_NOT_BUILT ${CMAKE_CURRENT_SOURCE_DIR}/src/${line})
endforeach()
function(lcs_new_files result)
	set(list)
	foreach(folder ${ARGN})
		file(GLOB_RECURSE files CONFIGURE_DEPENDS src/${folder}/*.cpp)
		list(APPEND list ${files})
	endforeach()
	if(list AND LCS_ORIGINAL)
		list(REMOVE_ITEM list ${LCS_ORIGINAL} ${LCS_NOT_BUILT})
	endif()
	set(${result} ${list} PARENT_SCOPE)
endfunction()
foreach(base src)
	foreach(d rw skel extras)
		if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${base}/${d})
			list(APPEND LCS_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/${base}/${d})
		endif()
	endforeach()
	if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${base}/fakersl)
		list(APPEND LCS_FAKERSL_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/${base}/fakersl)
	endif()
endforeach()
list(REMOVE_DUPLICATES LCS_INCLUDES)

# --- the linker runs constructors of global variables in the order of the objects: that of the original first
function(lcs_in_constructor_order result)
	file(STRINGS cmake/ctor_order.txt order REGEX "^[^#]")
	set(list)
	foreach(name ${order})
		foreach(f ${ARGN})
			if(f MATCHES "/${name}$")
				list(APPEND list ${f})
			endif()
		endforeach()
	endforeach()
	set(rest ${ARGN})
	if(list)
		list(REMOVE_ITEM rest ${list})
	endif()
	set(list ${list} ${rest})
	if(WIN32)	# there the last object is the first
		list(REVERSE list)
	endif()
	set(${result} ${list} PARENT_SCOPE)
endfunction()

# --- what both programs have in common
set(LCS_SKEL src/skel)
function(lcs_float_rules target rules)	# rules: ps2float.sed, ps2div.sed or OFF	# after the sources and flags of the target
	if(LCS_FOLDPLUGIN)
		add_dependencies(${target} foldplugin)
		set_property(SOURCE ${LCS_ORIGINAL} APPEND PROPERTY OBJECT_DEPENDS ${LCS_FOLDPLUGIN})
	endif()
	if(rules AND LCS_HAS_EXACT)
		if(CMAKE_SYSTEM_PROCESSOR STREQUAL aarch64)
			set(rules ps2div-arm64.sed)	# there are no exact additions for ARM
		else()
			target_sources(${target} PRIVATE pc/ps2float.S)
		endif()
		set_target_properties(${target} PROPERTIES CXX_COMPILER_LAUNCHER "bash;${CMAKE_CURRENT_SOURCE_DIR}/cmake/exact_float.sh;${rules}")
		set_property(SOURCE ${LCS_ORIGINAL} ${LCS_LIBM} APPEND PROPERTY OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/pc/${rules})
	endif()
endfunction()
function(lcs_program target)	# further arguments: the folders of the render library
	foreach(directory ${ARGN} ${LCS_INCLUDES} ${CMAKE_CURRENT_SOURCE_DIR}/pc)
		target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-iquote${directory}>)	# only for #include "...": names like date.h must not hide those of the system
	endforeach()
	if(WIN32)	# our own data in the lower 2 GB, as with -no-pie: pc/ps2div.sed uses 32-bit addresses
		target_link_options(${target} PRIVATE -static -Wl,--stack,0x800000 -Wl,--image-base,0x400000 -Wl,--disable-dynamicbase -Wl,--disable-high-entropy-va -Wl,-Map,${CMAKE_BINARY_DIR}/${target}.map)
	else()
		target_link_options(${target} PRIVATE -no-pie -Wl,--build-id=none -Wl,-Map,${CMAKE_BINARY_DIR}/${target}.map)
	endif()
	set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endfunction()

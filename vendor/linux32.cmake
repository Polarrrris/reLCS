# 32-bit program on 64-bit Linux: cmake -DCMAKE_TOOLCHAIN_FILE=vendor/linux32.cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)
set(CMAKE_ASM_COMPILER gcc)
set(CMAKE_C_FLAGS_INIT "-m32 -march=pentium4 -msse2 -mfpmath=sse")
set(CMAKE_CXX_FLAGS_INIT "-m32 -march=pentium4 -msse2 -mfpmath=sse")
set(CMAKE_ASM_FLAGS_INIT "-m32")
set(CMAKE_LIBRARY_PATH /usr/lib32)
set(CMAKE_IGNORE_PATH /usr/lib /usr/lib64 /lib /lib64)	# the 64-bit libraries
set(CMAKE_FIND_USE_LIB32_PATHS ON)
set(ENV{PKG_CONFIG_LIBDIR} /usr/lib32/pkgconfig:/usr/share/pkgconfig)

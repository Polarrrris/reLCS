# 64-bit ARM program (R36S and other handhelds): bash cmake/build-arm64.sh pc, in the container of vendor/aarch64/Dockerfile
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_ASM_COMPILER aarch64-linux-gnu-gcc)
set(LCS_CPU cortex-a35 CACHE STRING "processor: -mcpu")
# char has a sign as on the PS2 and the PC; no a * b + c in one step, it has another last bit
set(CMAKE_C_FLAGS_INIT "-mcpu=${LCS_CPU}")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=${LCS_CPU} -fsigned-char -ffp-contract=off")
set(CMAKE_ASM_FLAGS_INIT "-mcpu=${LCS_CPU}")
set(LCS_SYSTEM_SDL ON CACHE BOOL "the SDL2 of the device: it knows its screen and its keys")

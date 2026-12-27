# Runs cargo to build ytpipe_core as a static library for RUST_TARGET.
#
# MSBuild runs custom commands with the linker environment (LIB) of the
# architecture being built. Cargo's build scripts always run on the 64-bit
# host, so in a 32-bit build they'd try to link against 32-bit libraries and
# fail. Since only the static library is built, nothing is linked for the
# target itself, so cargo always gets the x64 library paths.
#
# Usage: cmake -DCARGO=... -DMANIFEST=... -DRUST_TARGET=... -DTARGET_DIR=... -P cargo_build.cmake

if(DEFINED ENV{LIB})
	set(lib_paths "$ENV{LIB}")
	# Every "...\x86" or "...\x86\" entry becomes "...\x64" / "...\x64\".
	string(REGEX REPLACE "\\\\x86(\\\\?)(;|$)" "\\\\x64\\1\\2" lib_paths "${lib_paths}")
	set(ENV{LIB} "${lib_paths}")
endif()

execute_process(
	COMMAND "${CARGO}" rustc --release --lib --crate-type staticlib
		--manifest-path "${MANIFEST}"
		--target "${RUST_TARGET}"
		--target-dir "${TARGET_DIR}"
	RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "cargo failed (${result})")
endif()

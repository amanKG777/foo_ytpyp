# Packages a 32-bit and a 64-bit build into one .fb2k-component that works in
# both editions of foobar2000. The 32-bit DLL goes at the root of the archive
# and the 64-bit one in an x64 subfolder, which is the layout foobar2000 uses
# to pick the right DLL.
#
# Usage, after building both (see README):
#   cmake -DX86_DLL=build32/Release/foo_ytpipe.dll -DX64_DLL=build/Release/foo_ytpipe.dll
#         -DOUT=foo_ytpyp.fb2k-component -P cmake/package_universal.cmake

foreach(var X86_DLL X64_DLL OUT)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "${var} is not set")
	endif()
endforeach()
foreach(dll "${X86_DLL}" "${X64_DLL}")
	if(NOT EXISTS "${dll}")
		message(FATAL_ERROR "${dll} doesn't exist; build it first")
	endif()
endforeach()

get_filename_component(out_path "${OUT}" ABSOLUTE)
set(stage "${CMAKE_CURRENT_BINARY_DIR}/fb2k-universal-stage")
file(REMOVE_RECURSE "${stage}")
file(MAKE_DIRECTORY "${stage}/x64")
file(COPY_FILE "${X86_DLL}" "${stage}/foo_ytpipe.dll")
file(COPY_FILE "${X64_DLL}" "${stage}/x64/foo_ytpipe.dll")
file(REMOVE "${out_path}")
execute_process(
	COMMAND "${CMAKE_COMMAND}" -E tar cf "${out_path}" --format=zip foo_ytpipe.dll x64/foo_ytpipe.dll
	WORKING_DIRECTORY "${stage}"
	RESULT_VARIABLE result
)
file(REMOVE_RECURSE "${stage}")
if(NOT result EQUAL 0)
	message(FATAL_ERROR "Packaging failed (${result})")
endif()
message(STATUS "Wrote ${out_path}")

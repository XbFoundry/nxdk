# Package discovery and its callers can live in different directories.
set(_XBDK_CXBE "${NXDK_DIR}/tools/cxbe/cxbe${TOOL_OS_SUFFIX}" CACHE INTERNAL "XBDK cxbe host tool")
set(_XBDK_EXTRACT_XISO "${NXDK_DIR}/tools/extract-xiso/build/extract-xiso${TOOL_OS_SUFFIX}"
    CACHE INTERNAL "XBDK extract-xiso host tool")

# Build each host-side packaging tool only when a target needs it.
function(_xbdk_host_tool target make_target output)
    if(TARGET "${target}")
        return()
    endif()

    set(msystem)
    if(CMAKE_HOST_WIN32)
        set(msystem MSYSTEM=UCRT64)
    endif()
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E env --unset=CC --unset=CXX --unset=XBOX_PACKAGE_PREFIX
            --unset=MAKEFLAGS --unset=MFLAGS --unset=CMAKE_TOOLCHAIN_FILE
            "PATH=${_xbdk_host_path}" ${msystem} "${_xbdk_host_make}" NXDK_DIR=. NXDK_ONLY=y "${make_target}"
        WORKING_DIRECTORY "${NXDK_DIR}"
        DEPENDS ${ARGN}
        COMMENT "Building the XBDK host tool ${make_target}"
        VERBATIM)
    add_custom_target("${target}" DEPENDS "${output}" COMMENT "Prepare ${make_target} for XBDK packaging")
endfunction()

# Register an XBE output derived from an Xbox executable target.
function(_xbdk_xbe_output executable title title_id output)
    if(NOT TARGET "${executable}")
        message(FATAL_ERROR "XBDK packaging requires an executable TARGET.")
    endif()
    get_target_property(type "${executable}" TYPE)
    if(NOT type STREQUAL "EXECUTABLE")
        message(FATAL_ERROR "${executable} is not an executable target.")
    endif()
    if(title STREQUAL "")
        set(title "${executable}")
    endif()

    file(GLOB cxbe_sources CONFIGURE_DEPENDS "${NXDK_DIR}/tools/cxbe/*.cpp"
        "${NXDK_DIR}/tools/cxbe/*.h" "${NXDK_DIR}/tools/cxbe/*.inc" "${NXDK_DIR}/tools/cxbe/Makefile")
    _xbdk_host_tool(_xbdk_build_cxbe cxbe "${_XBDK_CXBE}" ${cxbe_sources})
    cmake_path(GET output PARENT_PATH directory)
    # Make needs a file dependency to notice changes to packaging arguments.
    string(SHA256 output_key "${output}")
    set(title_file "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${output_key}.title")
    file(GENERATE OUTPUT "${title_file}" CONTENT "${title_id}\n${title}\n")
    set(title_id_arg)
    if(NOT title_id STREQUAL "")
        string(REGEX REPLACE "^0[xX]" "" title_id_digits "${title_id}")
        string(LENGTH "${title_id_digits}" title_id_length)
        if(NOT title_id_length EQUAL 8 OR NOT title_id_digits MATCHES "^[0-9A-Fa-f]+$")
            message(FATAL_ERROR "TITLE_ID must contain eight hexadecimal digits (optionally prefixed with 0x).")
        endif()
        set(title_id_arg "-TITLEID:${title_id}")
    endif()
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${directory}"
        COMMAND "${CMAKE_COMMAND}" -E env "PATH=${_xbdk_host_path}" "${_XBDK_CXBE}"
            "-OUT:${output}.tmp" "-TITLE:${title}" ${title_id_arg} "$<TARGET_FILE:${executable}>"
        COMMAND "${CMAKE_COMMAND}" -E rename "${output}.tmp" "${output}"
        DEPENDS "${executable}" "${_XBDK_CXBE}" "${title_file}"
        COMMENT "Packaging ${executable} as an XBE"
        VERBATIM)
endfunction()

# Add an XBE packaging target with an optional title ID in its certificate.
function(xbdk_add_xbe name)
    cmake_parse_arguments(PARSE_ARGV 1 xbe "ALL" "TARGET;TITLE;TITLE_ID;OUTPUT" "")
    if(xbe_UNPARSED_ARGUMENTS OR xbe_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "Invalid arguments to xbdk_add_xbe(${name}).")
    endif()
    set(output "${xbe_OUTPUT}")
    if(NOT output)
        set(output "${name}.xbe")
    endif()
    cmake_path(ABSOLUTE_PATH output BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)

    _xbdk_xbe_output("${xbe_TARGET}" "${xbe_TITLE}" "${xbe_TITLE_ID}" "${output}")
    set(all)
    if(xbe_ALL)
        set(all ALL)
    endif()
    add_custom_target("${name}" ${all} DEPENDS "${output}" COMMENT "Build the XBE for ${xbe_TARGET}")
    add_dependencies("${name}" _xbdk_build_cxbe)
endfunction()

# Add an ISO packaging target with an optional title ID for its staged default.xbe.
function(xbdk_add_iso name)
    cmake_parse_arguments(PARSE_ARGV 1 iso "ALL" "TARGET;TITLE;TITLE_ID;OUTPUT;STAGING_DIR" "DEPENDS")
    if(iso_UNPARSED_ARGUMENTS OR iso_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "Invalid arguments to xbdk_add_iso(${name}).")
    endif()
    set(output "${iso_OUTPUT}")
    set(staging "${iso_STAGING_DIR}")
    if(NOT output)
        set(output "${name}.iso")
    endif()
    if(NOT staging)
        set(staging "${name}-disc")
    endif()
    cmake_path(ABSOLUTE_PATH output BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)
    cmake_path(ABSOLUTE_PATH staging BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)
    cmake_path(IS_PREFIX staging "${output}" NORMALIZE contains_output)
    if(contains_output)
        message(FATAL_ERROR "Place the ISO output outside its staging directory.")
    endif()

    # Staging targets can recreate the disc directory. Keep the launcher
    # outside it and restore the disc copy after those targets finish.
    set(xbe "${output}.xbdk-xbe")
    _xbdk_xbe_output("${iso_TARGET}" "${iso_TITLE}" "${iso_TITLE_ID}" "${xbe}")
    _xbdk_host_tool(_xbdk_build_extract_xiso extract-xiso "${_XBDK_EXTRACT_XISO}")
    cmake_path(GET output PARENT_PATH directory)
    cmake_path(GET output FILENAME filename)
    add_custom_command(OUTPUT "${output}"
        BYPRODUCTS "${staging}/default.xbe"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${directory}" "${staging}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${xbe}" "${staging}/default.xbe"
        # extract-xiso strips drive separators from its output filename on Windows.
        COMMAND "${CMAKE_COMMAND}" -E chdir "${directory}"
            "${CMAKE_COMMAND}" -E env "PATH=${_xbdk_host_path}" "${_XBDK_EXTRACT_XISO}"
            -c "${staging}" "${filename}.tmp.iso"
        COMMAND "${CMAKE_COMMAND}" -E rename "${output}.tmp.iso" "${output}"
        DEPENDS "${xbe}" "${_XBDK_EXTRACT_XISO}" ${iso_DEPENDS}
        COMMENT "Packaging ${iso_TARGET} as an Xbox ISO"
        VERBATIM)
    set(all)
    if(iso_ALL)
        set(all ALL)
    endif()
    add_custom_target("${name}" ${all} DEPENDS "${output}" COMMENT "Build the Xbox ISO for ${iso_TARGET}")
    add_dependencies("${name}" _xbdk_build_cxbe _xbdk_build_extract_xiso)
endfunction()

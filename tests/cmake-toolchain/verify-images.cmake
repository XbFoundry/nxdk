# Read a little-endian 32-bit XBE field as a hexadecimal string.
function(read_xbe_word xbe offset result)
    file(READ "${xbe}" _bytes OFFSET "${offset}" LIMIT 4 HEX)
    if(NOT _bytes MATCHES "^(..)(..)(..)(..)$")
        message(FATAL_ERROR "Incomplete XBE field at offset ${offset} in ${xbe}")
    endif()
    set(${result} "${CMAKE_MATCH_4}${CMAKE_MATCH_3}${CMAKE_MATCH_2}${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# Read the on-disc certificate rather than relying on the packaging command line.
function(check_xbe_title_id xbe expected)
    file(READ "${xbe}" _magic LIMIT 4 HEX)
    if(NOT _magic STREQUAL "58424548")
        message(FATAL_ERROR "Invalid XBE header in ${xbe}")
    endif()
    read_xbe_word("${xbe}" 260 _base)
    read_xbe_word("${xbe}" 280 _certificate)
    math(EXPR _title_id_offset "0x${_certificate} - 0x${_base} + 8")
    read_xbe_word("${xbe}" "${_title_id_offset}" _id)
    if(NOT _id STREQUAL expected)
        message(FATAL_ERROR "Expected title ID ${expected} in ${xbe}, found ${_id}")
    endif()
endfunction()

check_xbe_title_id("${XBE}" ffff0002)

cmake_path(GET ISO PARENT_PATH _directory)
cmake_path(GET ISO FILENAME _filename)
execute_process(COMMAND "${EXTRACT_XISO}" -l "${_filename}" WORKING_DIRECTORY "${_directory}"
    OUTPUT_VARIABLE _contents COMMAND_ERROR_IS_FATAL ANY)
if(NOT _contents MATCHES "default[.]xbe" OR NOT _contents MATCHES "payload[.]txt")
    message(FATAL_ERROR "The sample ISO must contain default.xbe and payload.txt:\n${_contents}")
endif()

set(_unpacked "${_directory}/verified-image")
file(MAKE_DIRECTORY "${_unpacked}")
execute_process(COMMAND "${EXTRACT_XISO}" -x -d "${_unpacked}" "${_filename}"
    WORKING_DIRECTORY "${_directory}" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
check_xbe_title_id("${_unpacked}/default.xbe" ffff0002)

# Invalid IDs should be rejected before cxbe writes any output.
function(check_rejected_title_id diagnostic)
    set(output "${_directory}/rejected.xbe")
    execute_process(COMMAND "${CXBE}" "-OUT:${output}" ${ARGN} "${PE}"
        OUTPUT_QUIET ERROR_VARIABLE _error RESULT_VARIABLE _result)
    if(NOT _result EQUAL 1 OR EXISTS "${output}" OR NOT _error MATCHES "${diagnostic}")
        message(FATAL_ERROR "cxbe did not reject '${ARGN}' as expected: ${_error}")
    endif()
endfunction()

check_rejected_title_id("eight hexadecimal digits" "-TITLEID:")
check_rejected_title_id("eight hexadecimal digits" "-TITLEID:123")
check_rejected_title_id("eight hexadecimal digits" "-TITLEID:12345678F")
check_rejected_title_id("eight hexadecimal digits" "-TITLEID:1234567G")
check_rejected_title_id("00000000 is reserved" "-TITLEID:00000000")
check_rejected_title_id("official Xbox title.*Halo 2" "-TITLEID:0X4d530064" "-TITLE:Unrelated Xbox title")
check_rejected_title_id("Xbox homebrew" "-TITLEID:ffff0002")
check_rejected_title_id("Xbox homebrew.*Insignia Setup" "-TITLEID:FFFF0002" "-TITLE:Unrelated Xbox title")
check_rejected_title_id("Xbox homebrew.*Sunshine" "-TITLEID:53554E53" "-TITLE:Unrelated Xbox title")

# An omitted ID preserves the legacy default. A known explicit ID requires a recorded name.
function(check_written_title_id title_id name)
    set(output "${_unpacked}/reused-title.xbe")
    execute_process(COMMAND "${CXBE}" "-OUT:${output}" "-TITLE:${name}" ${ARGN} "${PE}"
        OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    check_xbe_title_id("${output}" "${title_id}")
endfunction()

check_written_title_id(ffff0002 "Unrelated Xbox title")
check_written_title_id(58424403 "Uncataloged Xbox title" "-TITLEID:58424403")
check_written_title_id(4d530064 "Halo 2" "-TITLEID:4d530064")
check_written_title_id(ffff0002 "Celeste (CCelesteX)" "-TITLEID:ffff0002")
check_written_title_id(4d530032 "Out Run Arcade" "-TITLEID:4d530032")
check_written_title_id(ffff0002 "nxdk sample - hello" "-TITLEID:0xffff0002")
check_written_title_id(53554e53 "Sunshine" "-TITLEID:53554E53")
check_written_title_id(53554e53 "Sunshine Demo" "-TITLEID:0x53554E53")

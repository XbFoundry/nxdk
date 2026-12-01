file(READ "${XBE}" _magic LIMIT 4 HEX)
if(NOT _magic STREQUAL "58424548")
    message(FATAL_ERROR "The sample XBE has an invalid header.")
endif()

cmake_path(GET ISO PARENT_PATH _directory)
cmake_path(GET ISO FILENAME _filename)
execute_process(COMMAND "${EXTRACT_XISO}" -l "${_filename}" WORKING_DIRECTORY "${_directory}"
    OUTPUT_VARIABLE _contents COMMAND_ERROR_IS_FATAL ANY)
if(NOT _contents MATCHES "default[.]xbe" OR NOT _contents MATCHES "payload[.]txt")
    message(FATAL_ERROR "The sample ISO must contain default.xbe and payload.txt:\n${_contents}")
endif()

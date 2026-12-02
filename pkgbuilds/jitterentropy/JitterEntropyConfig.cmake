if(NOT TARGET JitterEntropy::JitterEntropy)
    get_filename_component(_jitterentropy_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    add_library(JitterEntropy::JitterEntropy STATIC IMPORTED)
    set_target_properties(JitterEntropy::JitterEntropy PROPERTIES
        IMPORTED_LOCATION "${_jitterentropy_prefix}/lib/libjitterentropy.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${_jitterentropy_prefix}/include"
        INTERFACE_COMPILE_DEFINITIONS JENT_STATIC_LIB)
    unset(_jitterentropy_prefix)
endif()

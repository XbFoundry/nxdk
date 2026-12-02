if(NOT TARGET ZLIB::ZLIB)
    get_filename_component(_zlib_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    add_library(ZLIB::ZLIB STATIC IMPORTED)
    set_target_properties(ZLIB::ZLIB PROPERTIES
        IMPORTED_LOCATION "${_zlib_prefix}/lib/libzlib.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${_zlib_prefix}/include"
        INTERFACE_COMPILE_DEFINITIONS Z_SOLO)
    unset(_zlib_prefix)
endif()

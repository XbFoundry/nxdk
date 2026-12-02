if(NOT TARGET lwIP::lwIP)
    get_filename_component(_lwip_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    add_library(lwIP::lwIP STATIC IMPORTED)
    set_target_properties(lwIP::lwIP PROPERTIES
        IMPORTED_LOCATION "${_lwip_prefix}/lib/libnxdk_net.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${_lwip_prefix}/include/lwip")
    unset(_lwip_prefix)
endif()

if(NOT TARGET EmbedMCP::EmbedMCP)
    get_filename_component(_embedmcp_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    add_library(EmbedMCP::EmbedMCP STATIC IMPORTED)
    set_target_properties(EmbedMCP::EmbedMCP PROPERTIES
        IMPORTED_LOCATION "${_embedmcp_prefix}/lib/embedmcp.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${_embedmcp_prefix}/include/embedmcp")
    unset(_embedmcp_prefix)
endif()

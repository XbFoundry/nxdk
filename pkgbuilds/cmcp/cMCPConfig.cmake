include(CMakeFindDependencyMacro)
find_dependency(lwIP CONFIG)

if(NOT TARGET cMCP::Server)
    get_filename_component(_cmcp_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    add_library(cMCP::Server STATIC IMPORTED)
    set_target_properties(cMCP::Server PROPERTIES
        IMPORTED_LOCATION "${_cmcp_prefix}/lib/cmcp.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${_cmcp_prefix}/include/cmcp"
        INTERFACE_LINK_LIBRARIES lwIP::lwIP)
    unset(_cmcp_prefix)
endif()

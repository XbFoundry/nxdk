get_filename_component(_libusbohci_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

if(NOT TARGET libusbohci::libusbohci)
    add_library(libusbohci::libusbohci STATIC IMPORTED)
    set_target_properties(libusbohci::libusbohci PROPERTIES
        IMPORTED_LOCATION "${_libusbohci_prefix}/lib/nxdk_usb.lib"
        INTERFACE_COMPILE_DEFINITIONS "USBH_USE_EXTERNAL_CONFIG=\"usbh_config_xbox.h\"")
    target_include_directories(libusbohci::libusbohci INTERFACE
        "${_libusbohci_prefix}/include"
        "${_libusbohci_prefix}/include/usb/libusbohci/inc"
        "${_libusbohci_prefix}/include/usb/libusbohci_xbox")
endif()

foreach(_libusbohci_class IN ITEMS cdc hid msc uac uvc)
    if(NOT TARGET libusbohci::${_libusbohci_class})
        add_library(libusbohci::${_libusbohci_class} STATIC IMPORTED)
        set_target_properties(libusbohci::${_libusbohci_class} PROPERTIES
            IMPORTED_LOCATION "${_libusbohci_prefix}/lib/nxdk_usb_${_libusbohci_class}.lib"
            INTERFACE_LINK_LIBRARIES libusbohci::libusbohci)
    endif()
endforeach()

unset(_libusbohci_prefix)
unset(_libusbohci_class)

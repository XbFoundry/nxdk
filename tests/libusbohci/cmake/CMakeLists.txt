find_package(libusbohci CONFIG REQUIRED)

add_executable(libusbohci-link main.c)
target_link_libraries(libusbohci-link PRIVATE
    libusbohci::cdc libusbohci::hid libusbohci::msc libusbohci::uac libusbohci::uvc)

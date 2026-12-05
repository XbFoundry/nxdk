#include <hal/debug.h>
#include <hal/video.h>
#include <windows.h>
#include "../quit.h"
#ifdef XBDK_SAMPLE_BUNDLE
#include <SDL3/SDL_xbox.h>
#endif
#include <usbh_lib.h>

/*
 * This demo will initialise the usb stack, detect events on the usb ports
 * and print the device PID and VID.
*/
void device_connection_callback(UDEV_T *udev, int status)
{
    debugPrint("Device connected on USB hub port %u (VID: %04x PID: %04x)\n", udev->port_num,
               udev->descriptor.idVendor,
               udev->descriptor.idProduct);
}

void device_disconnect_callback(UDEV_T *udev, int status)
{
    debugPrint("Device disconnected on USB hub port %u (VID: %04x PID: %04x)\n", udev->port_num,
               udev->descriptor.idVendor,
               udev->descriptor.idProduct);
}

static void install_usb_callbacks(void)
{
    usbh_install_conn_callback(&device_connection_callback, &device_disconnect_callback);
}

int main(void)
{
    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);

#ifdef XBDK_SAMPLE_BUNDLE
    // SDL starts and polls the USB core when gamepad support is active.
    SDL_SetXboxUSBInputCallbacks(install_usb_callbacks, NULL);
#else
    usbh_core_init();
    install_usb_callbacks();
#endif
    debugPrint("Plug and unplug USB devices to print the USB device VID and PID\n");

    while (1) {
#ifdef XBDK_SAMPLE_BUNDLE
        sampleQuitDelay(16);
#else
        usbh_pooling_hubs();
#endif
    }

    //Never reached, but shown for clarity
    usbh_core_deinit();
    return 0;
}

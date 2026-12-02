#include <usbh_lib.h>

#ifndef USBH_USE_EXTERNAL_CONFIG
#error The libusbohci target must select the Xbox USB configuration.
#endif

int main(void)
{
    usbh_core_init();
    usbh_cdc_init();
    usbh_hid_init();
    usbh_uac_init();
    usbh_uvc_init();
    int result = usbh_umas_init();
    usbh_core_deinit();
    return result != USBH_OK;
}

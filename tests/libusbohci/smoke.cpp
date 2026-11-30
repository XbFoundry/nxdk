#include <gtest/gtest.h>

#include <usbh_lib.h>

TEST(LibusbohciPackage, InitializesUsbHostAndClassDrivers)
{
    usbh_core_init();
    usbh_cdc_init();
    usbh_hid_init();
    usbh_uac_init();
    usbh_uvc_init();
    EXPECT_EQ(usbh_umas_init(), USBH_OK);
    usbh_core_deinit();
}

#include <gtest/gtest.h>
#include <hal/video.h>

namespace {

class FramebufferReserve : public testing::Test {
  protected:
    void TearDown() override
    {
        XVideoSetFramebufferReserve(0);
        if (mode.width != 0) {
            XVideoSetMode(mode.width, mode.height, mode.bpp, mode.refresh);
        }
    }

  private:
    const VIDEO_MODE mode = XVideoGetMode();
};

} // namespace

TEST_F(FramebufferReserve, RetainsCpuAllocationAcrossModeChanges)
{
    constexpr SIZE_T reserve = 2 * 1024 * 1024;
    XVideoSetFramebufferReserve(reserve);
    ASSERT_TRUE(XVideoSetMode(720, 480, 32, REFRESH_DEFAULT));
    auto *const framebuffer = XVideoGetFB();
    ASSERT_NE(framebuffer, nullptr);
    EXPECT_GE(MmQueryAllocationSize(framebuffer), reserve);

    ASSERT_TRUE(XVideoSetMode(640, 480, 32, REFRESH_DEFAULT));
    EXPECT_EQ(XVideoGetFB(), framebuffer);

    XVideoSetFramebufferReserve(0);
    ASSERT_TRUE(XVideoSetMode(640, 480, 32, REFRESH_DEFAULT));
    EXPECT_LT(MmQueryAllocationSize(XVideoGetFB()), reserve);
}

TEST_F(FramebufferReserve, FallsBackWhenTheReserveCannotBeAllocated)
{
    XVideoSetFramebufferReserve(0);
    ASSERT_TRUE(XVideoSetMode(640, 480, 32, REFRESH_DEFAULT));
    constexpr SIZE_T reserve = 256 * 1024 * 1024;
    XVideoSetFramebufferReserve(reserve);
    ASSERT_TRUE(XVideoSetMode(720, 480, 32, REFRESH_DEFAULT));
    ASSERT_NE(XVideoGetFB(), nullptr);
    const SIZE_T capacity = MmQueryAllocationSize(XVideoGetFB());
    EXPECT_GE(capacity, 720u * 480u * 4u);
    EXPECT_LT(capacity, reserve);
}

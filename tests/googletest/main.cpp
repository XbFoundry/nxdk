#include <cstdio>
#include <gmock/gmock.h>

extern "C" {
#include <xboxkrnl/xboxkrnl.h>
}

namespace {

class SerialResults final : public testing::EmptyTestEventListener {
  public:
    void OnTestEnd(const testing::TestInfo &info) override
    {
        const testing::TestResult &result = *info.result();
        const char *status = "PASS";
        if (result.Failed()) {
            status = "FAIL";
        } else if (result.Skipped()) {
            status = "SKIP";
        }
        DbgPrint("NXDK_CASE %s %s %s %lu\n", status, info.test_suite_name(),
                 info.name(), static_cast<unsigned long>(result.elapsed_time()));
    }
};

TEST(GoogleTestPackage, RunsGoogleMockMatcher)
{
    EXPECT_THAT(2 + 2, testing::Eq(4));
}

} // namespace

int main()
{
    int argc = 1;
    char name[] = "googletest-smoke";
    char *argv[] = {name, nullptr};
    testing::InitGoogleMock(&argc, argv);
    // The guest's serial stdout does not look like a terminal to GoogleTest.
    GTEST_FLAG_SET(color, "yes");

    testing::UnitTest &tests = *testing::UnitTest::GetInstance();
    tests.listeners().Append(new SerialResults);

    const int result = RUN_ALL_TESTS();
    std::fflush(stdout);
    std::fflush(stderr);
    DbgPrint("NXDK_RESULT %d %d\n", result, tests.test_to_run_count());
    return result;
}

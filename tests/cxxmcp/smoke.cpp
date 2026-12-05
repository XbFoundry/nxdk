// SPDX-License-Identifier: MIT

#include "checks.hpp"
#include <gtest/gtest.h>

TEST(CxxMcpPackage, StreamSession)
{
    EXPECT_TRUE(cxxmcp_smoke::run_session());
}

TEST(CxxMcpPackage, TaskTimestamp)
{
    EXPECT_TRUE(cxxmcp_smoke::task_timestamp());
}

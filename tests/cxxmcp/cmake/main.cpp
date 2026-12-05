// SPDX-License-Identifier: MIT

#include "../checks.hpp"
#include <windows.h>

#include <exception>

int main()
{
    const struct {
        const char *name;
        bool (*run)();
    } cases[] = {{"StreamSession", cxxmcp_smoke::run_session}, {"TaskTimestamp", cxxmcp_smoke::task_timestamp}};
    bool passed = true;
    for (const auto &test : cases) {
        bool result = false;
        try {
            result = test.run();
        } catch (const std::exception &error) {
            DbgPrint("%s failed: %s\n", test.name, error.what());
        }
        DbgPrint("NXDK_CASE %s CxxMcp %s 0\n", result ? "PASS" : "FAIL", test.name);
        passed = passed && result;
    }
    DbgPrint("NXDK_RESULT %d 2\n", !passed);
    Sleep(1000);
    return !passed;
}

// SPDX-License-Identifier: MIT

// SPDX-FileCopyrightText: 2019-2022 Stefan Schmidt

#include <nxdk/mount.h>
#include <assert.h>

__cdecl int automount_d_drive(void)
{
    // Preserve an existing D: mapping, such as the DVD drive.
    if (nxIsDriveMounted('D')) {
        return 0;
    }

    // Use the directory containing the running XBE when D: is unassigned.
    bool success = nxMountCurrentXbeDirectory('D');
    assert(success);

    return 0;
}
__attribute__((section(".CRT$XIT"), used)) int(__cdecl *const automount_d_drive_p)(void) = automount_d_drive;

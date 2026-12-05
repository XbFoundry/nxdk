// SPDX-License-Identifier: MIT

// SPDX-FileCopyrightText: 2019-2020 Stefan Schmidt

#ifndef __NXDK_MOUNT_H__
#define __NXDK_MOUNT_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __cplusplus
#include <stdbool.h>
#endif

bool nxIsDriveMounted(char driveLetter);
bool nxMountDrive(char driveLetter, const char *path);

/**
 * Mounts the directory containing the currently running XBE.
 * @param driveLetter Drive letter to mount, without a colon.
 * @return Whether the directory was mounted successfully.
 */
bool nxMountCurrentXbeDirectory(char driveLetter);

bool nxUnmountDrive(char driveLetter);

#ifdef __cplusplus
}
#endif

#endif

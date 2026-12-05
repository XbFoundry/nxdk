// SPDX-License-Identifier: MIT

// SPDX-FileCopyrightText: 2019-2020 Stefan Schmidt
// SPDX-FileCopyrightText: 2020 Kosmas Raptis

#include "mount.h"
#include "path.h"
#include <stdio.h>
#include <string.h>
#include <winbase.h>
#include <winerror.h>
#include <xboxkrnl/xboxkrnl.h>

bool nxIsDriveMounted(char driveLetter)
{
    NTSTATUS status;
    HANDLE handle;
    ANSI_STRING drivePath;
    CHAR drivePathBuffer[7];
    OBJECT_ATTRIBUTES objattr;

    sprintf(drivePathBuffer, "\\??\\%c:", driveLetter);
    RtlInitAnsiString(&drivePath, drivePathBuffer);

    InitializeObjectAttributes(&objattr, &drivePath, OBJ_CASE_INSENSITIVE, NULL, NULL);
    status = NtOpenSymbolicLinkObject(&handle, &objattr);
    if (NT_SUCCESS(status)) {
        NtClose(handle);
        return true;
    }

    return false;
}

bool nxMountDrive(char driveLetter, const char *path)
{
    NTSTATUS status;
    ANSI_STRING drivePath;
    CHAR drivePathBuffer[7];
    ANSI_STRING mountPath;

    sprintf(drivePathBuffer, "\\??\\%c:", driveLetter);
    RtlInitAnsiString(&drivePath, drivePathBuffer);

    RtlInitAnsiString(&mountPath, path);

    status = IoCreateSymbolicLink(&drivePath, &mountPath);
    if (!NT_SUCCESS(status)) {
        SetLastError(RtlNtStatusToDosError(status));
        return false;
    }

    return true;
}

bool nxMountCurrentXbeDirectory(char driveLetter)
{
    // Get the running XBE's NT path and find the last backslash before its file name.
    char path[MAX_PATH];
    nxGetCurrentXbeNtPath(path);
    char *filename = strrchr(path, '\\');
    if (!filename) {
        SetLastError(ERROR_PATH_NOT_FOUND);
        return false;
    }

    // Terminate the path after the final backslash to remove the XBE file name.
    filename[1] = '\0';

    // Mount the resulting directory under the requested drive letter.
    return nxMountDrive(driveLetter, path);
}

bool nxUnmountDrive(char driveLetter)
{
    NTSTATUS status;
    ANSI_STRING drivePath;
    CHAR drivePathBuffer[7];

    sprintf(drivePathBuffer, "\\??\\%c:", driveLetter);
    RtlInitAnsiString(&drivePath, drivePathBuffer);

    status = IoDeleteSymbolicLink(&drivePath);
    if (!NT_SUCCESS(status)) {
        SetLastError(RtlNtStatusToDosError(status));
        return false;
    }

    return true;
}

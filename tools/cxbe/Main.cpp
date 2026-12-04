// This file is part of Cxbe
// SPDX-License-Identifier: GPL-2.0-or-later

// SPDX-FileCopyrightText: 2002-2003 Aaron Robinson <caustik@caustik.com>
// SPDX-FileCopyrightText: 2019 Jannik Vogel
// SPDX-FileCopyrightText: 2021 Stefan Schmidt

#include "Common.h"
#include "Exe.h"
#include "Xbe.h"

#include <algorithm>
#include <iterator>
#include <stdlib.h>
#include <string.h>

namespace
{
constexpr uint32 officialTitleIds[] = {
#include "official-title-ids.inc"
};

constexpr uint32 homebrewTitleIds[] = {
#include "homebrew-title-ids.inc"
};

// Parse the certificate ID and report which catalog owns an occupied value.
const char *ParseTitleId(const char *value, uint32 &titleId)
{
    if(value[0] == '\0')
        return "TITLEID is required";

    const char *digits = value;
    if(value[0] == '0' && (value[1] == 'x' || value[1] == 'X'))
        digits += 2;
    if(strspn(digits, "0123456789abcdefABCDEF") != 8 || digits[8] != '\0')
        return "TITLEID must contain eight hexadecimal digits (optionally prefixed with 0x)";

    titleId = static_cast<uint32>(strtoul(digits, nullptr, 16));
    if(titleId == 0)
        return "TITLEID 00000000 is reserved";
    if(std::find(std::begin(officialTitleIds), std::end(officialTitleIds), titleId) !=
       std::end(officialTitleIds))
        return "TITLEID is already used by an official Xbox title";
    if(std::find(std::begin(homebrewTitleIds), std::end(homebrewTitleIds), titleId) !=
       std::end(homebrewTitleIds))
        return "TITLEID is already used by Xbox homebrew";
    return nullptr;
}
} // namespace

// program entry point
int main(int argc, char *argv[])
{
    char szErrorMessage[ERROR_LEN + 1] = { 0 };
    char szExeFilename[OPTION_LEN + 1] = { 0 };
    char szXbeFilename[OPTION_LEN + 1] = { 0 };
    char szDumpFilename[OPTION_LEN + 1] = { 0 };
    char szXbeTitle[OPTION_LEN + 1] = "Untitled";
    char szTitleId[OPTION_LEN + 1] = { 0 };
    char szMode[OPTION_LEN + 1] = "retail";
    char szLogo[OPTION_LEN + 1] = "";
    char szDebugPath[OPTION_LEN + 1] = "";
    bool bRetail;
    uint32 titleId = 0;

    const char *program = argv[0];
    const char *program_desc = "CXBE EXE to XBE (win32 to Xbox) Relinker (Version: " VERSION ")";
    Option options[] = {
        { szExeFilename, NULL, "exefile" },         { szXbeFilename, "OUT", "filename" },
        { szDumpFilename, "DUMPINFO", "filename" }, { szXbeTitle, "TITLE", "title" },
        { szMode, "MODE", "{debug|retail}" },       { szLogo, "LOGO", "filename" },
        { szDebugPath, "DEBUGPATH", "path" },       { szTitleId, "TITLEID", "hexadecimal ID (required)" },
        { NULL }
    };

    if(ParseOptions(argv, argc, options, szErrorMessage))
    {
        goto cleanup;
    }

    if(CompareString(szMode, "RETAIL"))
        bRetail = true;
    else if(CompareString(szMode, "DEBUG"))
        bRetail = false;
    else
    {
        strncpy(szErrorMessage, "invalid MODE", ERROR_LEN);
        goto cleanup;
    }

    if(strlen(szXbeTitle) > 40)
    {
        printf("WARNING: Title too long, trimming\n");
        szXbeTitle[40] = '\0';
    }

    // verify we received the required parameters
    if(szExeFilename[0] == '\0')
    {
        ShowUsage(program, program_desc, options);
        return 1;
    }

    if(const char *titleIdError = ParseTitleId(szTitleId, titleId))
    {
        snprintf(szErrorMessage, ERROR_LEN, "%s (supplied: %.32s)", titleIdError, szTitleId);
        goto cleanup;
    }

    // if we don't have an Xbe filename, generate one from szExeFilename
    if(szXbeFilename[0] == '\0')
    {
        if(GenerateFilename(szXbeFilename, ".xbe", szExeFilename, ".exe"))
        {
            strncpy(szErrorMessage, "Unable to generate Exe Path", ERROR_LEN);
            goto cleanup;
        }
    }

    // open and convert Exe file
    {
        Exe *ExeFile = new Exe(szExeFilename);

        if(ExeFile->GetError() != 0)
        {
            strncpy(szErrorMessage, ExeFile->GetError(), ERROR_LEN);
            goto cleanup;
        }

        std::vector<uint08> logo;
        std::vector<uint08> *LogoPtr = nullptr;
        if(szLogo[0] != '\0')
        {
            logo = pgmToLogoBitmap(szLogo);
            logo = Xbe::ImageToLogoBitmap(logo);
            LogoPtr = &logo;
        }

        Xbe *XbeFile = new Xbe(ExeFile, szXbeTitle, titleId, bRetail, LogoPtr, szDebugPath);

        if(XbeFile->GetError() != 0)
        {
            strncpy(szErrorMessage, XbeFile->GetError(), ERROR_LEN);
            goto cleanup;
        }

        if(szDumpFilename[0] != 0)
        {
            FILE *outfile = fopen(szDumpFilename, "wt");
            XbeFile->DumpInformation(outfile);
            fclose(outfile);

            if(XbeFile->GetError() != 0)
            {
                if(XbeFile->IsFatal())
                {
                    strncpy(szErrorMessage, XbeFile->GetError(), ERROR_LEN);
                    goto cleanup;
                }
                else
                {
                    printf("DUMPINFO -> Warning: %s\n", XbeFile->GetError());
                    XbeFile->ClearError();
                }
            }
        }

        XbeFile->Export(szXbeFilename);

        if(XbeFile->GetError() != 0)
        {
            strncpy(szErrorMessage, XbeFile->GetError(), ERROR_LEN);
            goto cleanup;
        }
    }

cleanup:

    if(szErrorMessage[0] != 0)
    {
        ShowUsage(program, program_desc, options);

        printf("\n");
        fprintf(stderr, " *  Error : %s\n", szErrorMessage);

        return 1;
    }

    return 0;
}

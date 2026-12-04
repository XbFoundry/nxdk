// This file is part of Cxbe
// SPDX-License-Identifier: GPL-2.0-or-later

// SPDX-FileCopyrightText: 2002-2003 Aaron Robinson <caustik@caustik.com>
// SPDX-FileCopyrightText: 2019 Jannik Vogel
// SPDX-FileCopyrightText: 2021 Stefan Schmidt

#include "Common.h"
#include "Exe.h"
#include "Xbe.h"

#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
enum class TitleCategory
{
    Official,
    Homebrew
};

struct KnownTitle
{
    const char *name;
    TitleCategory category;
};

const std::unordered_map<uint32, std::vector<KnownTitle>> knownTitleIds = {
#include "title-ids.inc"
};

// Validate the ID and let a recorded title keep its ID across releases.
std::string ParseTitleId(const char *value, const char *titleName, uint32 &titleId)
{
    const char *digits = value;
    if(value[0] == '0' && (value[1] == 'x' || value[1] == 'X'))
        digits += 2;
    if(strspn(digits, "0123456789abcdefABCDEF") != 8 || digits[8] != '\0')
        return "TITLEID must contain eight hexadecimal digits (optionally prefixed with 0x)";

    titleId = static_cast<uint32>(strtoul(digits, nullptr, 16));
    if(titleId == 0)
        return "TITLEID 00000000 is reserved";
    const auto found = knownTitleIds.find(titleId);
    if(found == knownTitleIds.end())
        return {};
    for(const auto &title : found->second)
    {
        if(strcmp(title.name, titleName) == 0)
            return {};
    }

    const auto &first = found->second.front();
    const char *description =
        first.category == TitleCategory::Official ? "an official Xbox title" : "Xbox homebrew";
    return std::string("TITLEID is already used by ") + description + " (" + first.name + ")";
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
    bool titleIdProvided = false;
    uint32 titleId = 0xFFFF0002;

    const char *program = argv[0];
    const char *program_desc = "CXBE EXE to XBE (win32 to Xbox) Relinker (Version: " VERSION ")";
    Option options[] = { { szExeFilename, NULL, "exefile" },
                         { szXbeFilename, "OUT", "filename" },
                         { szDumpFilename, "DUMPINFO", "filename" },
                         { szXbeTitle, "TITLE", "title" },
                         { szMode, "MODE", "{debug|retail}" },
                         { szLogo, "LOGO", "filename" },
                         { szDebugPath, "DEBUGPATH", "path" },
                         { szTitleId, "TITLEID", "hexadecimal ID", &titleIdProvided },
                         { NULL } };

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

    // verify we received the required parameters
    if(szExeFilename[0] == '\0')
    {
        ShowUsage(program, program_desc, options);
        return 1;
    }

    if(titleIdProvided)
    {
        const auto titleIdError = ParseTitleId(szTitleId, szXbeTitle, titleId);
        if(!titleIdError.empty())
        {
            snprintf(szErrorMessage, ERROR_LEN, "%.180s (supplied: %.32s)", titleIdError.c_str(),
                     szTitleId);
            goto cleanup;
        }
    }

    if(strlen(szXbeTitle) > 40)
    {
        printf("WARNING: Title too long, trimming\n");
        szXbeTitle[40] = '\0';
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

// SPDX-License-Identifier: MIT

#include "token.hpp"
#include "files.hpp"
#include "http.hpp"

#include <nxdk/jitterentropy.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>

#include <string_view>

static constexpr char TOKEN_PATH[] = MCP_HOME "\\token.txt";
static constexpr char TOKEN_TEMP_PATH[] = MCP_HOME "\\token.tmp";

static bool save_token(const std::string &token)
{
    HANDLE file = CreateFileA(TOKEN_TEMP_PATH, GENERIC_WRITE | DELETE, 0, nullptr,
                              CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }

    FILE_RENAME_INFORMATION rename{};
    rename.ReplaceIfExists = TRUE;
    rename.RootDirectory = ObDosDevicesDirectory();
    RtlInitAnsiString(&rename.FileName, TOKEN_PATH);

    DWORD written = 0;
    IO_STATUS_BLOCK status;
    // Rename the complete file in place before changing the live credential.
    const bool saved = WriteFile(file, token.data(), token.size(), &written, nullptr) &&
                       written == token.size() &&
                       NT_SUCCESS(NtSetInformationFile(file, &status, &rename, sizeof(rename), FileRenameInformation));
    CloseHandle(file);
    if (!saved) {
        DeleteFileA(TOKEN_TEMP_PATH);
    }
    return saved;
}

const char *regenerate_token(std::string &token)
{
    unsigned char entropy[32];
    if (nxJitterEntropy(entropy, sizeof(entropy)) != 0) {
        return "Random source unavailable. See the sample README.";
    }

    char encoded[(sizeof(entropy) + 2) / 3 * 4 + 1];
    encode_base64(entropy, sizeof(entropy), encoded);
    for (char &c : encoded) {
        if (c == '+') {
            c = '-';
        } else if (c == '/') {
            c = '_';
        } else if (c == '=') {
            c = '\0';
        }
    }
    std::string replacement(encoded);
    if (!save_token(replacement)) {
        return "Could not save the new bearer token.";
    }
    token.swap(replacement);
    return nullptr;
}

const char *load_or_create_token(std::string &token)
{
    HANDLE file = CreateFileA(TOKEN_PATH, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) {
            return regenerate_token(token);
        }
        return "Could not open the saved bearer token.";
    }

    char input[132];
    DWORD length = 0;
    const bool read = ReadFile(file, input, sizeof(input), &length, nullptr);
    CloseHandle(file);
    if (!read) {
        return "Could not read the saved bearer token.";
    }
    std::string_view saved(input, length);
    while (!saved.empty() && (saved.back() == '\r' || saved.back() == '\n')) {
        saved.remove_suffix(1);
    }
    if (length == sizeof(input) || !valid_bearer_token(saved)) {
        return "The saved bearer token is invalid.";
    }
    token.assign(saved);
    return nullptr;
}

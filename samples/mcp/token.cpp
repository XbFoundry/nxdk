// SPDX-License-Identifier: MIT

#include "token.hpp"
#include "files.hpp"

#include <nxdk/jitterentropy.h>
#include <openssl/crypto.h>
#include <openssl/sha.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>

#include <algorithm>

static constexpr char VERIFIER_PATH[] = MCP_HOME "\\token.txt";
static constexpr char PENDING_VERIFIER_PATH[] = MCP_HOME "\\token.tmp";
static constexpr std::string_view VERIFIER_PREFIX = "sha256-v1:";

static bool valid_bearer_token(std::string_view token)
{
    return token.size() >= 32 && token.size() <= 128 &&
           token.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == std::string_view::npos;
}

void discard_token(std::string &token)
{
    OPENSSL_cleanse(token.data(), token.size());
    token.clear();
}

static bool save_verifier(const std::string &record)
{
    HANDLE file = CreateFileA(PENDING_VERIFIER_PATH, GENERIC_WRITE | DELETE, 0, nullptr,
                              CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }

    FILE_RENAME_INFORMATION rename{};
    rename.ReplaceIfExists = TRUE;
    rename.RootDirectory = ObDosDevicesDirectory();
    RtlInitAnsiString(&rename.FileName, VERIFIER_PATH);

    DWORD written = 0;
    IO_STATUS_BLOCK status;
    // Rename the complete file in place before changing the live credential.
    const bool saved = WriteFile(file, record.data(), record.size(), &written, nullptr) &&
                       written == record.size() &&
                       NT_SUCCESS(NtSetInformationFile(file, &status, &rename, sizeof(rename), FileRenameInformation));
    CloseHandle(file);
    if (!saved) {
        DeleteFileA(PENDING_VERIFIER_PATH);
    }
    return saved;
}

bool BearerToken::derive(std::string_view candidate, const Record &record, unsigned char *digest)
{
    static_assert(DIGEST_SIZE == SHA256_DIGEST_LENGTH);
    unsigned char input[SALT_SIZE + 128];
    std::copy_n(record.begin(), SALT_SIZE, input);
    std::copy(candidate.begin(), candidate.end(), input + SALT_SIZE);
    const bool hashed = SHA256(input, SALT_SIZE + candidate.size(), digest) != nullptr;
    OPENSSL_cleanse(input, sizeof(input));
    return hashed;
}

bool BearerToken::matches(std::string_view candidate) const
{
    unsigned char digest[DIGEST_SIZE];
    return configured_ && valid_bearer_token(candidate) && derive(candidate, verifier_, digest) &&
           CRYPTO_memcmp(digest, verifier_.data() + SALT_SIZE, DIGEST_SIZE) == 0;
}

const char *BearerToken::install(Record &replacement, std::string_view candidate)
{
    if (!derive(candidate, replacement, replacement.data() + SALT_SIZE)) {
        return "Could not hash the bearer token.";
    }
    char encoded[(SALT_SIZE + DIGEST_SIZE + 2) / 3 * 4 + 1];
    encode_base64(replacement.data(), replacement.size(), encoded);
    std::string file(VERIFIER_PREFIX);
    file += encoded;
    if (!save_verifier(file)) {
        return "Could not save the new token verifier.";
    }
    verifier_ = replacement;
    configured_ = true;
    return nullptr;
}

const char *BearerToken::regenerate(std::string &issued)
{
    // Draw the salt and the token from distinct bytes of the entropy request.
    Record replacement;
    if (nxJitterEntropy(replacement.data(), replacement.size()) != 0) {
        return "Random source unavailable. See the sample README.";
    }

    char encoded[(DIGEST_SIZE + 2) / 3 * 4 + 1];
    encode_base64(replacement.data() + SALT_SIZE, DIGEST_SIZE, encoded);
    for (char &c : encoded) {
        if (c == '+') {
            c = '-';
        } else if (c == '/') {
            c = '_';
        } else if (c == '=') {
            c = '\0';
        }
    }
    OPENSSL_cleanse(replacement.data() + SALT_SIZE, DIGEST_SIZE);
    const char *error = install(replacement, encoded);
    if (!error) {
        discard_token(issued);
        issued.assign(encoded);
    }
    OPENSSL_cleanse(encoded, sizeof(encoded));
    return error;
}

const char *BearerToken::load_or_create(std::string &issued)
{
    HANDLE file = CreateFileA(VERIFIER_PATH, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) {
            return regenerate(issued);
        }
        return "Could not open the saved bearer token.";
    }

    char input[132];
    DWORD length = 0;
    const bool read = ReadFile(file, input, sizeof(input), &length, nullptr);
    CloseHandle(file);
    if (!read) {
        OPENSSL_cleanse(input, sizeof(input));
        return "Could not read the saved bearer token.";
    }
    if (length == sizeof(input)) {
        OPENSSL_cleanse(input, sizeof(input));
        return "The saved token verifier is invalid.";
    }
    std::string_view saved(input, length);
    while (!saved.empty() && (saved.back() == '\r' || saved.back() == '\n')) {
        saved.remove_suffix(1);
    }
    const char *error = "The saved token verifier is invalid.";
    if (saved.substr(0, VERIFIER_PREFIX.size()) == VERIFIER_PREFIX) {
        saved.remove_prefix(VERIFIER_PREFIX.size());
        DWORD decoded = 0;
        if (decode_base64(saved, verifier_.data(), verifier_.size(), &decoded) && decoded == verifier_.size()) {
            configured_ = true;
            error = nullptr;
        }
    } else if (valid_bearer_token(saved)) {
        Record replacement{};
        if (nxJitterEntropy(replacement.data(), SALT_SIZE) == 0) {
            error = install(replacement, saved);
        } else {
            error = "Could not migrate the legacy token. See the README.";
        }
    }
    OPENSSL_cleanse(input, sizeof(input));
    return error;
}

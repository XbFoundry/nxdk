// SPDX-License-Identifier: MIT

#include "files.hpp"

#include <stdio.h>
#include <string.h>

#include <memory>
#include <string_view>
#include <utility>

#define READY_FILE "\\@ready"

static const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static void encode_base64(const unsigned char *input, size_t length, char *output)
{
    while (length) {
        size_t count = length < 3 ? length : 3;
        unsigned int value = (unsigned int)input[0] << 16;
        value |= count > 1 ? (unsigned int)input[1] << 8 : 0;
        value |= count > 2 ? input[2] : 0;
        *output++ = base64[value >> 18];
        *output++ = base64[(value >> 12) & 63];
        *output++ = count > 1 ? base64[(value >> 6) & 63] : '=';
        *output++ = count > 2 ? base64[value & 63] : '=';
        input += count;
        length -= count;
    }
    *output = '\0';
}

static bool decode_base64(std::string_view input, unsigned char *output, DWORD *length)
{
    size_t size = input.size();
    *length = 0;
    if (size % 4 != 0) {
        return false;
    }
    for (size_t i = 0; i < size; i += 4) {
        unsigned int value = 0;
        unsigned int padding = 0;
        for (unsigned int j = 0; j < 4; ++j) {
            char c = input[i + j];
            value <<= 6;
            if (c == '=' && j >= 2 && i + 4 == size) {
                ++padding;
                continue;
            }
            const char *digit = strchr(base64, c);
            if (!digit || padding) {
                return false;
            }
            value |= digit - base64;
        }
        if (*length + 3 - padding > FILE_CHUNK || (value & ((1u << (padding * 8)) - 1))) {
            return false;
        }
        for (unsigned int j = 0; j < 3 - padding; ++j) {
            output[(*length)++] = value >> (16 - j * 8);
        }
    }
    return true;
}

static bool is_directory(DWORD attributes)
{
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool ensure_directory(const char *path)
{
    return CreateDirectoryA(path, NULL) || is_directory(GetFileAttributesA(path));
}

/* Only portable FATX names and forward slash separators are accepted from clients. */
static bool path_segment(std::string_view name)
{
    if (name.empty() || name.size() > 42 || name.front() == ' ' || name.back() == '.' || name.back() == ' ') {
        return false;
    }
    for (char c : name) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '-' || c == '_' || c == '.' || c == ' ' || c == '(' || c == ')')) {
            return false;
        }
    }
    return true;
}

static bool rooted_path(char (&path)[MAX_PATH], std::string_view root, std::string_view relative)
{
    size_t length = root.size();
    if (length >= sizeof(path)) {
        return false;
    }
    memcpy(path, root.data(), length);
    while (!relative.empty()) {
        size_t slash = relative.find('/');
        auto segment = relative.substr(0, slash);
        if (!path_segment(segment) || segment.size() >= sizeof(path) - length - 1) {
            return false;
        }
        path[length++] = '\\';
        memcpy(path + length, segment.data(), segment.size());
        length += segment.size();
        if (slash == std::string_view::npos) {
            break;
        }
        relative.remove_prefix(slash + 1);
        if (relative.empty()) {
            return false;
        }
    }
    path[length] = '\0';
    return true;
}

ToolResult structured(Json value)
{
    auto result = ToolResult::text(value.dump());
    result.structured_content = std::move(value);
    return result;
}

static bool read_string(const Json &args, const char *name, std::string_view &value)
{
    const auto field = args.find(name);
    if (field == args.end() || !field->is_string()) {
        return false;
    }
    const auto &text = field->get_ref<const std::string &>();
    if (text.find('\0') != std::string::npos) {
        return false;
    }
    value = text;
    return true;
}

static bool read_uint32(const Json &args, const char *name, uint32_t *value)
{
    const auto field = args.find(name);
    if (field == args.end() || !field->is_number_unsigned()) {
        return false;
    }
    auto number = field->get<uint64_t>();
    if (number > UINT32_MAX) {
        return false;
    }
    *value = static_cast<uint32_t>(number);
    return true;
}

static const char *get_root(const Json &args)
{
    std::string_view name;
    if (!read_string(args, "root", name)) {
        return NULL;
    }
    if (name == "apps") {
        return MCP_APPS;
    }
    if (name == "logs") {
        return MCP_LOGS;
    }
    if (name == "saves") {
        return "E:\\UDATA";
    }
    if (name == "title_data") {
        return "E:\\TDATA";
    }
    return NULL;
}

static bool get_path(const Json &args, const char *root, char (&path)[MAX_PATH], bool required)
{
    std::string_view relative;
    if ((required || args.contains("path")) &&
        (!read_string(args, "path", relative) || (required && relative.empty()))) {
        return false;
    }
    return root && rooted_path(path, root, relative);
}

static bool get_offset(const Json &args, uint32_t *offset)
{
    *offset = 0;
    return !args.contains("offset") || read_uint32(args, "offset", offset);
}

ToolResult list_files(const Json &args, AppContext &)
{
    enum { ENTRIES_PER_PAGE = 32 };
    char path[MAX_PATH];
    uint32_t offset;
    if (!get_path(args, get_root(args), path, false) || !get_offset(args, &offset)) {
        return ToolResult::error_text("Use a valid root, relative FATX path and nonnegative offset.");
    }
    if (!is_directory(GetFileAttributesA(path))) {
        return ToolResult::error_text("Directory does not exist.");
    }
    constexpr char pattern[] = "\\*";
    auto *end = static_cast<char *>(memchr(path, '\0', sizeof(path)));
    if (!end || sizeof(pattern) > sizeof(path) - static_cast<size_t>(end - path)) {
        return ToolResult::error_text("Directory path is too long.");
    }
    memcpy(end, pattern, sizeof(pattern));
    WIN32_FIND_DATAA entry;
    HANDLE search = FindFirstFileA(path, &entry);
    if (search == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_NO_MORE_FILES) {
            return structured({{"entries", Json::array()}, {"next_offset", nullptr}});
        }
        return ToolResult::error_text("Could not list the directory.");
    }
    const std::unique_ptr<void, decltype(&FindClose)> close_search(search, FindClose);
    Json entries = Json::array();
    uint32_t index = 0;
    bool more = false;
    do {
        const char *name = entry.cFileName;
        const auto *name_end = static_cast<const char *>(memchr(name, '\0', sizeof(entry.cFileName)));
        if (!name_end || !path_segment(std::string_view(name, name_end - name))) {
            continue;
        }
        if (index++ < offset) {
            continue;
        }
        if (entries.size() == ENTRIES_PER_PAGE) {
            more = true;
            break;
        }
        uint64_t size = (static_cast<uint64_t>(entry.nFileSizeHigh) << 32) | entry.nFileSizeLow;
        entries.push_back({{"name", name}, {"directory", is_directory(entry.dwFileAttributes)}, {"size", size}});
    } while (FindNextFileA(search, &entry));
    if (!more && GetLastError() != ERROR_NO_MORE_FILES) {
        return ToolResult::error_text("Could not finish listing the directory.");
    }
    Json next_offset = more ? Json(offset + entries.size()) : Json(nullptr);
    return structured({{"entries", std::move(entries)}, {"next_offset", next_offset}});
}

static bool seek_to(HANDLE file, uint32_t offset)
{
    LARGE_INTEGER position;
    position.QuadPart = offset;
    return SetFilePointerEx(file, position, NULL, FILE_BEGIN);
}

static HANDLE open_read(const char *path)
{
    return CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

ToolResult read_file(const Json &args, AppContext &app)
{
    char path[MAX_PATH];
    uint32_t offset;
    if (!get_path(args, get_root(args), path, true) || !get_offset(args, &offset)) {
        return ToolResult::error_text("Use a valid root, relative file path and nonnegative offset.");
    }
    HANDLE file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return ToolResult::error_text("Could not open the file for reading.");
    }
    LARGE_INTEGER size;
    DWORD count = 0;
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart <= UINT32_MAX && offset <= size.QuadPart &&
              seek_to(file, offset);
    if (ok && offset < size.QuadPart) {
        DWORD remaining = (DWORD)(size.QuadPart - offset);
        ok = ReadFile(file, app.chunk, remaining < FILE_CHUNK ? remaining : FILE_CHUNK, &count, NULL) && count;
    }
    CloseHandle(file);
    if (!ok) {
        return ToolResult::error_text("Could not read the file at that offset.");
    }
    encode_base64(app.chunk, count, app.encoded);
    return structured({{"data", app.encoded},
                       {"next_offset", offset + count},
                       {"size", static_cast<uint32_t>(size.QuadPart)},
                       {"eof", offset + count == size.QuadPart}});
}

ToolResult tail_log(const Json &args, AppContext &app)
{
    char path[MAX_PATH];
    HANDLE file = get_path(args, MCP_LOGS, path, true) ? open_read(path) : INVALID_HANDLE_VALUE;
    if (file == INVALID_HANDLE_VALUE) {
        return ToolResult::error_text("Could not open that log under the logs root.");
    }
    LARGE_INTEGER size;
    DWORD count = 0;
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart <= UINT32_MAX;
    if (ok && size.QuadPart > 0) {
        DWORD length = size.QuadPart > FILE_CHUNK ? FILE_CHUNK : (DWORD)size.QuadPart;
        ok = seek_to(file, (uint32_t)size.QuadPart - length) && ReadFile(file, app.encoded, length, &count, NULL);
    }
    CloseHandle(file);
    if (!ok) {
        return ToolResult::error_text("Could not read the log.");
    }
    for (DWORD i = 0; i < count; ++i) {
        if (!app.encoded[i]) {
            app.encoded[i] = '?';
        }
    }
    app.encoded[count] = '\0';
    // A log can start mid-codepoint when only its tail is read.
    const auto escaped = Json(app.encoded).dump(-1, ' ', false, Json::error_handler_t::replace);
    return ToolResult::text(Json::parse(escaped).get<std::string>());
}

static bool deployment(const Json &args, char (&folder)[MAX_PATH])
{
    std::string_view name;
    return read_string(args, "app", name) && path_segment(name) &&
           rooted_path(folder, MCP_APPS, name);
}

static bool installed(const char *folder)
{
    char marker[MAX_PATH];
    snprintf(marker, sizeof(marker), "%s" READY_FILE, folder);
    DWORD attributes = GetFileAttributesA(marker);
    return attributes != INVALID_FILE_ATTRIBUTES && !is_directory(attributes);
}

static bool create_parents(char *path, size_t start)
{
    for (char *slash = strchr(path + start, '\\'); slash; slash = strchr(slash + 1, '\\')) {
        *slash = '\0';
        bool ok = ensure_directory(path);
        *slash = '\\';
        if (!ok) {
            return false;
        }
    }
    return true;
}

static bool append_or_retry(HANDLE file, AppContext &app, uint32_t offset, uint32_t expected_size, DWORD count)
{
    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size) || offset > size.QuadPart || size.QuadPart > expected_size ||
        !seek_to(file, offset)) {
        return false;
    }
    if (count == 0) {
        return size.QuadPart == 0;
    }
    DWORD transferred = 0;
    if (offset < size.QuadPart) {
        /* Use the encoding buffer for readback after its original contents were decoded. */
        return count <= size.QuadPart - offset && ReadFile(file, app.encoded, count, &transferred, NULL) &&
               transferred == count && memcmp(app.encoded, app.chunk, count) == 0;
    }
    if (!WriteFile(file, app.chunk, count, &transferred, NULL) || transferred != count) {
        if (seek_to(file, offset)) {
            SetEndOfFile(file);
        }
        return false;
    }
    return true;
}

ToolResult upload_file(const Json &args, AppContext &app)
{
    char folder[MAX_PATH];
    char path[MAX_PATH];
    uint32_t offset;
    uint32_t size;
    DWORD count;
    std::string_view data;
    if (!deployment(args, folder) || !get_path(args, folder, path, true) ||
        !read_uint32(args, "offset", &offset) ||
        !read_uint32(args, "size", &size) || offset > size ||
        !read_string(args, "data", data) || data.size() >= BASE64_CAPACITY ||
        !decode_base64(data, app.chunk, &count) || count > size - offset || (!count && size)) {
        return ToolResult::error_text("Use a valid deployment name, relative FATX file path, offset and base64 chunk.");
    }
    if (installed(folder)) {
        return ToolResult::error_text("This deployment is ready. Choose a new name to upload another build.");
    }
    const auto *folder_end = static_cast<const char *>(memchr(folder, '\0', sizeof(folder)));
    if (!folder_end || !create_parents(path, folder_end - folder)) {
        return ToolResult::error_text("Could not create the deployment folders.");
    }
    HANDLE file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, offset ? OPEN_EXISTING : OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return ToolResult::error_text("Could not open the deployment file.");
    }
    bool ok = append_or_retry(file, app, offset, size, count);
    if (!CloseHandle(file) || !ok) {
        return ToolResult::error_text("Write failed or the chunk does not match the existing file. Check offset and free space.");
    }
    return structured({{"next_offset", offset + count}});
}

static bool get_xbe_path(const char *folder, char path[MAX_PATH])
{
    snprintf(path, MAX_PATH, "%s\\default.xbe", folder);
    HANDLE file = open_read(path);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    char magic[4];
    DWORD count;
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart >= 0x178 &&
              ReadFile(file, magic, sizeof(magic), &count, NULL) &&
              count == sizeof(magic) && memcmp(magic, "XBEH", sizeof(magic)) == 0;
    CloseHandle(file);
    return ok;
}

ToolResult finish_install(const Json &args, AppContext &)
{
    char folder[MAX_PATH];
    char path[MAX_PATH];
    if (!deployment(args, folder) || !get_xbe_path(folder, path)) {
        return ToolResult::error_text("Upload default.xbe and its assets before finishing the installation.");
    }
    snprintf(path, sizeof(path), "%s" READY_FILE, folder);
    HANDLE marker = CreateFileA(path, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (marker == INVALID_HANDLE_VALUE || !CloseHandle(marker)) {
        return ToolResult::error_text("Could not mark the deployment ready.");
    }
    return structured({{"ready", true}});
}

ToolResult launch_app(const Json &args, AppContext &app)
{
    char folder[MAX_PATH];
    char path[MAX_PATH]{};
    if (!deployment(args, folder) || !installed(folder) || !get_xbe_path(folder, path)) {
        return ToolResult::error_text("Launch requires a finished deployment with default.xbe.");
    }
    memcpy(app.launch_path, path, sizeof(path));
    return structured({{"launch_requested", true}});
}

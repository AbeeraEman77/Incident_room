#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <zlib.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr int kResourcePayloadId = 101;
constexpr char kMagic[8] = {'I', 'R', 'B', 'D', 'L', '0', '0', '1'};

void showError(const std::wstring &message)
{
    MessageBoxW(nullptr, message.c_str(), L"Incident Room", MB_OK | MB_ICONERROR);
}

std::wstring utf8ToWide(const std::string &utf8)
{
    if (utf8.empty()) {
        return {};
    }
    const int needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                           utf8.data(), static_cast<int>(utf8.size()),
                                           nullptr, 0);
    if (needed <= 0) {
        return {};
    }
    std::wstring wide(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                        utf8.data(), static_cast<int>(utf8.size()),
                        wide.data(), needed);
    return wide;
}

bool fileExists(const std::wstring &path)
{
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool createDirectoriesRecursive(const std::wstring &dirPath)
{
    if (dirPath.empty()) {
        return false;
    }
    const DWORD attrs = GetFileAttributesW(dirPath.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) {
        return (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    const size_t slash = dirPath.find_last_of(L"\\/");
    if (slash != std::wstring::npos && slash > 0) {
        // Skip drive root like "C:"
        if (!(slash == 2 && dirPath[1] == L':')) {
            if (!createDirectoriesRecursive(dirPath.substr(0, slash))) {
                return false;
            }
        }
    }
    if (CreateDirectoryW(dirPath.c_str(), nullptr)) {
        return true;
    }
    return GetLastError() == ERROR_ALREADY_EXISTS;
}

bool isSafeRelativePath(const std::string &rel)
{
    if (rel.empty() || rel[0] == '/' || rel[0] == '\\') {
        return false;
    }
    if (rel.size() >= 2 && rel[1] == ':') {
        return false;
    }
    if (rel.find("..") != std::string::npos) {
        return false;
    }
    return true;
}

std::wstring getLocalAppDataDir()
{
    wchar_t path[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path))) {
        return std::wstring(path);
    }
    wchar_t tempPath[MAX_PATH] = {};
    const DWORD len = GetTempPathW(MAX_PATH, tempPath);
    if (len > 0 && len < MAX_PATH) {
        std::wstring res(tempPath, len);
        while (!res.empty() && (res.back() == L'\\' || res.back() == L'/')) {
            res.pop_back();
        }
        return res;
    }
    return {};
}

std::wstring hexTag(uint64_t value)
{
    wchar_t buf[17] = {};
    wsprintfW(buf, L"%08x%08x",
              static_cast<unsigned int>((value >> 32) & 0xFFFFFFFFu),
              static_cast<unsigned int>(value & 0xFFFFFFFFu));
    return std::wstring(buf);
}

template <typename T>
bool readVal(const uint8_t *base, size_t totalSize, size_t &offset, T &out)
{
    if (offset + sizeof(T) > totalSize) {
        return false;
    }
    std::memcpy(&out, base + offset, sizeof(T));
    offset += sizeof(T);
    return true;
}

bool writeAllToFile(const std::wstring &path, const uint8_t *data, size_t size)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }
    size_t writtenTotal = 0;
    while (writtenTotal < size) {
        const size_t remaining = size - writtenTotal;
        const DWORD chunk = remaining > 0x40000000u ? 0x40000000u : static_cast<DWORD>(remaining);
        DWORD writtenNow = 0;
        if (!WriteFile(hFile, data + writtenTotal, chunk, &writtenNow, nullptr) || writtenNow == 0) {
            CloseHandle(hFile);
            return false;
        }
        writtenTotal += writtenNow;
    }
    CloseHandle(hFile);
    return true;
}

bool extractPayload(const uint8_t *data,
                    size_t size,
                    const std::wstring &runtimeDir,
                    std::wstring &outError)
{
    size_t offset = 8; // after magic
    uint64_t tag = 0;
    uint32_t fileCount = 0;
    if (!readVal(data, size, offset, tag) || !readVal(data, size, offset, fileCount)) {
        outError = L"Embedded runtime header is truncated.";
        return false;
    }

    if (!createDirectoriesRecursive(runtimeDir)) {
        outError = L"Failed to create runtime cache directory:\n" + runtimeDir;
        return false;
    }

    for (uint32_t i = 0; i < fileCount; ++i) {
        uint16_t pathLen = 0;
        if (!readVal(data, size, offset, pathLen) || offset + pathLen > size) {
            outError = L"Corrupted file path entry in embedded runtime.";
            return false;
        }
        std::string relUtf8(reinterpret_cast<const char *>(data + offset), pathLen);
        offset += pathLen;

        if (!isSafeRelativePath(relUtf8)) {
            outError = L"Unsafe relative path in embedded runtime.";
            return false;
        }

        uint64_t rawSize = 0;
        uint64_t compSize = 0;
        if (!readVal(data, size, offset, rawSize) || !readVal(data, size, offset, compSize)) {
            outError = L"Corrupted file size metadata in embedded runtime.";
            return false;
        }
        if (offset + compSize > size) {
            outError = L"Truncated compressed payload in embedded runtime.";
            return false;
        }

        std::wstring relWide = utf8ToWide(relUtf8);
        if (relWide.empty()) {
            outError = L"Invalid UTF-8 path in embedded runtime.";
            return false;
        }
        for (wchar_t &ch : relWide) {
            if (ch == L'/') {
                ch = L'\\';
            }
        }

        const std::wstring destPath = runtimeDir + L"\\" + relWide;
        const size_t lastSlash = destPath.find_last_of(L'\\');
        if (lastSlash != std::wstring::npos) {
            if (!createDirectoriesRecursive(destPath.substr(0, lastSlash))) {
                outError = L"Failed to create directory for:\n" + destPath;
                return false;
            }
        }

        std::vector<uint8_t> rawBuf(static_cast<size_t>(rawSize));
        if (rawSize > 0) {
            uLongf destLen = static_cast<uLongf>(rawSize);
            const int zrc = uncompress(rawBuf.data(), &destLen,
                                       data + offset, static_cast<uLong>(compSize));
            if (zrc != Z_OK || destLen != rawSize) {
                outError = L"Failed to decompress embedded file:\n" + destPath;
                return false;
            }
        }
        offset += static_cast<size_t>(compSize);

        if (!writeAllToFile(destPath, rawBuf.data(), rawBuf.size())) {
            outError = L"Failed to write file:\n" + destPath;
            return false;
        }
    }

    const std::string tagBytes = "ready\n";
    const std::wstring sentinelPath = runtimeDir + L"\\.ready";
    if (!writeAllToFile(sentinelPath,
                        reinterpret_cast<const uint8_t *>(tagBytes.data()),
                        tagBytes.size())) {
        outError = L"Failed to write runtime sentinel file.";
        return false;
    }

    return true;
}

std::wstring buildChildCommandLine(const std::wstring &exePath)
{
    std::wstring cmd = L"\"" + exePath + L"\"";
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != nullptr) {
        for (int i = 1; i < argc; ++i) {
            cmd += L" \"";
            for (const wchar_t *p = argv[i]; *p != L'\0'; ++p) {
                if (*p == L'"') {
                    cmd += L"\\\"";
                } else {
                    cmd += *p;
                }
            }
            cmd += L"\"";
        }
        LocalFree(argv);
    }
    return cmd;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
    HRSRC hRes = FindResourceW(hInstance, MAKEINTRESOURCEW(kResourcePayloadId), RT_RCDATA);
    if (hRes == nullptr) {
        showError(L"Embedded application payload resource was not found.");
        return 1;
    }
    const DWORD resSize = SizeofResource(hInstance, hRes);
    HGLOBAL hLoaded = LoadResource(hInstance, hRes);
    if (hLoaded == nullptr || resSize < 20) {
        showError(L"Failed to load embedded application payload.");
        return 1;
    }
    const auto *payload = static_cast<const uint8_t *>(LockResource(hLoaded));
    if (payload == nullptr || std::memcmp(payload, kMagic, sizeof(kMagic)) != 0) {
        showError(L"Invalid embedded application payload header.");
        return 1;
    }

    uint64_t tag = 0;
    std::memcpy(&tag, payload + 8, sizeof(tag));
    const std::wstring tagStr = hexTag(tag);

    const std::wstring localAppData = getLocalAppDataDir();
    if (localAppData.empty()) {
        showError(L"Could not locate Local AppData directory.");
        return 1;
    }

    const std::wstring runtimeDir =
        localAppData + L"\\IncidentRoomProject\\Incident Room\\runtime\\" + tagStr;
    const std::wstring sentinelPath = runtimeDir + L"\\.ready";
    const std::wstring targetExe = runtimeDir + L"\\incident_room.exe";

    if (!fileExists(sentinelPath) || !fileExists(targetExe)) {
        const std::wstring mutexName = L"Local\\IncidentRoomRuntime_" + tagStr;
        HANDLE hMutex = CreateMutexW(nullptr, FALSE, mutexName.c_str());
        if (hMutex != nullptr) {
            WaitForSingleObject(hMutex, INFINITE);
        }

        if (!fileExists(sentinelPath) || !fileExists(targetExe)) {
            std::wstring err;
            if (!extractPayload(payload, resSize, runtimeDir, err)) {
                if (hMutex != nullptr) {
                    ReleaseMutex(hMutex);
                    CloseHandle(hMutex);
                }
                showError(err);
                return 1;
            }
        }

        if (hMutex != nullptr) {
            ReleaseMutex(hMutex);
            CloseHandle(hMutex);
        }
    }

    std::wstring cmdLine = buildChildCommandLine(targetExe);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    if (!CreateProcessW(targetExe.c_str(),
                        cmdLine.data(),
                        nullptr,
                        nullptr,
                        FALSE,
                        0,
                        nullptr,
                        runtimeDir.c_str(),
                        &si,
                        &pi)) {
        showError(L"Failed to launch Incident Room:\n" + targetExe);
        return 1;
    }

    AllowSetForegroundWindow(pi.dwProcessId);
    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(exitCode);
}

/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "windows_abstraction.h"
#include "common_abstraction.h"
#include "../../inc/abstraction/abstraction_factory.h"

#include <algorithm>
#include <atomic>
#include <array>
#include <conio.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <winhttp.h>
#include <filesystem>
#include <shellapi.h>
#include <thread>
#include <chrono>
#include <system_error>
#include <cwchar>
#include <cstring>

// NOTICE: For now the content of the methods here are AI generated. This might be changed in the future.

namespace Lcs::Core::Abstraction
{
    std::wstring toWide(std::string_view str)
    {
        if (str.empty())
        {
            return {};
        }

        const int size = MultiByteToWideChar(
            CP_UTF8,
            0,
            str.data(),
            static_cast<int>(str.size()),
            nullptr,
            0);

        if (size <= 0)
        {
            return {};
        }

        std::wstring result(size, L'\0');

        MultiByteToWideChar(
            CP_UTF8,
            0,
            str.data(),
            static_cast<int>(str.size()),
            result.data(),
            size);

        return result;
    }

    WindowsAbstraction::WindowsAbstraction()
    {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }

    WindowsAbstraction::~WindowsAbstraction()
    {
    }

    ProgramStatus WindowsAbstraction::StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
        HANDLE readPipe{NULL};
        HANDLE writePipe{NULL};

        // Create read and write pipes
        if (!CreatePipe(&readPipe, &writePipe, &sa, 0))
        {
            return ProgramStatus::FailedToStart;
        }

        // Child process inherit from parent
        if (!SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0))
        {
            CloseHandle(readPipe);
            CloseHandle(writePipe);
            return ProgramStatus::FailedToStart;
        }

        // Start program
        STARTUPINFOA si{};
        si.cb = sizeof(STARTUPINFOA);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = writePipe;
        si.hStdError = writePipe;
        PROCESS_INFORMATION pi{};
        std::string commandLine{programPathAndArgs};
        const BOOL started = CreateProcessA(
            NULL,
            commandLine.data(),
            NULL,
            NULL,
            TRUE,
            0,
            NULL,
            NULL,
            &si,
            &pi);

        CloseHandle(writePipe);

        if (!started)
        {
            CloseHandle(readPipe);
            return ProgramStatus::FailedToStart;
        }

        output.clear();
        std::thread outputReaderProcess([&]
                                        {
                char buffer[4096];
                DWORD bytesRead = 0;

                while (ReadFile(readPipe, buffer, sizeof(buffer), &bytesRead, nullptr) && (bytesRead > 0))
                {
                    output.append(buffer, bytesRead);
                }
                
                CloseHandle(readPipe); });

        std::size_t elapsed = 0U;
        DWORD waitResult = WAIT_TIMEOUT;
        while ((elapsed < timeout) && !stopToken.stop_requested())
        {
            const DWORD waitInterval = static_cast<DWORD>(std::min<std::size_t>(50U, timeout - elapsed));
            waitResult = WaitForSingleObject(pi.hProcess, waitInterval);
            if (waitResult != WAIT_TIMEOUT)
            {
                break;
            }

            elapsed += waitInterval;
        }

        const bool cancelled = stopToken.stop_requested() && (waitResult != WAIT_OBJECT_0);

        if (waitResult != WAIT_OBJECT_0)
        {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, INFINITE);
        }

        DWORD exitCode = static_cast<DWORD>(-1);

        GetExitCodeProcess(pi.hProcess, &exitCode);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        outputReaderProcess.join();

        if (cancelled)
        {
            return ProgramStatus::Cancelled;
        }
        else if ((waitResult == WAIT_TIMEOUT) || (waitResult == WAIT_FAILED))
        {
            return ProgramStatus::Timeout;
        }
        else if (exitCode == 0U)
        {
            return ProgramStatus::Success;
        }
        else
        {
            return ProgramStatus::Error;
        }
    }

    ProgramStatus WindowsAbstraction::StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        output.clear();
        if (programPathAndArgs.empty() || (programPathAndArgs.find('\0') != std::string_view::npos))
        {
            return ProgramStatus::FailedToStart;
        }
        if (stopToken.stop_requested())
        {
            return ProgramStatus::Cancelled;
        }

        STARTUPINFOA startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo{};
        std::string commandLine{programPathAndArgs};
        if (!CreateProcessA(
                nullptr,
                commandLine.data(),
                nullptr,
                nullptr,
                FALSE,
                0,
                nullptr,
                nullptr,
                &startupInfo,
                &processInfo))
        {
            return ProgramStatus::FailedToStart;
        }
        CloseHandle(processInfo.hThread);

        HANDLE processHandle = processInfo.hProcess;
        std::stop_source monitorStopSource;
        const std::stop_token monitorStopToken = monitorStopSource.get_token();
        std::thread processMonitor;
        try
        {
            processMonitor = std::thread([processHandle, timeout, stopToken, monitorStopToken]
                                         {
                const auto startTime = std::chrono::steady_clock::now();
                while (true)
                {
                    const DWORD waitResult = WaitForSingleObject(processHandle, 25U);
                    if (waitResult == WAIT_OBJECT_0)
                    {
                        break;
                    }
                    if (waitResult == WAIT_FAILED)
                    {
                        TerminateProcess(processHandle, 1U);
                        WaitForSingleObject(processHandle, INFINITE);
                        break;
                    }

                    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::steady_clock::now() - startTime)
                                             .count();
                    if (stopToken.stop_requested() || monitorStopToken.stop_requested() ||
                        ((elapsed >= 0) && (static_cast<std::size_t>(elapsed) >= timeout)))
                    {
                        TerminateProcess(processHandle, 1U);
                        WaitForSingleObject(processHandle, INFINITE);
                        break;
                    }
                }
                CloseHandle(processHandle); });
            processInfo.hProcess = nullptr;
            processMonitor.detach();
        }
        catch (const std::system_error &)
        {
            if (processMonitor.joinable())
            {
                monitorStopSource.request_stop();
                processMonitor.join();
            }
            else
            {
                TerminateProcess(processHandle, 1U);
                WaitForSingleObject(processHandle, INFINITE);
                CloseHandle(processHandle);
            }
            return ProgramStatus::Error;
        }

        return ProgramStatus::Success;
    }

    bool WindowsAbstraction::OpenFile(const std::string_view path)
    {
        const auto absolutePath =
            std::filesystem::absolute(std::filesystem::path(path));
        const HINSTANCE result = ShellExecuteA(
            nullptr,
            "open",
            absolutePath.string().c_str(),
            nullptr,
            nullptr,
            SW_SHOWNORMAL);

        return reinterpret_cast<std::intptr_t>(result) > 32;
    }

    KeyInput WindowsAbstraction::GetKeyInput(bool blocking)
    {
        // If non-blocking and no key pressed
        if (!blocking && !_kbhit())
        {
            return KeyInput::None;
        }

        int code = _getch();

        if (code == 13)
        {
            return KeyInput::Enter;
        }
        else if (code == 27)
        {
            return KeyInput::Escape;
        }
        else if ((code == 81) || (code == 113))
        {
            return KeyInput::Quit;
        }
        else if ((code == 79) || (code == 111))
        {
            return KeyInput::Options;
        }
        else if (code == 32)
        {
            return KeyInput::Space;
        }
        // Arrow keys send a prefix first.
        else if ((code == 0) || (code == 224))
        {
            code = _getch();

            switch (code)
            {
            case 72:
                return KeyInput::Up;
            case 80:
                return KeyInput::Down;
            case 75:
                return KeyInput::Left;
            case 77:
                return KeyInput::Right;
            }
        }

        return KeyInput::None;
    }

    std::vector<uint8_t> WindowsAbstraction::DownloadFile(const std::string_view url)
    {
        const std::wstring wideUrl = toWide(url);
        URL_COMPONENTS components{};
        components.dwStructSize = sizeof(components);

        // Ask WinHttpCrackUrl to give us pointers into the URL string.
        components.dwHostNameLength = static_cast<DWORD>(-1);
        components.dwUrlPathLength = static_cast<DWORD>(-1);
        components.dwExtraInfoLength = static_cast<DWORD>(-1);

        if (!WinHttpCrackUrl(
                wideUrl.c_str(),
                static_cast<DWORD>(wideUrl.size()),
                0,
                &components))
        {
            return {};
        }

        std::wstring host(
            components.lpszHostName,
            components.dwHostNameLength);

        std::wstring path(
            components.lpszUrlPath,
            components.dwUrlPathLength);

        // Query string, if present
        if (components.dwExtraInfoLength > 0)
        {
            path.append(
                components.lpszExtraInfo,
                components.dwExtraInfoLength);
        }

        std::vector<uint8_t> content;

        HINTERNET session = WinHttpOpen(
            L"lcs/1.0",
            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0);

        if (!session)
        {
            return {};
        }

        HINTERNET connection = WinHttpConnect(
            session,
            host.c_str(),
            INTERNET_DEFAULT_HTTPS_PORT,
            0);

        if (!connection)
        {
            WinHttpCloseHandle(session);

            return {};
        }

        HINTERNET request = WinHttpOpenRequest(
            connection,
            L"GET",
            path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE);

        if (!request)
        {
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            return {};
        }

        // WinHTTP follows redirects by default.
        BOOL success = WinHttpSendRequest(
            request,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0);

        if (!success)
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            return {};
        }

        success = WinHttpReceiveResponse(request, nullptr);

        if (!success)
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            return {};
        }

        DWORD statusCode = 0U;
        DWORD statusCodeSize = sizeof(statusCode);

        if (!WinHttpQueryHeaders(
                request,
                WINHTTP_QUERY_STATUS_CODE |
                    WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &statusCode,
                &statusCodeSize,
                WINHTTP_NO_HEADER_INDEX))
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            return {};
        }

        if (statusCode != 200U)
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);

            return {};
        }

        while (true)
        {
            DWORD available = 0U;

            if (!WinHttpQueryDataAvailable(
                    request,
                    &available))
            {
                WinHttpCloseHandle(request);
                WinHttpCloseHandle(connection);
                WinHttpCloseHandle(session);

                return {};
            }

            if (available == 0U)
            {
                break;
            }

            const size_t oldSize = content.size();

            content.resize(
                oldSize + static_cast<size_t>(available));

            DWORD bytesRead = 0U;

            if (!WinHttpReadData(
                    request,
                    content.data() + oldSize,
                    available,
                    &bytesRead))
            {
                WinHttpCloseHandle(request);
                WinHttpCloseHandle(connection);
                WinHttpCloseHandle(session);

                return {};
            }

            content.resize(oldSize + bytesRead);
        }

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        return content;
    }

    std::string WindowsAbstraction::GetRest(std::string url)
    {
        if (url.empty() || (url.find('\0') != std::string::npos))
        {
            return {};
        }

        const std::wstring wideUrl = toWide(url);
        URL_COMPONENTS components{};
        components.dwStructSize = sizeof(components);
        components.dwHostNameLength = static_cast<DWORD>(-1);
        components.dwUrlPathLength = static_cast<DWORD>(-1);
        components.dwExtraInfoLength = static_cast<DWORD>(-1);

        if (!WinHttpCrackUrl(
                wideUrl.c_str(),
                static_cast<DWORD>(wideUrl.size()),
                0,
                &components) ||
            ((components.nScheme != INTERNET_SCHEME_HTTP) &&
             (components.nScheme != INTERNET_SCHEME_HTTPS)) ||
            (components.dwHostNameLength == 0U) ||
            (components.lpszHostName == nullptr))
        {
            return {};
        }

        const std::wstring host(components.lpszHostName, components.dwHostNameLength);
        std::wstring path;
        if (components.dwUrlPathLength > 0U)
        {
            path.assign(components.lpszUrlPath, components.dwUrlPathLength);
        }
        if (path.empty())
        {
            path = L"/";
        }
        if (components.dwExtraInfoLength > 0)
        {
            path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
        }

        HINTERNET session = WinHttpOpen(
            L"lcs/1.0",
            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0);
        if (!session)
        {
            return {};
        }

        HINTERNET connection = WinHttpConnect(session, host.c_str(), components.nPort, 0);
        if (!connection)
        {
            WinHttpCloseHandle(session);
            return {};
        }

        const DWORD requestFlags = components.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
        HINTERNET request = WinHttpOpenRequest(
            connection,
            L"GET",
            path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            requestFlags);
        if (!request)
        {
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
            return {};
        }

        BOOL success = WinHttpSendRequest(
            request,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0);
        if (success)
        {
            success = WinHttpReceiveResponse(request, nullptr);
        }

        std::string response;
        while (success)
        {
            DWORD available = 0U;
            if (!WinHttpQueryDataAvailable(request, &available))
            {
                success = FALSE;
                break;
            }
            if (available == 0U)
            {
                break;
            }

            const std::size_t oldSize = response.size();
            response.resize(oldSize + static_cast<std::size_t>(available));
            DWORD bytesRead = 0U;
            if (!WinHttpReadData(request, response.data() + oldSize, available, &bytesRead))
            {
                success = FALSE;
                break;
            }
            response.resize(oldSize + static_cast<std::size_t>(bytesRead));
        }

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return success ? response : std::string{};
    }

    bool WindowsAbstraction::DownloadFile(const std::string_view url, const std::string_view filePath, std::stop_token stopToken)
    {
        if (stopToken.stop_requested())
        {
            return false;
        }

        const std::wstring wideUrl = toWide(url);
        const std::wstring wideFilePath = toWide(filePath);

        if (wideUrl.empty() || wideFilePath.empty())
        {
            return false;
        }

        URL_COMPONENTS components{};
        components.dwStructSize = sizeof(components);
        components.dwHostNameLength = static_cast<DWORD>(-1);
        components.dwUrlPathLength = static_cast<DWORD>(-1);
        components.dwExtraInfoLength = static_cast<DWORD>(-1);

        if (!WinHttpCrackUrl(
                wideUrl.c_str(),
                static_cast<DWORD>(wideUrl.size()),
                0,
                &components))
        {
            return false;
        }

        std::wstring host(
            components.lpszHostName,
            components.dwHostNameLength);
        std::wstring requestPath(
            components.lpszUrlPath,
            components.dwUrlPathLength);

        if (components.dwExtraInfoLength > 0)
        {
            requestPath.append(
                components.lpszExtraInfo,
                components.dwExtraInfoLength);
        }

        HINTERNET session = WinHttpOpen(
            L"lcs/1.0",
            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0);

        if (!session)
        {
            return false;
        }

        if (!WinHttpSetTimeouts(session, 10000, 10000, 10000, 30000))
        {
            WinHttpCloseHandle(session);
            return false;
        }

        HINTERNET connection = WinHttpConnect(
            session,
            host.c_str(),
            INTERNET_DEFAULT_HTTPS_PORT,
            0);

        if (!connection)
        {
            WinHttpCloseHandle(session);
            return false;
        }

        HINTERNET request = WinHttpOpenRequest(
            connection,
            L"GET",
            requestPath.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE);

        if (!request)
        {
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
            return false;
        }

        auto closeHandles = [&]
        {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connection);
            WinHttpCloseHandle(session);
        };

        BOOL success = WinHttpSendRequest(
            request,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0);

        if (!success || !WinHttpReceiveResponse(request, nullptr))
        {
            closeHandles();
            return false;
        }

        DWORD statusCode = 0U;
        DWORD statusCodeSize = sizeof(statusCode);

        if (!WinHttpQueryHeaders(
                request,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &statusCode,
                &statusCodeSize,
                WINHTTP_NO_HEADER_INDEX) ||
            statusCode != 200U)
        {
            closeHandles();
            return false;
        }

        const std::filesystem::path outputPath(wideFilePath);
        static std::atomic_uint64_t nextDownloadId{0U};
        std::filesystem::path temporaryPath(outputPath);
        temporaryPath += L".part." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(nextDownloadId.fetch_add(1U));
        std::ofstream output(temporaryPath, std::ios::binary | std::ios::trunc);

        if (!output)
        {
            closeHandles();
            return false;
        }

        std::array<uint8_t, 16U * 1024U> buffer{};
        while (true)
        {
            if (stopToken.stop_requested())
            {
                output.close();
                closeHandles();
                std::error_code error;
                std::filesystem::remove(temporaryPath, error);
                return false;
            }

            DWORD bytesRead = 0U;

            if (!WinHttpReadData(
                    request,
                    buffer.data(),
                    static_cast<DWORD>(buffer.size()),
                    &bytesRead))
            {
                output.close();
                closeHandles();
                std::error_code error;
                std::filesystem::remove(temporaryPath, error);
                return false;
            }

            if (bytesRead == 0U)
            {
                break;
            }

            output.write(
                reinterpret_cast<const char *>(buffer.data()),
                static_cast<std::streamsize>(bytesRead));

            if (!output)
            {
                output.close();
                closeHandles();
                std::error_code error;
                std::filesystem::remove(temporaryPath, error);
                return false;
            }
        }

        output.close();
        closeHandles();

        if (!output)
        {
            std::error_code error;
            std::filesystem::remove(temporaryPath, error);
            return false;
        }

        if (stopToken.stop_requested() || !MoveFileExW(temporaryPath.c_str(), outputPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            std::error_code error;
            std::filesystem::remove(temporaryPath, error);
            return false;
        }

        return true;
    }

    bool WindowsAbstraction::CheckSha256Signature(const std::string_view &path, const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY)
    {
        Sha256Verifier verifier(publicX, publicY);

        return verifier.IsInitialized() && verifier.Verify(path);
    }

    WindowsAbstraction::Sha256Verifier::Sha256Verifier(const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY)
    {
        BCRYPT_ECCKEY_BLOB header{};
        std::vector<uint8_t> blob(sizeof(header) + 32U + 32U);

        NTSTATUS status = BCryptOpenAlgorithmProvider(
            &m_algoHandle,
            BCRYPT_ECDSA_P256_ALGORITHM,
            nullptr,
            0);

        if (!BCRYPT_SUCCESS(status))
        {
            return;
        }

        /**** Setup key ****/

        header.dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC;
        header.cbKey = 32U;

        // Copy header
        auto next = std::copy(reinterpret_cast<const uint8_t *>(&header), reinterpret_cast<const uint8_t *>(&header) + sizeof(header), blob.begin());
        // Copy public X
        next = std::copy(publicX.begin(), publicX.end(), next);
        // Copy public Y
        next = std::copy(publicY.begin(), publicY.end(), next);

        status = BCryptImportKeyPair(
            m_algoHandle,
            nullptr,
            BCRYPT_ECCPUBLIC_BLOB,
            &m_keyHandle,
            blob.data(),
            static_cast<ULONG>(blob.size()),
            0U);

        if (!BCRYPT_SUCCESS(status))
        {
            return;
        }

        m_initialized = true;
    }

    bool WindowsAbstraction::Sha256Verifier::Verify(const std::string_view &path)
    {
        if (!m_initialized)
        {
            return false;
        }

        constexpr std::size_t signatureSize = 64U;
        constexpr std::size_t chunkSize = 16U * 1024U;

        std::error_code fileSizeError;
        const std::uintmax_t fileSize = std::filesystem::file_size(std::filesystem::path{path}, fileSizeError);
        if (fileSizeError ||
            (fileSize < signatureSize) ||
            (fileSize > std::numeric_limits<std::size_t>::max()))
        {
            return false;
        }

        const std::size_t payloadSize = static_cast<std::size_t>(fileSize - signatureSize);
        BCRYPT_ALG_HANDLE algorithm = nullptr;
        BCRYPT_HASH_HANDLE hash = nullptr;

        NTSTATUS status = BCryptOpenAlgorithmProvider(
            &algorithm,
            BCRYPT_SHA256_ALGORITHM,
            nullptr,
            0);

        if (!BCRYPT_SUCCESS(status))
        {
            return false;
        }

        status = BCryptCreateHash(
            algorithm,
            &hash,
            nullptr,
            0,
            nullptr,
            0,
            0);

        if (!BCRYPT_SUCCESS(status))
        {
            BCryptCloseAlgorithmProvider(algorithm, 0);

            return false;
        }

        bool success = true;
        for (std::size_t index = 0U; index < payloadSize;)
        {
            const std::size_t bytesToRead = std::min(chunkSize, payloadSize - index);
            std::vector<uint8_t> chunk = AbstractionFactory::GetInstance()->ReadFileContentAsBinary(path, index, bytesToRead);
            if (chunk.size() != bytesToRead)
            {
                success = false;
                break;
            }

            status = BCryptHashData(
                hash,
                chunk.data(),
                static_cast<ULONG>(chunk.size()),
                0);

            if (!BCRYPT_SUCCESS(status))
            {
                success = false;
                break;
            }

            index += bytesToRead;
        }

        std::array<uint8_t, 32> digest{};
        if (success)
        {
            status = BCryptFinishHash(
                hash,
                digest.data(),
                static_cast<ULONG>(digest.size()),
                0);
            success = BCRYPT_SUCCESS(status);
        }

        std::vector<uint8_t> fileSignature;
        if (success)
        {
            fileSignature = AbstractionFactory::GetInstance()->ReadFileContentAsBinary(path, payloadSize, signatureSize);
            success = fileSignature.size() == signatureSize;
        }

        if (success)
        {
            status = BCryptVerifySignature(
                m_keyHandle,
                nullptr,
                digest.data(),
                static_cast<ULONG>(digest.size()),
                fileSignature.data(),
                static_cast<ULONG>(fileSignature.size()),
                0);
            success = BCRYPT_SUCCESS(status);
        }

        BCryptDestroyHash(hash);
        BCryptCloseAlgorithmProvider(algorithm, 0);

        return success;
    }

    WindowsAbstraction::Sha256Verifier::~Sha256Verifier()
    {
        BCryptDestroyKey(m_keyHandle);
        BCryptCloseAlgorithmProvider(m_algoHandle, 0);
    }

    std::string WindowsAbstraction::GetOperatingSystemName()
    {
        return "Windows";
    }

    void WindowsAbstraction::ClearConsole()
    {
        HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO screenBufferInfo{};
        if ((console == INVALID_HANDLE_VALUE) || (console == nullptr) ||
            !GetConsoleScreenBufferInfo(console, &screenBufferInfo))
        {
            return;
        }

        const DWORD cellCount = static_cast<DWORD>(screenBufferInfo.dwSize.X) *
            static_cast<DWORD>(screenBufferInfo.dwSize.Y);
        const COORD home{0, 0};
        DWORD written = 0;
        FillConsoleOutputCharacterW(console, L' ', cellCount, home, &written);
        FillConsoleOutputAttribute(console, screenBufferInfo.wAttributes, cellCount, home, &written);
        ::SetConsoleCursorPosition(console, home);
    }

    std::optional<std::size_t> WindowsAbstraction::GetConsoleWidth()
    {
        HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO screenBufferInfo{};

        if ((console == INVALID_HANDLE_VALUE) || (console == nullptr) ||
            !GetConsoleScreenBufferInfo(console, &screenBufferInfo))
        {
            return std::nullopt;
        }

        const auto width = screenBufferInfo.srWindow.Right - screenBufferInfo.srWindow.Left + 1;
        if (width <= 0)
        {
            return std::nullopt;
        }

        return static_cast<std::size_t>(width);
    }

    void WindowsAbstraction::SetConsoleCursorPosition(int row, int column)
    {
        HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
        COORD position{static_cast<SHORT>(column), static_cast<SHORT>(row)};
        ::SetConsoleCursorPosition(console, position);
    }

    void WindowsAbstraction::OpenUrl(const std::string_view &url)
    {
        const std::wstring wideUrl = toWide(url);
        std::ignore = ShellExecuteW(nullptr, L"open", wideUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    void WindowsAbstraction::ClipboardAccess(std::string &text, bool access)
    {
        const HWND clipboardOwner = GetConsoleWindow();
        if (!OpenClipboard(clipboardOwner))
        {
            return;
        }

        if (access)
        {
            if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            {
                CloseClipboard();
                return;
            }

            const std::wstring wideText = toWide(text);
            if (!text.empty() && wideText.empty())
            {
                CloseClipboard();
                return;
            }

            const SIZE_T clipboardSize = (wideText.size() + 1U) * sizeof(wchar_t);
            HGLOBAL clipboardData = GlobalAlloc(GMEM_MOVEABLE, clipboardSize);
            if (clipboardData == nullptr)
            {
                CloseClipboard();
                return;
            }

            void *clipboardMemory = GlobalLock(clipboardData);
            if (clipboardMemory == nullptr)
            {
                GlobalFree(clipboardData);
                CloseClipboard();
                return;
            }

            std::memcpy(clipboardMemory, wideText.c_str(), clipboardSize);
            GlobalUnlock(clipboardData);

            if (!EmptyClipboard() || (SetClipboardData(CF_UNICODETEXT, clipboardData) == nullptr))
            {
                GlobalFree(clipboardData);
            }
        }
        else
        {
            std::string clipboardText;
            HANDLE clipboardData = GetClipboardData(CF_UNICODETEXT);
            if (clipboardData != nullptr)
            {
                const wchar_t *wideText = static_cast<const wchar_t *>(GlobalLock(clipboardData));
                if (wideText != nullptr)
                {
                    const std::size_t wideTextLength = std::wcslen(wideText);
                    if (wideTextLength <= static_cast<std::size_t>(std::numeric_limits<int>::max()))
                    {
                        const int utf8Length = WideCharToMultiByte(
                            CP_UTF8,
                            0,
                            wideText,
                            static_cast<int>(wideTextLength),
                            nullptr,
                            0,
                            nullptr,
                            nullptr);
                        if (utf8Length > 0)
                        {
                            clipboardText.resize(static_cast<std::size_t>(utf8Length));
                            WideCharToMultiByte(
                                CP_UTF8,
                                0,
                                wideText,
                                static_cast<int>(wideTextLength),
                                clipboardText.data(),
                                utf8Length,
                                nullptr,
                                nullptr);
                        }
                    }
                    GlobalUnlock(clipboardData);
                }
            }

            text = std::move(clipboardText);
        }

        CloseClipboard();
    }
}

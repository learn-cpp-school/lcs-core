/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "macos_abstraction.h"
#include "common_abstraction.h"
#include "clipboard_posix.h"
#include <CommonCrypto/CommonDigest.h>
#include <Security/Security.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <poll.h>
#include <spawn.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <tuple>
#include <thread>
#include <system_error>
#include <unistd.h>
#include <vector>

extern char **environ;

// NOTICE: For now the content of the methods here are AI generated. This might be changed in the future.

namespace Lcs::Core::Abstraction
{
    namespace
    {
        bool ParseCommandLine(std::string_view command, std::vector<std::string> &arguments)
        {
            std::string argument;
            bool insideQuotes = false;
            bool argumentStarted = false;

            for (std::size_t index = 0U; index < command.size(); ++index)
            {
                const char character = command[index];
                if (character == '\0')
                {
                    return false;
                }

                if ((character == '\\') && (index + 1U < command.size()) && (command[index + 1U] == '"'))
                {
                    argument.push_back('"');
                    ++index;
                    argumentStarted = true;
                }
                else if (character == '"')
                {
                    insideQuotes = !insideQuotes;
                    argumentStarted = true;
                }
                else if (!insideQuotes && ((character == ' ') || (character == '\t') || (character == '\n')))
                {
                    if (argumentStarted)
                    {
                        arguments.push_back(std::move(argument));
                        argument.clear();
                        argumentStarted = false;
                    }
                }
                else
                {
                    argument.push_back(character);
                    argumentStarted = true;
                }
            }

            if (insideQuotes)
            {
                return false;
            }

            if (argumentStarted)
            {
                arguments.push_back(std::move(argument));
            }

            return !arguments.empty();
        }

        ProgramStatus RunProcess(
            const std::vector<std::string> &arguments,
            std::size_t timeout,
            std::string &output,
            std::stop_token stopToken)
        {
            if (arguments.empty())
            {
                return ProgramStatus::FailedToStart;
            }

            for (const auto &argument : arguments)
            {
                if (argument.find('\0') != std::string::npos)
                {
                    return ProgramStatus::FailedToStart;
                }
            }

            int pipeDescriptors[2]{};
            if (pipe(pipeDescriptors) != 0)
            {
                return ProgramStatus::FailedToStart;
            }
            if ((fcntl(pipeDescriptors[0], F_SETFD, FD_CLOEXEC) == -1) ||
                (fcntl(pipeDescriptors[1], F_SETFD, FD_CLOEXEC) == -1))
            {
                close(pipeDescriptors[0]);
                close(pipeDescriptors[1]);
                return ProgramStatus::FailedToStart;
            }

            posix_spawn_file_actions_t fileActions;
            int spawnError = posix_spawn_file_actions_init(&fileActions);
            const bool fileActionsInitialized = spawnError == 0;
            if (spawnError == 0)
            {
                spawnError = posix_spawn_file_actions_adddup2(&fileActions, pipeDescriptors[1], STDOUT_FILENO);
            }
            if (spawnError == 0)
            {
                spawnError = posix_spawn_file_actions_adddup2(&fileActions, pipeDescriptors[1], STDERR_FILENO);
            }
            if (spawnError == 0)
            {
                spawnError = posix_spawn_file_actions_addclose(&fileActions, pipeDescriptors[0]);
            }
            if (spawnError == 0)
            {
                spawnError = posix_spawn_file_actions_addclose(&fileActions, pipeDescriptors[1]);
            }

            posix_spawnattr_t spawnAttributes;
            bool attributesInitialized = false;
            if (spawnError == 0)
            {
                spawnError = posix_spawnattr_init(&spawnAttributes);
                attributesInitialized = spawnError == 0;
            }
            if (spawnError == 0)
            {
                spawnError = posix_spawnattr_setpgroup(&spawnAttributes, 0);
            }
            if (spawnError == 0)
            {
                spawnError = posix_spawnattr_setflags(&spawnAttributes, POSIX_SPAWN_SETPGROUP);
            }

            std::vector<char *> argv;
            argv.reserve(arguments.size() + 1U);
            for (const auto &argument : arguments)
            {
                argv.push_back(const_cast<char *>(argument.c_str()));
            }
            argv.push_back(nullptr);

            pid_t processId = -1;
            if (spawnError == 0)
            {
                spawnError = posix_spawnp(
                    &processId,
                    argv.front(),
                    &fileActions,
                    &spawnAttributes,
                    argv.data(),
                    environ);
            }

            if (attributesInitialized)
            {
                posix_spawnattr_destroy(&spawnAttributes);
            }
            if (fileActionsInitialized)
            {
                posix_spawn_file_actions_destroy(&fileActions);
            }
            close(pipeDescriptors[1]);

            if (spawnError != 0)
            {
                close(pipeDescriptors[0]);
                return ProgramStatus::FailedToStart;
            }

            output.clear();
            const int descriptorFlags = fcntl(pipeDescriptors[0], F_GETFL, 0);
            if ((descriptorFlags == -1) || (fcntl(pipeDescriptors[0], F_SETFL, descriptorFlags | O_NONBLOCK) == -1))
            {
                kill(-processId, SIGKILL);
                waitpid(processId, nullptr, 0);
                close(pipeDescriptors[0]);
                return ProgramStatus::Error;
            }

            const auto startTime = std::chrono::steady_clock::now();
            bool childExited = false;
            bool pipeClosed = false;
            bool cancelled = false;
            bool timedOut = false;
            int childStatus = 0;

            while (!childExited || !pipeClosed)
            {
                std::array<char, 8192U> buffer{};
                while (!pipeClosed)
                {
                    const ssize_t bytesRead = read(pipeDescriptors[0], buffer.data(), buffer.size());
                    if (bytesRead > 0)
                    {
                        output.append(buffer.data(), static_cast<std::size_t>(bytesRead));
                    }
                    else if (bytesRead == 0)
                    {
                        pipeClosed = true;
                    }
                    else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                    {
                        pipeClosed = true;
                    }
                    else if (errno == EINTR)
                    {
                        continue;
                    }
                    else
                    {
                        break;
                    }
                }

                if (!childExited)
                {
                    const pid_t waitResult = waitpid(processId, &childStatus, WNOHANG);
                    if (waitResult == processId)
                    {
                        childExited = true;
                    }
                    else if ((waitResult == -1) && (errno != EINTR))
                    {
                        kill(-processId, SIGKILL);
                        close(pipeDescriptors[0]);
                        return ProgramStatus::Error;
                    }
                }

                if (!childExited && !cancelled && !timedOut)
                {
                    if (stopToken.stop_requested())
                    {
                        cancelled = true;
                        kill(-processId, SIGKILL);
                    }
                    else
                    {
                        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - startTime);
                        if (elapsed.count() >= 0 &&
                            static_cast<std::uintmax_t>(elapsed.count()) >= timeout)
                        {
                            timedOut = true;
                            kill(-processId, SIGKILL);
                        }
                    }
                }

                if (!childExited || !pipeClosed)
                {
                    pollfd descriptor{pipeClosed ? -1 : pipeDescriptors[0], POLLIN | POLLHUP, 0};
                    const int pollResult = poll(&descriptor, 1, 25);
                    if ((pollResult == -1) && (errno != EINTR))
                    {
                        kill(-processId, SIGKILL);
                        waitpid(processId, nullptr, 0);
                        close(pipeDescriptors[0]);
                        return ProgramStatus::Error;
                    }
                }
            }

            close(pipeDescriptors[0]);
            if (cancelled)
            {
                return ProgramStatus::Cancelled;
            }
            if (timedOut)
            {
                return ProgramStatus::Timeout;
            }
            if (WIFEXITED(childStatus) && (WEXITSTATUS(childStatus) == 0))
            {
                return ProgramStatus::Success;
            }

            return ProgramStatus::Error;
        }

        ProgramStatus StartProcessAsync(
            const std::vector<std::string> &arguments,
            std::size_t timeout,
            std::string &output,
            std::stop_token stopToken)
        {
            output.clear();
            if (stopToken.stop_requested())
            {
                return ProgramStatus::Cancelled;
            }
            if (arguments.empty())
            {
                return ProgramStatus::FailedToStart;
            }
            for (const auto &argument : arguments)
            {
                if (argument.find('\0') != std::string::npos)
                {
                    return ProgramStatus::FailedToStart;
                }
            }

            posix_spawnattr_t spawnAttributes;
            if (posix_spawnattr_init(&spawnAttributes) != 0)
            {
                return ProgramStatus::FailedToStart;
            }
            int spawnError = posix_spawnattr_setpgroup(&spawnAttributes, 0);
            if (spawnError == 0)
            {
                spawnError = posix_spawnattr_setflags(&spawnAttributes, POSIX_SPAWN_SETPGROUP);
            }

            std::vector<char *> argv;
            argv.reserve(arguments.size() + 1U);
            for (const auto &argument : arguments)
            {
                argv.push_back(const_cast<char *>(argument.c_str()));
            }
            argv.push_back(nullptr);

            pid_t processId = -1;
            if (spawnError == 0)
            {
                spawnError = posix_spawnp(
                    &processId,
                    argv.front(),
                    nullptr,
                    &spawnAttributes,
                    argv.data(),
                    environ);
            }
            posix_spawnattr_destroy(&spawnAttributes);
            if (spawnError != 0)
            {
                return ProgramStatus::FailedToStart;
            }

            std::stop_source monitorStopSource;
            const std::stop_token monitorStopToken = monitorStopSource.get_token();
            std::thread processMonitor;
            try
            {
                processMonitor = std::thread([processId, timeout, stopToken, monitorStopToken]
                                             {
                    const auto startTime = std::chrono::steady_clock::now();
                    int childStatus = 0;
                    while (true)
                    {
                        const pid_t waitResult = waitpid(processId, &childStatus, WNOHANG);
                        if (waitResult == processId)
                        {
                            return;
                        }
                        if ((waitResult == -1) && (errno != EINTR))
                        {
                            kill(-processId, SIGKILL);
                            while ((waitpid(processId, &childStatus, 0) == -1) && (errno == EINTR))
                            {
                            }
                            return;
                        }

                        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                 std::chrono::steady_clock::now() - startTime)
                                                 .count();
                        if (stopToken.stop_requested() || monitorStopToken.stop_requested() ||
                            ((elapsed >= 0) && (static_cast<std::size_t>(elapsed) >= timeout)))
                        {
                            kill(-processId, SIGKILL);
                            while ((waitpid(processId, &childStatus, 0) == -1) && (errno == EINTR))
                            {
                            }
                            return;
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(25));
                    } });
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
                    kill(-processId, SIGKILL);
                    while ((waitpid(processId, nullptr, 0) == -1) && (errno == EINTR))
                    {
                    }
                }
                return ProgramStatus::Error;
            }

            return ProgramStatus::Success;
        }

        std::vector<uint8_t> EcdsaSignatureToDer(const std::array<uint8_t, 64U> &signature)
        {
            std::vector<uint8_t> r(signature.begin(), signature.begin() + 32);
            std::vector<uint8_t> s(signature.begin() + 32, signature.end());

            const auto normalizeInteger = [](std::vector<uint8_t> &integer)
            {
                const auto firstNonZero = std::find_if(integer.begin(), integer.end(), [](uint8_t value)
                                                       { return value != 0U; });
                integer.erase(integer.begin(), firstNonZero);
                if (integer.empty())
                {
                    integer.push_back(0U);
                }
                else if ((integer.front() & 0x80U) != 0U)
                {
                    integer.insert(integer.begin(), 0U);
                }
            };
            normalizeInteger(r);
            normalizeInteger(s);

            std::vector<uint8_t> der;
            der.reserve(r.size() + s.size() + 6U);
            der.push_back(0x30U);
            der.push_back(static_cast<uint8_t>(r.size() + s.size() + 4U));
            der.push_back(0x02U);
            der.push_back(static_cast<uint8_t>(r.size()));
            der.insert(der.end(), r.begin(), r.end());
            der.push_back(0x02U);
            der.push_back(static_cast<uint8_t>(s.size()));
            der.insert(der.end(), s.begin(), s.end());
            return der;
        }
    }

    MacosAbstraction::MacosAbstraction()
    {
    }

    MacosAbstraction::~MacosAbstraction()
    {
    }

    ProgramStatus MacosAbstraction::StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        std::vector<std::string> arguments;
        if (!ParseCommandLine(programPathAndArgs, arguments))
        {
            return ProgramStatus::FailedToStart;
        }

        return RunProcess(arguments, timeout, output, stopToken);
    }

    ProgramStatus MacosAbstraction::StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        std::vector<std::string> arguments;
        if (!ParseCommandLine(programPathAndArgs, arguments))
        {
            output.clear();
            return ProgramStatus::FailedToStart;
        }

        return StartProcessAsync(arguments, timeout, output, stopToken);
    }

    bool MacosAbstraction::OpenFile(const std::string_view path)
    {
        std::error_code error;
        const auto absolutePath = std::filesystem::absolute(std::filesystem::path{path}, error);
        if (error)
        {
            return false;
        }

        std::string output;
        return RunProcess({"/usr/bin/open", absolutePath.string()}, 5000U, output, {}) == ProgramStatus::Success;
    }

    KeyInput MacosAbstraction::GetKeyInput(bool blocking)
    {
        termios originalSettings{};
        const bool isTerminal = tcgetattr(STDIN_FILENO, &originalSettings) == 0;
        if (isTerminal)
        {
            termios rawSettings = originalSettings;
            rawSettings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
            rawSettings.c_cc[VMIN] = 1;
            rawSettings.c_cc[VTIME] = 0;
            if (tcsetattr(STDIN_FILENO, TCSANOW, &rawSettings) != 0)
            {
                return KeyInput::None;
            }
        }

        struct TerminalSettingsGuard
        {
            bool active;
            termios settings;
            ~TerminalSettingsGuard()
            {
                if (active)
                {
                    tcsetattr(STDIN_FILENO, TCSANOW, &settings);
                }
            }
        } settingsGuard{isTerminal, originalSettings};

        pollfd inputDescriptor{STDIN_FILENO, POLLIN, 0};
        const int ready = poll(&inputDescriptor, 1, blocking ? -1 : 0);
        if (ready <= 0)
        {
            return KeyInput::None;
        }

        char character = '\0';
        if (read(STDIN_FILENO, &character, 1U) != 1)
        {
            return KeyInput::None;
        }

        switch (character)
        {
        case '\r':
        case '\n':
            return KeyInput::Enter;
        case 'q':
        case 'Q':
            return KeyInput::Quit;
        case 'o':
        case 'O':
            return KeyInput::Options;
        case ' ':
            return KeyInput::Space;
        case '\033':
        {
            pollfd escapeDescriptor{STDIN_FILENO, POLLIN, 0};
            if (poll(&escapeDescriptor, 1, 35) <= 0)
            {
                return KeyInput::Escape;
            }

            char sequence[2]{};
            if ((read(STDIN_FILENO, &sequence[0], 1U) != 1) || (sequence[0] != '['))
            {
                return KeyInput::Escape;
            }

            if (poll(&escapeDescriptor, 1, 35) <= 0 ||
                (read(STDIN_FILENO, &sequence[1], 1U) != 1))
            {
                return KeyInput::Escape;
            }

            switch (sequence[1])
            {
            case 'A':
                return KeyInput::Up;
            case 'B':
                return KeyInput::Down;
            case 'C':
                return KeyInput::Right;
            case 'D':
                return KeyInput::Left;
            default:
                return KeyInput::Escape;
            }
        }
        default:
            return KeyInput::None;
        }
    }

    std::vector<uint8_t> MacosAbstraction::DownloadFile(const std::string_view url)
    {
        if (url.empty() || (url.find('\0') != std::string_view::npos))
        {
            return {};
        }

        std::string output;
        const auto status = RunProcess(
            {"/usr/bin/curl", "--disable", "--silent", "--show-error", "--fail", "--location",
             "--proto", "=https", "--proto-redir", "=https", "--connect-timeout", "10",
             "--output", "-", "--", std::string{url}},
            std::numeric_limits<std::size_t>::max(),
            output,
            {});
        if (status != ProgramStatus::Success)
        {
            return {};
        }

        return std::vector<uint8_t>(output.begin(), output.end());
    }

    std::string MacosAbstraction::GetRest(std::string url)
    {
        if (url.empty() || (url.find('\0') != std::string::npos))
        {
            return {};
        }

        std::string response;
        const auto status = RunProcess(
            {"/usr/bin/curl", "--disable", "--silent", "--location", "--proto", "=http,https",
             "--proto-redir", "=http,https", "--connect-timeout", "10",
             "--max-time", "300", "--output", "-", "--", url},
            std::numeric_limits<std::size_t>::max(),
            response,
            {});
        if (status != ProgramStatus::Success)
        {
            return {};
        }

        return response;
    }

    bool MacosAbstraction::DownloadFile(const std::string_view url, const std::string_view filePath, std::stop_token stopToken)
    {
        if (url.empty() || filePath.empty() ||
            (url.find('\0') != std::string_view::npos) ||
            (filePath.find('\0') != std::string_view::npos) ||
            stopToken.stop_requested())
        {
            return false;
        }

        std::string temporaryName{filePath};
        temporaryName += ".part.XXXXXX";
        std::vector<char> temporaryTemplate(temporaryName.begin(), temporaryName.end());
        temporaryTemplate.push_back('\0');
        const int temporaryDescriptor = mkstemp(temporaryTemplate.data());
        if (temporaryDescriptor == -1)
        {
            return false;
        }

        const std::filesystem::path temporaryPath{temporaryTemplate.data()};
        close(temporaryDescriptor);
        std::string output;
        const auto status = RunProcess(
            {"/usr/bin/curl", "--disable", "--silent", "--show-error", "--fail", "--location",
             "--proto", "=https", "--proto-redir", "=https", "--connect-timeout", "10",
             "--output", temporaryPath.string(), "--", std::string{url}},
            std::numeric_limits<std::size_t>::max(),
            output,
            stopToken);

        if (status != ProgramStatus::Success || stopToken.stop_requested())
        {
            std::error_code removeError;
            std::filesystem::remove(temporaryPath, removeError);
            return false;
        }

        std::error_code renameError;
        std::filesystem::rename(temporaryPath, std::filesystem::path{filePath}, renameError);
        if (renameError)
        {
            std::error_code removeError;
            std::filesystem::remove(temporaryPath, removeError);
            return false;
        }

        return true;
    }

    bool MacosAbstraction::CheckSha256Signature(const std::string_view &path, const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY)
    {
        const std::filesystem::path filePath{path};
        std::ifstream file(filePath, std::ios::binary | std::ios::ate);
        if (!file)
        {
            return false;
        }

        const std::streamoff fileSize = file.tellg();
        constexpr std::size_t signatureSize = 64U;
        if (fileSize < static_cast<std::streamoff>(signatureSize))
        {
            return false;
        }

        const std::streamoff payloadSize = fileSize - static_cast<std::streamoff>(signatureSize);
        file.seekg(0, std::ios::beg);
        if (!file)
        {
            return false;
        }

        CC_SHA256_CTX hashContext{};
        if (CC_SHA256_Init(&hashContext) != 1)
        {
            return false;
        }

        std::array<uint8_t, 16U * 1024U> chunk{};
        std::streamoff remaining = payloadSize;
        while (remaining > 0)
        {
            const auto bytesToRead = static_cast<std::streamsize>(
                std::min<std::streamoff>(remaining, static_cast<std::streamoff>(chunk.size())));
            if (!file.read(reinterpret_cast<char *>(chunk.data()), bytesToRead) ||
                (CC_SHA256_Update(&hashContext, chunk.data(), static_cast<CC_LONG>(bytesToRead)) != 1))
            {
                return false;
            }
            remaining -= bytesToRead;
        }

        std::array<uint8_t, 32U> digest{};
        if (CC_SHA256_Final(digest.data(), &hashContext) != 1)
        {
            return false;
        }

        std::array<uint8_t, signatureSize> rawSignature{};
        if (!file.read(reinterpret_cast<char *>(rawSignature.data()), static_cast<std::streamsize>(rawSignature.size())))
        {
            return false;
        }
        const auto signature = EcdsaSignatureToDer(rawSignature);

        std::array<uint8_t, 65U> publicKeyBytes{};
        publicKeyBytes[0] = 0x04U;
        std::copy(publicX.begin(), publicX.end(), publicKeyBytes.begin() + 1);
        std::copy(publicY.begin(), publicY.end(), publicKeyBytes.begin() + 33);
        CFDataRef keyData = CFDataCreate(
            kCFAllocatorDefault,
            publicKeyBytes.data(),
            static_cast<CFIndex>(publicKeyBytes.size()));
        if (keyData == nullptr)
        {
            return false;
        }

        int keySize = 256;
        CFNumberRef keySizeNumber = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &keySize);
        if (keySizeNumber == nullptr)
        {
            CFRelease(keyData);
            return false;
        }
        const void *keys[] = {kSecAttrKeyType, kSecAttrKeyClass, kSecAttrKeySizeInBits};
        const void *values[] = {kSecAttrKeyTypeECSECPrimeRandom, kSecAttrKeyClassPublic, keySizeNumber};
        CFDictionaryRef attributes = CFDictionaryCreate(
            kCFAllocatorDefault,
            keys,
            values,
            static_cast<CFIndex>(std::size(keys)),
            &kCFTypeDictionaryKeyCallBacks,
            &kCFTypeDictionaryValueCallBacks);
        CFRelease(keySizeNumber);
        if (attributes == nullptr)
        {
            CFRelease(keyData);
            return false;
        }

        CFErrorRef keyError = nullptr;
        SecKeyRef publicKey = SecKeyCreateWithData(keyData, attributes, &keyError);
        CFRelease(attributes);
        CFRelease(keyData);
        if (keyError != nullptr)
        {
            CFRelease(keyError);
        }
        if (publicKey == nullptr)
        {
            return false;
        }

        CFDataRef digestData = CFDataCreate(
            kCFAllocatorDefault,
            digest.data(),
            static_cast<CFIndex>(digest.size()));
        CFDataRef signatureData = CFDataCreate(
            kCFAllocatorDefault,
            signature.data(),
            static_cast<CFIndex>(signature.size()));
        bool verified = false;
        if ((digestData != nullptr) && (signatureData != nullptr))
        {
            if (SecKeyIsAlgorithmSupported(
                    publicKey,
                    kSecKeyOperationTypeVerify,
                    kSecKeyAlgorithmECDSASignatureDigestX962SHA256))
            {
                CFErrorRef verifyError = nullptr;
                verified = SecKeyVerifySignature(
                    publicKey,
                    kSecKeyAlgorithmECDSASignatureDigestX962SHA256,
                    digestData,
                    signatureData,
                    &verifyError);
                if (verifyError != nullptr)
                {
                    CFRelease(verifyError);
                }
            }
        }

        if (digestData != nullptr)
        {
            CFRelease(digestData);
        }
        if (signatureData != nullptr)
        {
            CFRelease(signatureData);
        }
        CFRelease(publicKey);
        return verified;
    }

    std::string MacosAbstraction::GetOperatingSystemName()
    {
        return "macOS";
    }

    void MacosAbstraction::ClearConsole()
    {
        std::cout << "\033[2J\033[H" << std::flush;
    }

    std::optional<std::size_t> MacosAbstraction::GetConsoleWidth()
    {
        winsize terminalSize{};
        if ((ioctl(STDOUT_FILENO, TIOCGWINSZ, &terminalSize) == -1) || (terminalSize.ws_col == 0U))
        {
            return std::nullopt;
        }

        return terminalSize.ws_col;
    }

    void MacosAbstraction::SetConsoleCursorPosition(int row, int column)
    {
        const int terminalRow = std::min(std::max(row, 0), std::numeric_limits<int>::max() - 1) + 1;
        const int terminalColumn = std::min(std::max(column, 0), std::numeric_limits<int>::max() - 1) + 1;
        std::cout << "\033[" << terminalRow << ';' << terminalColumn << 'H' << std::flush;
    }

    void MacosAbstraction::OpenUrl(const std::string_view &url)
    {
        if (url.empty() || (url.find('\0') != std::string_view::npos))
        {
            return;
        }

        std::string output;
        std::ignore = RunProcess({"/usr/bin/open", std::string{url}}, 5000U, output, {});
    }

    void MacosAbstraction::ClipboardAccess(std::string &text, bool access)
    {
        if (access)
        {
            const std::string_view clipboardText{text};
            Detail::RunClipboardCommand("/usr/bin/pbcopy", &clipboardText, nullptr);
            return;
        }

        std::string clipboardText;
        if (Detail::RunClipboardCommand("/usr/bin/pbpaste", nullptr, &clipboardText))
        {
            text = std::move(clipboardText);
        }
    }
}

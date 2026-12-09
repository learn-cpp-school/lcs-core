/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "linux_abstraction.h"
#include "common_abstraction.h"
#include "clipboard_posix.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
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
            output.clear();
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
            for (const int descriptor : pipeDescriptors)
            {
                const int descriptorFlags = fcntl(descriptor, F_GETFD, 0);
                if ((descriptorFlags == -1) || (fcntl(descriptor, F_SETFD, descriptorFlags | FD_CLOEXEC) == -1))
                {
                    close(pipeDescriptors[0]);
                    close(pipeDescriptors[1]);
                    return ProgramStatus::FailedToStart;
                }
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
            bool ioError = false;
            int childStatus = 0;

            while (!childExited || !pipeClosed)
            {
                if (!cancelled && !timedOut)
                {
                    cancelled = stopToken.stop_requested();
                    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::steady_clock::now() - startTime)
                                             .count();
                    timedOut = !cancelled && (elapsed >= 0) && (static_cast<std::size_t>(elapsed) >= timeout);
                    if (cancelled || timedOut || ioError)
                    {
                        kill(-processId, SIGKILL);
                    }
                }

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
                    else if (errno == EINTR)
                    {
                        continue;
                    }
                    else if (errno != EAGAIN && errno != EWOULDBLOCK)
                    {
                        pipeClosed = true;
                        ioError = true;
                        if (!childExited)
                        {
                            kill(-processId, SIGKILL);
                        }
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

                if (!childExited || !pipeClosed)
                {
                    pollfd outputDescriptor{pipeDescriptors[0], POLLIN, 0};
                    const int pollResult = poll(&outputDescriptor, 1, 25);
                    if ((pollResult == -1) && (errno != EINTR))
                    {
                        ioError = true;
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
            if (ioError)
            {
                return ProgramStatus::Error;
            }
            return WIFEXITED(childStatus) && (WEXITSTATUS(childStatus) == 0)
                       ? ProgramStatus::Success
                       : ProgramStatus::Error;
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

        std::string Base64Encode(const std::vector<uint8_t> &data)
        {
            constexpr std::string_view alphabet{"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"};
            std::string encoded;
            encoded.reserve(((data.size() + 2U) / 3U) * 4U);
            for (std::size_t index = 0U; index < data.size(); index += 3U)
            {
                const std::size_t remaining = data.size() - index;
                const uint32_t first = data[index];
                const uint32_t second = remaining > 1U ? data[index + 1U] : 0U;
                const uint32_t third = remaining > 2U ? data[index + 2U] : 0U;
                const uint32_t value = (first << 16U) | (second << 8U) | third;
                encoded.push_back(alphabet[(value >> 18U) & 0x3fU]);
                encoded.push_back(alphabet[(value >> 12U) & 0x3fU]);
                encoded.push_back(remaining > 1U ? alphabet[(value >> 6U) & 0x3fU] : '=');
                encoded.push_back(remaining > 2U ? alphabet[value & 0x3fU] : '=');
            }
            return encoded;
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

        bool WriteBinaryFile(const std::filesystem::path &path, const std::vector<uint8_t> &data)
        {
            std::ofstream file(path, std::ios::binary | std::ios::trunc);
            if (!file)
            {
                return false;
            }
            file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
            return static_cast<bool>(file);
        }

        ProgramStatus DownloadWithSystemUtility(
            std::string_view url,
            std::string_view outputPath,
            std::string &output,
            std::stop_token stopToken)
        {
            std::string urlScheme{url.substr(0U, std::min<std::size_t>(url.size(), 8U))};
            std::transform(urlScheme.begin(), urlScheme.end(), urlScheme.begin(), [](unsigned char character)
                           { return static_cast<char>(std::tolower(character)); });
            if ((urlScheme != "https://") || (url.size() <= urlScheme.size()))
            {
                return ProgramStatus::FailedToStart;
            }

            const std::string destination{outputPath};
            const std::string urlArgument{url};
            const auto curlStatus = RunProcess(
                {"curl", "--disable", "--silent", "--show-error", "--fail", "--location",
                 "--proto", "=https", "--proto-redir", "=https", "--connect-timeout", "10",
                 "--max-time", "300", "--output", destination, "--", urlArgument},
                std::numeric_limits<std::size_t>::max(),
                output,
                stopToken);
            if (curlStatus != ProgramStatus::FailedToStart)
            {
                return curlStatus;
            }

            return RunProcess(
                {"wget", "--quiet", "--https-only", "--timeout=30", "--tries=1",
                 "--max-redirect=20", "--output-document", destination, "--", urlArgument},
                std::numeric_limits<std::size_t>::max(),
                output,
                stopToken);
        }
    }

    LinuxAbstraction::LinuxAbstraction()
    {
    }

    LinuxAbstraction::~LinuxAbstraction()
    {
        if (m_terminalSettingsSaved)
        {
            tcsetattr(STDIN_FILENO, TCSANOW, &m_originalTerminalSettings);
        }
    }

    ProgramStatus LinuxAbstraction::StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        std::vector<std::string> arguments;
        if (!ParseCommandLine(programPathAndArgs, arguments))
        {
            output.clear();
            return ProgramStatus::FailedToStart;
        }
        return RunProcess(arguments, timeout, output, stopToken);
    }

    ProgramStatus LinuxAbstraction::StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken)
    {
        std::vector<std::string> arguments;
        if (!ParseCommandLine(programPathAndArgs, arguments))
        {
            output.clear();
            return ProgramStatus::FailedToStart;
        }
        return StartProcessAsync(arguments, timeout, output, stopToken);
    }

    bool LinuxAbstraction::OpenFile(const std::string_view path)
    {
        if (path.empty() || (path.find('\0') != std::string_view::npos))
        {
            return false;
        }

        std::error_code error;
        const auto absolutePath = std::filesystem::absolute(std::filesystem::path{path}, error);
        if (error)
        {
            return false;
        }

        std::string output;
        return RunProcess({"xdg-open", absolutePath.string()}, 5000U, output, {}) == ProgramStatus::Success;
    }

    KeyInput LinuxAbstraction::GetKeyInput(bool blocking)
    {
        if (!m_terminalModeInitialized)
        {
            termios originalSettings{};
            if (tcgetattr(STDIN_FILENO, &originalSettings) == 0)
            {
                termios rawSettings = originalSettings;
                rawSettings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
                rawSettings.c_cc[VMIN] = 1;
                rawSettings.c_cc[VTIME] = 0;
                if (tcsetattr(STDIN_FILENO, TCSANOW, &rawSettings) != 0)
                {
                    return KeyInput::None;
                }

                m_originalTerminalSettings = originalSettings;
                m_terminalSettingsSaved = true;
            }

            m_terminalModeInitialized = true;
        }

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
            if ((poll(&escapeDescriptor, 1, 35) <= 0) || (read(STDIN_FILENO, &sequence[1], 1U) != 1))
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

    std::vector<uint8_t> LinuxAbstraction::DownloadFile(const std::string_view url)
    {
        if (url.empty() || (url.find('\0') != std::string_view::npos))
        {
            return {};
        }

        std::string output;
        const auto status = DownloadWithSystemUtility(url, "-", output, {});
        if (status != ProgramStatus::Success)
        {
            return {};
        }
        return std::vector<uint8_t>(output.begin(), output.end());
    }

    std::string LinuxAbstraction::GetRest(std::string url)
    {
        if (url.empty() || (url.find('\0') != std::string::npos))
        {
            return {};
        }

        std::string response;
        const auto status = RunProcess(
            {"curl", "--disable", "--silent", "--location", "--proto", "=http,https",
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

    bool LinuxAbstraction::DownloadFile(const std::string_view url, const std::string_view filePath, std::stop_token stopToken)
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
        const auto status = DownloadWithSystemUtility(url, temporaryPath.string(), output, stopToken);
        if ((status != ProgramStatus::Success) || stopToken.stop_requested())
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

    bool LinuxAbstraction::CheckSha256Signature(const std::string_view &path, const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY)
    {
        std::ifstream input{std::filesystem::path{path}, std::ios::binary | std::ios::ate};
        if (!input)
        {
            return false;
        }

        const std::streamoff fileSize = input.tellg();
        constexpr std::size_t signatureSize = 64U;
        if (fileSize < static_cast<std::streamoff>(signatureSize))
        {
            return false;
        }
        const std::streamoff payloadSize = fileSize - static_cast<std::streamoff>(signatureSize);
        input.seekg(0, std::ios::beg);
        if (!input)
        {
            return false;
        }

        std::array<char, 32U> directoryTemplate{};
        constexpr std::string_view temporaryDirectoryTemplate{"/tmp/lcs-signature-XXXXXX"};
        std::copy(temporaryDirectoryTemplate.begin(), temporaryDirectoryTemplate.end(), directoryTemplate.begin());
        char *temporaryDirectory = mkdtemp(directoryTemplate.data());
        if (temporaryDirectory == nullptr)
        {
            return false;
        }
        const std::filesystem::path temporaryPath{temporaryDirectory};
        const auto cleanup = [&temporaryPath]
        {
            std::error_code error;
            std::filesystem::remove_all(temporaryPath, error);
        };

        const auto payloadPath = temporaryPath / "payload";
        const auto publicKeyPath = temporaryPath / "public.pem";
        const auto signaturePath = temporaryPath / "signature.der";
        std::ofstream payloadFile(payloadPath, std::ios::binary | std::ios::trunc);
        if (!payloadFile)
        {
            cleanup();
            return false;
        }

        std::array<uint8_t, 16U * 1024U> chunk{};
        std::streamoff remaining = payloadSize;
        while (remaining > 0)
        {
            const auto bytesToRead = static_cast<std::streamsize>(
                std::min<std::streamoff>(remaining, static_cast<std::streamoff>(chunk.size())));
            if (!input.read(reinterpret_cast<char *>(chunk.data()), bytesToRead))
            {
                payloadFile.close();
                cleanup();
                return false;
            }
            payloadFile.write(reinterpret_cast<const char *>(chunk.data()), bytesToRead);
            if (!payloadFile)
            {
                payloadFile.close();
                cleanup();
                return false;
            }
            remaining -= bytesToRead;
        }
        payloadFile.close();
        if (!payloadFile)
        {
            cleanup();
            return false;
        }

        std::array<uint8_t, signatureSize> rawSignature{};
        if (!input.read(reinterpret_cast<char *>(rawSignature.data()), static_cast<std::streamsize>(rawSignature.size())))
        {
            cleanup();
            return false;
        }
        if (!WriteBinaryFile(signaturePath, EcdsaSignatureToDer(rawSignature)))
        {
            cleanup();
            return false;
        }

        std::vector<uint8_t> publicKeyDer{
            0x30U, 0x59U, 0x30U, 0x13U, 0x06U, 0x07U, 0x2aU, 0x86U, 0x48U, 0xceU, 0x3dU, 0x02U, 0x01U,
            0x06U, 0x08U, 0x2aU, 0x86U, 0x48U, 0xceU, 0x3dU, 0x03U, 0x01U, 0x07U, 0x03U, 0x42U, 0x00U,
            0x04U};
        publicKeyDer.insert(publicKeyDer.end(), publicX.begin(), publicX.end());
        publicKeyDer.insert(publicKeyDer.end(), publicY.begin(), publicY.end());
        std::string publicKeyPem{"-----BEGIN PUBLIC KEY-----\n"};
        const std::string encodedKey = Base64Encode(publicKeyDer);
        for (std::size_t index = 0U; index < encodedKey.size(); index += 64U)
        {
            publicKeyPem.append(encodedKey, index, 64U);
            publicKeyPem.push_back('\n');
        }
        publicKeyPem += "-----END PUBLIC KEY-----\n";
        {
            std::ofstream publicKeyFile(publicKeyPath, std::ios::binary | std::ios::trunc);
            if (!publicKeyFile || !publicKeyFile.write(publicKeyPem.data(), static_cast<std::streamsize>(publicKeyPem.size())))
            {
                cleanup();
                return false;
            }
        }

        std::string output;
        const ProgramStatus status = RunProcess(
            {"openssl", "dgst", "-sha256", "-verify", publicKeyPath.string(),
             "-signature", signaturePath.string(), payloadPath.string()},
            5000U,
            output,
            {});
        cleanup();
        return status == ProgramStatus::Success;
    }

    std::string LinuxAbstraction::GetOperatingSystemName()
    {
        return "Linux";
    }

    void LinuxAbstraction::ClearConsole()
    {
        std::cout << "\033[2J\033[H" << std::flush;
    }

    std::optional<std::size_t> LinuxAbstraction::GetConsoleWidth()
    {
        winsize terminalSize{};
        if ((ioctl(STDOUT_FILENO, TIOCGWINSZ, &terminalSize) == -1) || (terminalSize.ws_col == 0U))
        {
            return std::nullopt;
        }

        return terminalSize.ws_col;
    }

    void LinuxAbstraction::SetConsoleCursorPosition(int row, int column)
    {
        const int terminalRow = std::min(std::max(row, 0), std::numeric_limits<int>::max() - 1) + 1;
        const int terminalColumn = std::min(std::max(column, 0), std::numeric_limits<int>::max() - 1) + 1;
        std::cout << "\033[" << terminalRow << ';' << terminalColumn << 'H' << std::flush;
    }

    void LinuxAbstraction::OpenUrl(const std::string_view &url)
    {
        if (url.empty() || (url.find('\0') != std::string_view::npos))
        {
            return;
        }
        std::string output;
        std::ignore = RunProcess({"xdg-open", std::string{url}}, 5000U, output, {});
    }

    void LinuxAbstraction::ClipboardAccess(std::string &text, bool access)
    {
        constexpr std::array<const char *, 3U> copyCommands{
            "wl-copy",
            "xclip -selection clipboard -i",
            "xsel --clipboard --input"};
        constexpr std::array<const char *, 3U> pasteCommands{
            "wl-paste --no-newline",
            "xclip -selection clipboard -o",
            "xsel --clipboard --output"};

        if (access)
        {
            const std::string_view clipboardText{text};
            for (const char *command : copyCommands)
            {
                if (Detail::RunClipboardCommand(command, &clipboardText, nullptr))
                {
                    return;
                }
            }
            return;
        }

        for (const char *command : pasteCommands)
        {
            std::string clipboardText;
            if (Detail::RunClipboardCommand(command, nullptr, &clipboardText))
            {
                text = std::move(clipboardText);
                return;
            }
        }
    }
}

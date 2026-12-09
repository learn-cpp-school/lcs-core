/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef CLIPBOARD_POSIX_H
#define CLIPBOARD_POSIX_H

#include <cstdio>
#include <pthread.h>
#include <signal.h>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <time.h>
#include <utility>

namespace Lcs::Core::Abstraction::Detail
{
    inline bool RunClipboardCommand(const char *command, const std::string_view *input, std::string *output)
    {
        FILE *process = popen(command, input == nullptr ? "r" : "w");
        if (process == nullptr)
        {
            return false;
        }

        if (input != nullptr)
        {
            sigset_t pipeSignal;
            sigset_t previousSignalMask;
            sigset_t pendingSignals;
            if ((sigemptyset(&pipeSignal) != 0) ||
                (sigaddset(&pipeSignal, SIGPIPE) != 0) ||
                (pthread_sigmask(SIG_BLOCK, &pipeSignal, &previousSignalMask) != 0))
            {
                pclose(process);
                return false;
            }

            const bool pipeSignalWasPending =
                (sigpending(&pendingSignals) == 0) && (sigismember(&pendingSignals, SIGPIPE) == 1);
            const bool writeSucceeded =
                input->empty() || (fwrite(input->data(), 1U, input->size(), process) == input->size());
            const bool flushSucceeded = fflush(process) == 0;
            const int processStatus = pclose(process);

            if (!pipeSignalWasPending &&
                (sigpending(&pendingSignals) == 0) &&
                (sigismember(&pendingSignals, SIGPIPE) == 1))
            {
                const timespec noWait{0, 0};
                sigtimedwait(&pipeSignal, nullptr, &noWait);
            }
            pthread_sigmask(SIG_SETMASK, &previousSignalMask, nullptr);

            return writeSucceeded && flushSucceeded &&
                   (processStatus != -1) && WIFEXITED(processStatus) && (WEXITSTATUS(processStatus) == 0);
        }

        std::string clipboardText;
        char buffer[4096U];
        while (true)
        {
            const std::size_t bytesRead = fread(buffer, 1U, sizeof(buffer), process);
            clipboardText.append(buffer, bytesRead);
            if (bytesRead < sizeof(buffer))
            {
                if (feof(process) != 0)
                {
                    break;
                }
                if (ferror(process) != 0)
                {
                    pclose(process);
                    return false;
                }
            }
        }

        const int processStatus = pclose(process);
        if ((processStatus == -1) || !WIFEXITED(processStatus) || (WEXITSTATUS(processStatus) != 0))
        {
            return false;
        }

        *output = std::move(clipboardText);
        return true;
    }
}

#endif

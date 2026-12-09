/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef MACOS_ABSTRACTION_H
#define MACOS_ABSTRACTION_H

#include "common_abstraction.h"

#include <stop_token>
#include <vector>

namespace Lcs::Core::Abstraction
{
    /**
     * @brief Macos abstraction module class.
     */
    class MacosAbstraction : public CommonAbstraction
    {
    public:
        MacosAbstraction();
        ~MacosAbstraction() override;

        ProgramStatus StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken = {}) override;
        ProgramStatus StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken = {}) override;
        bool OpenFile(const std::string_view path) override;
        KeyInput GetKeyInput(bool blocking) override;
        std::vector<uint8_t> DownloadFile(const std::string_view url) override;
        std::string GetRest(std::string url) override;
        bool DownloadFile(const std::string_view url, const std::string_view path, std::stop_token stopToken = {}) override;
        virtual bool CheckSha256Signature(const std::string_view &content, const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY) override;
        std::string GetOperatingSystemName() override;
        void ClearConsole() override;
        std::optional<std::size_t> GetConsoleWidth() override;
        void SetConsoleCursorPosition(int row, int column) override;
        void OpenUrl(const std::string_view& url) override;
        void ClipboardAccess(std::string &text, bool access) override;
    };
}

#endif
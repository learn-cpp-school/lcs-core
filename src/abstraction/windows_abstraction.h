/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef WINDOWS_ABSTRACTION_H
#define WINDOWS_ABSTRACTION_H

#include "common_abstraction.h"

#include <windows.h>
#include <bcrypt.h>
#include <stop_token>
#include <vector>

namespace Lcs::Core::Abstraction
{
    /**
     * @brief WindowsAbstraction abstraction module class.
     */
    class WindowsAbstraction : public CommonAbstraction
    {
    public:
        WindowsAbstraction();
        ~WindowsAbstraction() override;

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
        void OpenUrl(const std::string_view &url) override;
        void ClipboardAccess(std::string &text, bool access) override;

        /**
         * @brief RAII wrapper for SHA-256 signature verification.
         */
        class Sha256Verifier
        {
        public:
            Sha256Verifier(const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY);
            ~Sha256Verifier();

            bool Verify(const std::string_view &path);
            bool IsInitialized() const
            {
                return m_initialized;
            }

        private:
            bool m_initialized{false};               ///< Flag indicating whether the verifier is initialized successfully.
            BCRYPT_KEY_HANDLE m_keyHandle{nullptr};  ///< Handle to the public key for signature verification.
            BCRYPT_ALG_HANDLE m_algoHandle{nullptr}; ///< Handle to the algorithm provider for signature verification.
        };
    };
}

#endif
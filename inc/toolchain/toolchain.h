/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef TOOLCHAIN_H
#define TOOLCHAIN_H

#include "../version.h"

#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace Lcs::Core::Toolchain
{
    /**
     * @brief Represents a toolchain.
     */
    class Toolchain
    {
    public:
        Toolchain(std::string_view path);

        bool Compile(const std::vector<std::string_view> &sourceFiles, const std::vector<std::string_view> &includeFiles, const std::string_view outputPath, std::string &output, std::stop_token token = {});

        bool Compile(const std::vector<std::string_view> &sourceFiles, const std::vector<std::string_view> &includeFiles, const std::string_view outputPath, std::stop_token token = {})
        {
            std::string output;

            return Compile(sourceFiles, includeFiles, outputPath, output, token);
        }

        const std::string_view GetName() const { return m_name; }
        std::string_view GetPath() const { return m_path; }
        Version GetVersion() const { return m_version; }

        static std::vector<std::string> GetToolchainsCommand()
        {
            std::vector<std::string> toolchainsCommand{};

            toolchainsCommand.push_back(GccCommand);
            toolchainsCommand.push_back(ClangCommand);
            toolchainsCommand.push_back(MsvcCommand);

            return toolchainsCommand;
        }

    private:
        /** @brief Represents the toolchains supported. */
        enum class ToolchainTarget
        {
            Unknown = 0, ///< Unknown toolchain target.
            GCC,         ///< Toolchain target is GCC.
            Clang,       ///< Toolchain target is Clang.
            MSVC         ///< Toolchain target is MSVC.
        };

        Version RetrieveVersion() const;

        ToolchainTarget DetermineTarget(const std::string_view path)
        {
            if (std::string(path).contains(ClangCommand))
            {
                return ToolchainTarget::Clang;
            }
            else if (std::string(path).contains(GccCommand))
            {
                return ToolchainTarget::GCC;
            }
            else if (std::string(path).contains(MsvcCommand))
            {
                return ToolchainTarget::MSVC;
            }

            return ToolchainTarget::Unknown;
        }

        static constexpr std::size_t CompileTimeout = 10000U;
        static constexpr std::size_t RetrieveVersionTimeout = 5000U;
        static inline const std::string GccCommand = "g++";
        static inline const std::string ClangCommand = "clang++";
        static inline const std::string MsvcCommand = "cl";

        ToolchainTarget m_target{ToolchainTarget::Unknown}; ///< Toolchain target.
        std::string m_name{};                               ///< Toolchain name.
        std::string m_path{};                               ///< Toolchain path.
        Version m_version{};                                ///< Toolchain version.
    };
}

#endif
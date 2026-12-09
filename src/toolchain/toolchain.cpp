/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/toolchain/toolchain.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/utils/utils.h"

#include <iostream>
#include <cctype>

namespace Lcs::Core::Toolchain
{
    Toolchain::Toolchain(std::string_view path)
    {
        m_target = DetermineTarget(path);
        m_path = std::string(path);
        m_version = RetrieveVersion();

        switch (m_target)
        {
        case ToolchainTarget::GCC:
            m_name = "GCC";
            break;
        case ToolchainTarget::Clang:
            m_name = "Clang";
            break;
        case ToolchainTarget::MSVC:
            m_name = "MSVC";
            break;
        default:
            m_name = "???";
            break;
        }

        m_name += " " + m_version.ToString();
    }

    bool Toolchain::Compile(const std::vector<std::string_view> &sourceFiles, const std::vector<std::string_view> &includeFiles, const std::string_view outputPath, std::string &output, std::stop_token token)
    {
        std::string command{GetPath()};

        switch (m_target)
        {
        case ToolchainTarget::GCC:
        case ToolchainTarget::Clang:
        {

            for (const auto &file : sourceFiles)
            {
                command += " " + std::string(file);
            }
            for (const auto &file : includeFiles)
            {
                command += " -I" + std::string(file);
            }

            command += " -o " + std::string(outputPath);
        }
        break;
        case ToolchainTarget::MSVC:
        {
            for (const auto &file : includeFiles)
            {
                command += " /I" + std::string(file);
            }
            for (const auto &file : sourceFiles)
            {
                command += " " + std::string(file);
            }

            command += " /nologo /Fe:" + std::string(outputPath);
        }
        break;
        default:
            return false;
        }

        auto status = Abstraction::AbstractionFactory::GetInstance()->StartProgram(command, RetrieveVersionTimeout, output, token);

        return status == Abstraction::ProgramStatus::Success;
    }

    Version Toolchain::RetrieveVersion() const
    {
        std::string command{GetPath()};
        std::string output;

        switch (m_target)
        {
        case ToolchainTarget::GCC:
        case ToolchainTarget::Clang:
            command += " --version";
            break;
        case ToolchainTarget::MSVC:
            break;
        default:
            return Version{0, 0, 0};
        }

        auto status = Abstraction::AbstractionFactory::GetInstance()->StartProgram(command, CompileTimeout, output);

        if (status == Abstraction::ProgramStatus::Success)
        {
            return Utils::VersionExtractor::ExtractVersion(output);
        }

        return Version{0, 0, 0};
    }
}

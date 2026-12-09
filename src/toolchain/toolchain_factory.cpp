/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/toolchain/toolchain_factory.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/toolchain/toolchain.h"
#include "../../inc/utils/bytes_utils.h"

#include <iostream>

namespace Lcs::Core::Toolchain
{
    const std::string ToolchainFactory::ToolchainFilePath{"toolchain.clcs"};
    Result ToolchainFactory::m_result{Result::None};
    uint16_t ToolchainFactory::m_selected{NoToolchain};
    std::vector<std::shared_ptr<Toolchain>> ToolchainFactory::m_instances{};
    LoadState ToolchainFactory::m_loadState{LoadState::New};

    void ToolchainFactory::Load()
    {
        auto buffer = Abstraction::AbstractionFactory::GetInstance()->ReadFileContentAsBinary(Data::DataFactory::To(ToolchainFilePath));

        if (!buffer.empty())
        {
            auto ret = Deserialize(buffer);

            if (ret)
            {
                m_loadState = LoadState::LoadingSucceeded;
            }
            else
            {
                m_loadState = LoadState::LoadingFailed;
            }

            CheckToolchains();
        }
        else
        {
            m_loadState = LoadState::New;
        }

        Save();
    }

    void ToolchainFactory::Save()
    {
        std::vector<uint8_t> buffer{};
        Serialize(buffer);
        std::ignore = Abstraction::AbstractionFactory::GetInstance()->WriteFileContent(Data::DataFactory::To(ToolchainFilePath), buffer);
    }

    void ToolchainFactory::DetectToolchains(std::stop_token token)
    {
        auto toolchainCommands = Toolchain::GetToolchainsCommand();
        for (auto &toolchainCommand : Toolchain::GetToolchainsCommand())
        {
            AddToolchain(toolchainCommand, token);
        }

        // Force result to Success
        m_result = Result::Success;

        Save();
    }

    void ToolchainFactory::SetToolchain(const std::string_view path)
    {
        for (auto i = 0U; i < m_instances.size(); ++i)
        {
            if (m_instances[i]->GetPath() == std::string(path))
            {
                m_selected = i;
                break;
            }
        }

        Save();
    }

    void ToolchainFactory::AddToolchain(const std::string_view path, std::stop_token token)
    {
        auto status = Abstraction::AbstractionFactory::GetInstance()->StartProgram(path, TryToolchainTimeout, token);

        if ((status != Abstraction::ProgramStatus::Success) && (status != Abstraction::ProgramStatus::Error))
        {
            m_result = Result::Failed;

            return;
        }

        auto toolchain = std::make_shared<Toolchain>(path);

        for (auto &instance : m_instances)
        {
            if (instance->GetName() == toolchain->GetName())
            {
                m_result = Result::AlreadyExists;

                return;
            }
        }

        m_instances.push_back(toolchain);
        Save();
        m_result = Result::Success;
    }

    void ToolchainFactory::RemoveToolchain(const std::string_view path)
    {
        for (auto i = 0U; i < m_instances.size(); ++i)
        {
            if (m_instances[i]->GetPath() == std::string(path))
            {
                m_instances.erase(m_instances.begin() + i);
                break;
            }
        }

        // If no toolchain is available, force the settings to NoToolchain and save it
        if (m_instances.size() == 0U)
        {
            m_selected = NoToolchain;
        }

        Save();
    }

    bool ToolchainFactory::Deserialize(const std::vector<uint8_t> &buffer)
    {
        std::size_t index = 0U;
        std::size_t bufferLength = buffer.size();
        auto version = Version::ToVersion(buffer.data(), bufferLength, index);

        if (version.major != Core::GetToolchainsVersion().major)
        {
            // Stop deserialization if major versions mismatch
            return false;
        }

        try
        {
            m_selected = Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index);

            while (true)
            {
                auto pathLength = Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index);
                AddToolchain(Utils::BytesUtils::BytesTo<std::string>(buffer.data(), bufferLength, index, pathLength));
            }
        }
        catch (const std::exception &)
        {
            // Finished
        }

        return true;
    }

    void ToolchainFactory::Serialize(std::vector<uint8_t> &buffer)
    {
        Core::GetToolchainsVersion().Serialize(buffer);
        Utils::BytesUtils::ToBytes(m_selected, buffer);
        for (const auto &instance : m_instances)
        {
            auto path = std::string(instance->GetPath());
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(path.length()), buffer);
            Utils::BytesUtils::ToBytes(path, buffer);
        }
    }

    void ToolchainFactory::CheckToolchains()
    {
        // If selected toolchain does not exist, force to 0
        if (m_selected >= m_instances.size())
        {
            m_selected = 0U;
        }

        // If no toolchain is available, force the settings to NoToolchain and save it
        if (m_instances.size() == 0U)
        {
            m_selected = NoToolchain;
        }
    }
}

/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/exercise.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/toolchain/toolchain_factory.h"
#include "../../inc/settings/settings_factory.h"
#include "../../inc/utils/mixed_string.h"

#include <iostream>

namespace Lcs::Core::Package
{
    const std::string Exercise::UserSource{"user"};
    const std::string Exercise::SourceExtension{".cpp"};
    const std::string Exercise::HeaderExtension{".h"};
    const std::string Exercise::Binary{"exercise"};

    Exercise::Exercise(MetadataEntry &entry)
        : m_result(ExerciseResult::None),
          m_workingFolderName(),
          m_name(),
          m_description(),
          m_baseCode(),
          m_solutionCode(),
          m_complementaryCode(),
          m_sourceCode(),
          m_headerCode(),
          m_userSource(),
          m_buildOutput(),
          m_runtimeOutput()
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();

        m_workingFolderName = Data::DataFactory::To(Utils::MixedString(entry.RetrieveName()).Substitute(' ', '_').ToString());

        auto ret = abstraction->MkDirectory(m_workingFolderName);
        if (!ret)
        {
            std::cerr << "Failed to open " << m_workingFolderName << "." << std::endl;
            m_result = ExerciseResult::InitializationFailed;

            return;
        }

        auto object = entry.RetrieveObject();
        FileEntry *file = nullptr;

        for (const auto &content : object->GetContent())
        {
            std::string fileContent{};
            auto dataContent = content.GetData();
            auto writeFile = true;

            if (std::holds_alternative<ContentDataDescription>(dataContent))
            {
                file = &m_description;
                fileContent = std::get<ContentDataDescription>(dataContent).text;
                writeFile = false;
            }
            else if (std::holds_alternative<ContentDataBaseCode>(dataContent))
            {
                file = &m_baseCode;
                fileContent = std::get<ContentDataBaseCode>(dataContent).code;
            }
            else if (std::holds_alternative<ContentDataSolutionCode>(dataContent))
            {
                file = &m_solutionCode;
                fileContent = std::get<ContentDataSolutionCode>(dataContent).code;
            }
            else if (std::holds_alternative<ContentDataComplementaryCode>(dataContent))
            {
                m_complementaryCode.push_back({});
                file = &m_complementaryCode[m_complementaryCode.size() - 1U];
                fileContent = std::get<ContentDataComplementaryCode>(dataContent).code;
            }
            else if (std::holds_alternative<ContentDataSources>(dataContent))
            {
                m_sourceCode.push_back({});
                file = &m_sourceCode[m_sourceCode.size() - 1U];
                fileContent = std::get<ContentDataSources>(dataContent).code;
            }
            else if (std::holds_alternative<ContentDataHeaders>(dataContent))
            {
                m_headerCode.push_back({});
                file = &m_headerCode[m_headerCode.size() - 1U];
                fileContent = std::get<ContentDataHeaders>(dataContent).code;
            }

            file->name = content.GetName();
            file->content = fileContent;
            file->path = m_workingFolderName + "/" + file->name;

            if (writeFile)
            {
                ret = abstraction->WriteFileContent(file->path, std::vector<uint8_t>(file->content.begin(), file->content.end()));
                if (!ret)
                {
                    std::cerr << "Failed to write " << file->path << "." << std::endl;
                    m_result = ExerciseResult::InitializationFailed;

                    return;
                }
            }
        }

        // User source
        if (m_baseCode.name.contains(SourceExtension))
        {
            m_userSource.name = UserSource + SourceExtension;
        }
        else
        {
            m_userSource.name = UserSource + HeaderExtension;
        }
        m_userSource.content = m_baseCode.content;
        m_userSource.path = m_workingFolderName + "/" + m_userSource.name;

        ret = abstraction->WriteFileContent(m_userSource.path, std::vector<uint8_t>(m_userSource.content.begin(), m_userSource.content.end()));
        if (!ret)
        {
            std::cerr << "Failed to write " << m_userSource.path << "." << std::endl;
            m_result = ExerciseResult::InitializationFailed;

            return;
        }
    }

    Exercise::~Exercise()
    {
        if (!Settings::SettingsFactory::GetInstance()->GetValue<bool>(Settings::SettingId::KeepExerciseFolder))
        {
            std::ignore = Abstraction::AbstractionFactory::GetInstance()->RmDirectory(m_workingFolderName);
        }
    }

    void Exercise::CheckUserSolution(std::stop_token token)
    {
        auto toolchain = Toolchain::ToolchainFactory::GetToolchain();

        m_buildOutput.clear();
        m_runtimeOutput.clear();

        std::vector<std::string_view> sources{};

        if (m_userSource.path.contains(SourceExtension))
        {
            sources.push_back(m_userSource.path);
        }

        for (const auto &source : m_complementaryCode)
        {
            if (source.path.contains(SourceExtension))
            {
                sources.push_back(source.path);
            }
        }

        for (const auto &source : m_sourceCode)
        {
            sources.push_back(source.path);
        }

        if (!toolchain->Compile(sources, {}, GetBinaryPath(), m_buildOutput, token))
        {
            m_result = ExerciseResult::CompilationError;

            return;
        }

        auto status = Abstraction::AbstractionFactory::GetInstance()->StartProgram(GetBinaryPath(), StartUserProgramTimeout, m_runtimeOutput, token);

        if (status == Abstraction::ProgramStatus::Timeout)
        {
            m_result = ExerciseResult::TimeoutError;

            return;
        }
        else if (status == Abstraction::ProgramStatus::Success)
        {
            m_result = ExerciseResult::Correct;

            return;
        }
        else
        {
            m_result = ExerciseResult::RuntimeError;

            return;
        }
    }

    void Exercise::ResetUserCode()
    {
        std::ignore = Abstraction::AbstractionFactory::GetInstance()->WriteFileContent(m_userSource.path, std::vector<uint8_t>(m_userSource.content.begin(), m_userSource.content.end()));
        for (const auto &source : m_complementaryCode)
        {
            std::ignore = Abstraction::AbstractionFactory::GetInstance()->WriteFileContent(source.path, std::vector<uint8_t>(source.content.begin(), source.content.end()));
        }
    }
}

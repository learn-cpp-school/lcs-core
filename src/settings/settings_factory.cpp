/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/settings/settings_factory.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/utils/bytes_utils.h"

namespace Lcs::Core::Settings
{
    const std::string SettingsFactory::SettingsFilePath{"settings.clcs"};
    std::shared_ptr<Settings> SettingsFactory::m_instance{nullptr};
    LoadState SettingsFactory::m_loadState{LoadState::New};

    void SettingsFactory::Load()
    {
        auto buffer = Abstraction::AbstractionFactory::GetInstance()->ReadFileContentAsBinary(Data::DataFactory::To(SettingsFilePath));

        m_instance = std::make_shared<Settings>();

        if (!buffer.empty())
        {
            auto ret = m_instance->Deserialize(buffer);

            m_loadState = ret ? LoadState::LoadingSucceeded : LoadState::LoadingFailed;
        }
        else
        {
            m_loadState = LoadState::New;
        }

        Save();
    }

    void SettingsFactory::Save()
    {
        if (m_instance != nullptr)
        {
            std::vector<uint8_t> buffer{};
            m_instance->Serialize(buffer);
            std::ignore = Abstraction::AbstractionFactory::GetInstance()->WriteFileContent(Data::DataFactory::To(SettingsFilePath), buffer);
        }
    }
}

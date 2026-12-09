/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include "setting.h"
#include "../../inc/core.h"
#include "../../inc/utils/bytes_utils.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Lcs::Core::Settings
{
    /**
     * @brief Represents a setting identifier.
     */
    enum class SettingId : uint16_t
    {
        ShowNotice = 0U,    ///< Show notice setting.
        KeepExerciseFolder, ///< Keep exercise folder setting.
        Width,              ///< Width setting.
        LinesPerPage,       ///< Maximum lines per page setting.
        EditorPath,         ///< Editor path setting.
        ShowExercises,      ///< Show exercises setting.
        ShowQuizzes,        ///< Show quizzes setting.
        ShowLinks           ///< Show links setting.
    };

    /**
     * @brief Represents the list of settings.
     */
    class Settings
    {
    public:
        template <typename T>
        T GetValue(SettingId id)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                switch (id)
                {
                case SettingId::ShowNotice:
                    return m_showNotice.GetValue();
                case SettingId::KeepExerciseFolder:
                    return m_keepExerciseFolder.GetValue();
                case SettingId::ShowExercises:
                    return m_showExercises.GetValue();
                case SettingId::ShowQuizzes:
                    return m_showQuizzes.GetValue();
                case SettingId::ShowLinks:
                    return m_showLinks.GetValue();
                default:
                    return T{};
                }
            }
            else if constexpr (std::is_same_v<T, uint16_t>)
            {
                switch (id)
                {
                case SettingId::Width:
                    return m_width.GetValue();
                case SettingId::LinesPerPage:
                    return m_linesPerPage.GetValue();
                default:
                    return T{};
                }
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                switch (id)
                {
                case SettingId::EditorPath:
                    return m_editorPath.GetValue();
                default:
                    return T{};
                }
            }
            else
            {
                return T{};
            }
        }

        template <typename T>
        void SetValue(SettingId id, T value)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                switch (id)
                {
                case SettingId::ShowNotice:
                    return m_showNotice.SetValue(value);
                case SettingId::KeepExerciseFolder:
                    return m_keepExerciseFolder.SetValue(value);
                case SettingId::ShowExercises:
                    return m_showExercises.SetValue(value);
                case SettingId::ShowQuizzes:
                    return m_showQuizzes.SetValue(value);
                case SettingId::ShowLinks:
                    return m_showLinks.SetValue(value);
                default:
                    break;
                }
            }
            else if constexpr (std::is_same_v<T, uint16_t>)
            {
                switch (id)
                {
                case SettingId::Width:
                    return m_width.SetValue(value);
                case SettingId::LinesPerPage:
                    return m_linesPerPage.SetValue(value);
                default:
                    break;
                }
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                switch (id)
                {
                case SettingId::EditorPath:
                    return m_editorPath.SetValue(value);
                default:
                    break;
                }
            }
            else
            {
                // Nothing to do
            }
        }

        bool Deserialize(const std::vector<uint8_t> &buffer)
        {
            try
            {
                std::size_t index = 0U;
                std::size_t bufferLength = buffer.size();
                auto version = Version::ToVersion(buffer.data(), bufferLength, index);

                if (version.major != Core::GetSettingsVersion().major)
                {
                    // Stop deserialization if major versions mismatch
                    return false;
                }

                while (true)
                {
                    auto id = static_cast<SettingId>(Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index));

                    switch (id)
                    {
                    case SettingId::ShowNotice:
                        m_showNotice = Setting<bool>(Utils::BytesUtils::BytesTo<bool>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::KeepExerciseFolder:
                        m_keepExerciseFolder = Setting<bool>(Utils::BytesUtils::BytesTo<bool>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::Width:
                        m_width = Setting<uint16_t>(Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::LinesPerPage:
                        m_linesPerPage = Setting<uint16_t>(Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::EditorPath:
                    {
                        auto length = Utils::BytesUtils::BytesTo<uint16_t>(buffer.data(), bufferLength, index);
                        m_editorPath = Setting<std::string>(Utils::BytesUtils::BytesTo<std::string>(buffer.data(), bufferLength, index, length));
                        break;
                    }
                    case SettingId::ShowExercises:
                        m_showExercises = Setting<bool>(Utils::BytesUtils::BytesTo<bool>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::ShowQuizzes:
                        m_showQuizzes = Setting<bool>(Utils::BytesUtils::BytesTo<bool>(buffer.data(), bufferLength, index));
                        break;
                    case SettingId::ShowLinks:
                        m_showLinks = Setting<bool>(Utils::BytesUtils::BytesTo<bool>(buffer.data(), bufferLength, index));
                        break;
                    }
                }
            }
            catch (const std::exception &)
            {
                // Finished
            }

            return true;
        }

        void Serialize(std::vector<uint8_t> &buffer)
        {
            auto editorPath = m_editorPath.GetValue();

            Core::GetSettingsVersion().Serialize(buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::ShowNotice), buffer);
            Utils::BytesUtils::ToBytes(m_showNotice.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::KeepExerciseFolder), buffer);
            Utils::BytesUtils::ToBytes(m_keepExerciseFolder.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::Width), buffer);
            Utils::BytesUtils::ToBytes(m_width.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::LinesPerPage), buffer);
            Utils::BytesUtils::ToBytes(m_linesPerPage.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::EditorPath), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(editorPath.size()), buffer);
            Utils::BytesUtils::ToBytes(editorPath, buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::ShowExercises), buffer);
            Utils::BytesUtils::ToBytes(m_showExercises.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::ShowQuizzes), buffer);
            Utils::BytesUtils::ToBytes(m_showQuizzes.GetValue(), buffer);
            Utils::BytesUtils::ToBytes(static_cast<uint16_t>(SettingId::ShowLinks), buffer);
            Utils::BytesUtils::ToBytes(m_showLinks.GetValue(), buffer);
        }

    private:
        Setting<bool> m_showNotice{true};         ///< Show notice setting.
        Setting<bool> m_keepExerciseFolder{true}; ///< Keep exercise folder setting.
        Setting<uint16_t> m_width{100U};          ///< Width setting.
        Setting<uint16_t> m_linesPerPage{10U};    ///< Maximum lines per page setting.
        Setting<std::string> m_editorPath{""};    ///< Editor path setting.
        Setting<bool> m_showExercises{true};      ///< Show exercises setting.
        Setting<bool> m_showQuizzes{true};        ///< Show quizzes setting.
        Setting<bool> m_showLinks{true};          ///< Show links setting.
    };
}

#endif
/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef SETTINGS_FACTORY_H
#define SETTINGS_FACTORY_H

#include "settings.h"
#include "../../inc/core.h"

#include <memory>
#include <string>

namespace Lcs::Core::Settings
{
    /**
     * @brief Provides access to settings.
     */
    class SettingsFactory
    {
    public:
        static void Load();
        static void Save();

        static LoadState GetLoadState()
        {
            return m_loadState;
        }

        static std::shared_ptr<Settings> GetInstance()
        {
            return m_instance;
        }

    private:
        static const std::string SettingsFilePath;

        static std::shared_ptr<Settings> m_instance;
        static LoadState m_loadState;
    };
}

#endif
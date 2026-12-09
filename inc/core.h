/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef CORE_H
#define CORE_H

#include "version.h"

#define CORE_VERSION_MAJOR 0U
#define CORE_VERSION_MINOR 0U
#define CORE_VERSION_PATCH 0U

#define SETTINGS_VERSION_MAJOR 0U
#define SETTINGS_VERSION_MINOR 0U
#define SETTINGS_VERSION_PATCH 0U

#define TOOLCHAINS_VERSION_MAJOR 0U
#define TOOLCHAINS_VERSION_MINOR 0U
#define TOOLCHAINS_VERSION_PATCH 0U

#define SAVE_VERSION_MAJOR 0U
#define SAVE_VERSION_MINOR 0U
#define SAVE_VERSION_PATCH 0U

namespace Lcs::Core
{
    /**
     * @brief List of load states.
     */
    enum class LoadState
    {
        New,              ///< When the object had to be created from scratch.
        LoadingSucceeded, ///< When the object has been loaded successfully.
        LoadingFailed     ///< When the object has not been loaded successfully.
    };

    /**
     * @brief Provides the different versions handled by the core.
     */
    class Core
    {
    public:
        static Version GetCoreVersion()
        {
            return Version{CORE_VERSION_MAJOR, CORE_VERSION_MINOR, CORE_VERSION_PATCH};
        }

        static Version GetSettingsVersion()
        {
            return Version{SETTINGS_VERSION_MAJOR, SETTINGS_VERSION_MINOR, SETTINGS_VERSION_PATCH};
        }

        static Version GetToolchainsVersion()
        {
            return Version{TOOLCHAINS_VERSION_MAJOR, TOOLCHAINS_VERSION_MINOR, TOOLCHAINS_VERSION_PATCH};
        }

        static Version GetSaveVersion()
        {
            return Version{SAVE_VERSION_MAJOR, SAVE_VERSION_MINOR, SAVE_VERSION_PATCH};
        }
    };
}

#endif
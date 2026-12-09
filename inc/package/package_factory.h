/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef PACKAGE_FACTORY_H
#define PACKAGE_FACTORY_H

#include "../../inc/package/metadata_entry.h"
#include "../../inc/core.h"

#include <cstdint>
#include <memory>
#include <string>

namespace Lcs::Core::Package
{
    /**
     * @brief Provides access to package.
     */
    class PackageFactory
    {
    public:
        static void Load();
        static void Save();

        static LoadState GetLoadState()
        {
            return m_loadState;
        }

    private:
        static bool Deserialize(const std::vector<uint8_t> &buffer);
        static void Serialize(std::vector<uint8_t> &buffer);
        static void Serialize(const MetadataEntry& entry, std::vector<uint8_t> &buffer);

        static const std::string ProgressFilePath;
        static LoadState m_loadState;
    };
}

#endif
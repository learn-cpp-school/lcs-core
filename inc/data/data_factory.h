/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef DATA_FACTORY_H
#define DATA_FACTORY_H

#include <string>

namespace Lcs::Core::Data
{
    /**
     * @brief Provides helper method to manage the data folder.
     */
    class DataFactory
    {
    public:
        static bool Init();
        static std::string To(const std::string file);

    private:
        static const std::string DataFolderPath;

        static inline bool m_init{false};
    };
}

#endif
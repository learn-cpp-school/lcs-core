/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/data/data_factory.h"
#include "../../inc/abstraction/abstraction_factory.h"

namespace Lcs::Core::Data
{
    const std::string DataFactory::DataFolderPath{"data"};

    bool DataFactory::Init()
    {
        if (m_init)
        {
            return true;
        }

        m_init = Abstraction::AbstractionFactory::GetInstance()->MkDirectory(DataFolderPath);

        return m_init;
    }

    std::string DataFactory::To(const std::string file)
    {
        return DataFolderPath + "/" + file;
    }
}

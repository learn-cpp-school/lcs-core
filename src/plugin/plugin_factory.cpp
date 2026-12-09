/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/plugin/plugin_factory.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/data/data_factory.h"

namespace Lcs::Core::Plugin
{
    const std::string PluginFactory::EventFilePath{"event.elcs"};

    ObserverThread PluginFactory::m_observerThread{};

    const std::string PluginFactory::GetFileEventPath()
    {
        return Data::DataFactory::To(EventFilePath);
    }

    bool PluginFactory::PushSubEvent(const std::string programPath, SubscriptionEvent &&event)
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();

        if (!abstraction->FileExist(programPath + "/" + GetFileEventPath()))
        {
            return false;
        }

        std::vector<uint8_t> data{static_cast<uint8_t>(event)};

        if (!abstraction->WriteFileContent(programPath + "/" + GetFileEventPath(), data))
        {
            return false;
        }

        return true;
    }
}

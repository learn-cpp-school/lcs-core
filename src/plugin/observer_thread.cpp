/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/plugin/observer_thread.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/event/event_factory.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/plugin/plugin_factory.h"

#include <iostream>
#include <chrono>

namespace Lcs::Core::Plugin
{
    bool ObserverThread::Start()
    {
        if (m_thread.joinable())
        {
            return false; // Already running, or not yet joined.
        }

        m_thread = std::jthread([this](std::stop_token stopToken)
                                {
            auto abstraction = Abstraction::AbstractionFactory::GetInstance();

            if (!abstraction->FileExist(Data::DataFactory::To(PluginFactory::GetFileEventPath())))
            {
                std::vector<uint8_t> data{static_cast<uint8_t>(SubscriptionEvent::None)};

                if (!abstraction->WriteFileContent(PluginFactory::GetFileEventPath(), data))
                {
                    std::cerr << "Failed to write " << PluginFactory::GetFileEventPath() << "." << std::endl;

                    return;
                }
            }

            while (!stopToken.stop_requested()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                
                auto data = abstraction->ReadFileContentAsBinary(PluginFactory::GetFileEventPath());

                if (data.size() > 0U)
                {
                    auto subEvent = static_cast<SubscriptionEvent>(data[0U]);

                    {
                        std::lock_guard lock(m_mutex);

                        for (const auto& subscription : m_subscriptions)
                        {
                            if (subscription.subEvent == subEvent)
                            {
                                Core::Event::EventFactory::PushJob(Core::Event::Job{
                                    [&subscription](std::stop_token stopToken)
                                    {
                                        subscription.observer->Execute(stopToken, static_cast<int>(subscription.subEvent));
                                    },
                                    subscription.observer->GetJobIdentifier(),
                                    subscription.observer->GetUser()});
                                break;
                            }
                        }
                    }

                    if (subEvent != SubscriptionEvent::None)
                    {
                        std::vector<uint8_t> data{static_cast<uint8_t>(SubscriptionEvent::None)};
        
                        if (!abstraction->WriteFileContent(PluginFactory::GetFileEventPath(), data))
                        {
                            std::cerr << "Failed to write " << PluginFactory::GetFileEventPath() << "." << std::endl;
                        }
                    }
                }
            } });

        return true;
    }

    void ObserverThread::Subscribe(Subscription sub)
    {
        std::lock_guard lock(m_mutex);

        m_subscriptions.push_back(sub);
    }

    void ObserverThread::Unsubscribe(Subscription sub)
    {
        std::lock_guard lock(m_mutex);

        for (auto i = 0U; i < m_subscriptions.size(); ++i)
        {
            if (sub == m_subscriptions[i])
            {
                m_subscriptions.erase(m_subscriptions.begin() + i);
                break;
            }
        }
    }

    void ObserverThread::Stop()
    {
        if (m_thread.joinable())
        {
            m_thread.request_stop();
            m_thread.join();
        }
    }
}

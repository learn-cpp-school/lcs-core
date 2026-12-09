/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef OBSERVER_THREAD_H
#define OBSERVER_THREAD_H

#include "subscription.h"

#include <mutex>
#include <thread>
#include <vector>

namespace Lcs::Core::Plugin
{
    /**
     * @brief Thread that observes event from the event file.
     */
    class ObserverThread
    {
    public:
        bool Start();
        void Stop();
        void Subscribe(Subscription sub);
        void Unsubscribe(Subscription sub);

    private:
        std::jthread m_thread{};                     ///< Observer thread.
        std::mutex m_mutex{};                        ///< Resource protection.
        std::vector<Subscription> m_subscriptions{}; ///< List of subscriptions.
    };
}

#endif
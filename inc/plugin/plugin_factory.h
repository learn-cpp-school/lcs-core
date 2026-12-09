/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef PLUGIN_FACTORY_H
#define PLUGIN_FACTORY_H

#include "observer_thread.h"

#include <string>

namespace Lcs::Core::Plugin
{
    /**
     * @brief Instanciate and provide access to the plugin.
     *
     * @details This class will help to instanciate the plugin thread for the observer and provides the helper methods.
     */
    class PluginFactory
    {
    public:
        /**
         * APIs for the observer.
         */
        static bool StartObserver() { return m_observerThread.Start(); }
        static void StopObserver() { m_observerThread.Stop(); }
        static void Subscribe(Subscription sub) { m_observerThread.Subscribe(sub); }
        static void Unsubscribe(Subscription sub) { m_observerThread.Unsubscribe(sub); }
        static const std::string GetFileEventPath();

        /**
         * APIs for the notifyer.
         */
        static bool PushSubEvent(const std::string programPath, SubscriptionEvent &&event); // Called by users

    private:
        static const std::string EventFilePath;

        static ObserverThread m_observerThread;
    };
}

#endif
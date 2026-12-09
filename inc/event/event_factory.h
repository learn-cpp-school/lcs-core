/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef EVENT_FACTORY_H
#define EVENT_FACTORY_H

#include "event.h"
#include "event_thread.h"
#include "input_watcher_thread.h"
#include "job.h"

#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>

namespace Lcs::Core::Event
{
    /**
     * @brief Instanciate and provide access to events.
     *
     * @details This class will help to instanciate the input watcher and events thread.
     */
    class EventFactory
    {
    public:
        static bool Start();
        static void Stop();
        static void PushJob(Job &&job);               // To be called by users
        static Job PopJob(std::size_t timeoutMs);     // Called by EventThread
        static void PushEvent(Event &&event);         // Called by InputWatcherThread
        static Event PopEvent(std::size_t timeoutMs); // To be called by users

    private:
        static InputWatcherThread m_inputWatcherThread;
        static EventThread m_eventThread;
        static std::mutex m_inMutex;
        static std::condition_variable m_inCv;
        static std::queue<Job> m_inQueue;
        static std::mutex m_outMutex;
        static std::condition_variable m_outCv;
        static std::queue<Event> m_outQueue;
    };
}

#endif
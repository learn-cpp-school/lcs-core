/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/event/event_factory.h"

namespace Lcs::Core::Event
{
    InputWatcherThread EventFactory::m_inputWatcherThread{};
    EventThread EventFactory::m_eventThread{};
    std::mutex EventFactory::m_inMutex{};
    std::condition_variable EventFactory::m_inCv{};
    std::queue<Job> EventFactory::m_inQueue{};
    std::mutex EventFactory::m_outMutex{};
    std::condition_variable EventFactory::m_outCv{};
    std::queue<Event> EventFactory::m_outQueue{};

    bool EventFactory::Start()
    {
        auto ret = m_eventThread.Start();

        if (ret)
        {
            ret = m_inputWatcherThread.Start();

            if (!ret)
            {
                m_eventThread.Stop();
            }
        }

        return ret;
    }

    void EventFactory::Stop()
    {
        m_inputWatcherThread.Stop();
        m_eventThread.Stop();
    }

    void EventFactory::PushJob(Job &&job)
    {
        {
            std::lock_guard lock(m_inMutex);
            m_inQueue.push(std::move(job));
        }

        m_inCv.notify_one();
    }

    Job EventFactory::PopJob(std::size_t timeoutMs)
    {
        std::unique_lock lock(m_inMutex);

        const auto hasJob = m_inCv.wait_for(
            lock,
            std::chrono::milliseconds(timeoutMs),
            []
            { return !m_inQueue.empty(); });

        if (!hasJob)
        {
            return Job::Invalid();
        }

        Job job = std::move(m_inQueue.front());
        m_inQueue.pop();
        return job;
    }

    void EventFactory::PushEvent(Event &&event)
    {
        {
            std::lock_guard lock(m_outMutex);
            m_outQueue.push(std::move(event));
        }

        m_outCv.notify_one();
    }

    Event EventFactory::PopEvent(std::size_t timeoutMs)
    {
        std::unique_lock lock(m_outMutex);

        const auto hasEvent = m_outCv.wait_for(
            lock,
            std::chrono::milliseconds(timeoutMs),
            []
            {
                return !m_outQueue.empty();
            });

        if (!hasEvent)
        {
            return std::monostate{};
        }

        Event event = std::move(m_outQueue.front());
        m_outQueue.pop();
        return event;
    }
}

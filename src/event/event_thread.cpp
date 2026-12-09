/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/event/event_thread.h"
#include "../../inc/event/event_factory.h"

#include <chrono>

namespace Lcs::Core::Event
{
    bool EventThread::Start()
    {
        if (m_thread.joinable())
        {
            return false; // Already running, or not yet joined.
        }

        m_thread = std::jthread([](std::stop_token stopToken)
                                {
            while (!stopToken.stop_requested()) {
                auto job = EventFactory::PopJob(50U);

                if (job.IsValid())
                {
                    job.job(stopToken);
    
                    if (stopToken.stop_requested())
                    {
                        EventFactory::PushEvent(EventJob{JobStatus::JobAborted, job.identifier, job.user});
                    }
                    else
                    {
                        EventFactory::PushEvent(EventJob{JobStatus::JobCompleted, job.identifier, job.user});
                    }
                }
            } });

        return true;
    }

    void EventThread::Stop()
    {
        if (m_thread.joinable())
        {
            m_thread.request_stop();
            m_thread.join();
        }
    }
}

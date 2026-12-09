/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/event/input_watcher_thread.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/event/event_factory.h"

namespace Lcs::Core::Event
{
    bool InputWatcherThread::Start()
    {
        if (m_thread.joinable())
        {
            return false; // Already running, or not yet joined.
        }

        m_thread = std::jthread([](std::stop_token stopToken)
                                {
            while (!stopToken.stop_requested()) {
                auto key = Core::Abstraction::AbstractionFactory::GetInstance()->GetKeyInput(false);

                if (key != Core::Abstraction::KeyInput::None)
                {
                    EventFactory::PushEvent(EventInput{key});
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            } });

        return true;
    }

    void InputWatcherThread::Stop()
    {
        if (m_thread.joinable())
        {
            m_thread.request_stop();
            m_thread.join();
        }
    }
}

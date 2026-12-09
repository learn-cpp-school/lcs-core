/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef INPUT_WATCHER_THREAD_H
#define INPUT_WATCHER_THREAD_H

#include <thread>

namespace Lcs::Core::Event
{
    /**
     * @brief Thread that handles events.
     */
    class InputWatcherThread
    {
    public:
        bool Start();
        void Stop();

    private:
        std::jthread m_thread; ///< Input watcher thread.
    };
}

#endif
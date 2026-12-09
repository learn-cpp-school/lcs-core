/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef I_OBSERVER_H
#define I_OBSERVER_H

#include "../event/event.h"

#include <stop_token>

namespace Lcs::Core::Plugin
{
    /**
     * @brief Represents an observer that wait to be notified to execute a job.
     */
    class IObserver
    {
    public:
        /**
         * @brief To call to notify the observer.
         *
         * @param stopToken Token to cancel execution.
         * @param arg Argument provided by caller.
         */
        virtual void Execute(std::stop_token stopToken, int arg) = 0;

        /**
         * @brief Get job identifier.
         *
         * @return Job identifier.
         */
        virtual Event::JobIdentifier GetJobIdentifier() = 0;

        /**
         * @brief Get user information.
         *
         * @return User information.
         */
        virtual void *GetUser() = 0;
    };
}

#endif
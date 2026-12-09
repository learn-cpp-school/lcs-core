/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef SUBSCRIPTION_H
#define SUBSCRIPTION_H

#include "i_observer.h"

namespace Lcs::Core::Plugin
{
    /**
     * @brief List of subscription events.
     */
    enum class SubscriptionEvent
    {
        None = 0,           ///< No event.
        StartExerciseCheck, ///< Start exercise check event.
        NextLesson        ///< Next lesson event.
    };

    /**
     * @brief Represents a subscription.
     */
    struct Subscription
    {
        SubscriptionEvent subEvent; ///< Subscription event.
        IObserver *observer;        ///< Observer to notify.

        friend bool operator==(const Subscription &lhs, const Subscription &rhs)
        {
            return (lhs.subEvent == rhs.subEvent) && (lhs.observer == rhs.observer);
        }

        friend bool operator!=(const Subscription &lhs, const Subscription &rhs)
        {
            return !(lhs == rhs);
        }
    };
}

#endif
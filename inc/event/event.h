/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef EVENT_H
#define EVENT_H

#include "../abstraction/i_abstraction.h"

#include <cstdint>
#include <variant>

namespace Lcs::Core::Event
{
    /**
     * @brief Represents an event linked to an input.
     */
    struct EventInput
    {
        Core::Abstraction::KeyInput key{Core::Abstraction::KeyInput::None}; ///< Key input associated with the event.

        friend bool operator==(const EventInput &lhs, const EventInput &rhs)
        {
            return (lhs.key == rhs.key);
        }

        friend bool operator!=(const EventInput &lhs, const EventInput &rhs)
        {
            return !(lhs == rhs);
        }
    };

    using JobIdentifier = uint32_t;

    /**
     * @brief List of job statuses.
     */
    enum class JobStatus
    {
        None = 0U,    ///< No job done.
        JobCompleted, ///< Job completed successfully.
        JobAborted    ///< Job aborted.
    };

    /**
     * @brief Represents an event linked to a job.
     */
    struct EventJob
    {
        JobStatus status{JobStatus::None}; ///< Status of the job.
        JobIdentifier identifier{0U};      ///< Identifier of the job.
        void *user;                        ///< User specific information

        friend bool operator==(const EventJob &lhs, const EventJob &rhs)
        {
            return (lhs.status == rhs.status) && (lhs.identifier == rhs.identifier);
        }

        friend bool operator!=(const EventJob &lhs, const EventJob &rhs)
        {
            return !(lhs == rhs);
        }
    };

    /**
     * @brief Represents a generic event.
     */
    struct EventGeneric
    {
        int32_t value{0U}; ///< Event value.

        friend bool operator==(const EventGeneric &lhs, const EventGeneric &rhs)
        {
            return (lhs.value == rhs.value);
        }

        friend bool operator!=(const EventGeneric &lhs, const EventGeneric &rhs)
        {
            return !(lhs == rhs);
        }
    };

    using Event = std::variant<std::monostate, EventInput, EventJob, EventGeneric>;
}

#endif
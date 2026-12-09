/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef JOB_H
#define JOB_H

#include <cstdint>
#include <functional>
#include <stop_token>
#include <utility>

namespace Lcs::Core::Event
{
    /**
     * @brief Represents a job to be executed.
     */
    struct Job
    {
        std::function<void(std::stop_token)> job{}; ///< Function to execute.
        uint32_t identifier{0U};                    ///< Identifier of the job.
        void *user{nullptr};                        ///< User specific information.
        bool valid{true};                           ///< State validity of a job.

        static Job Invalid()
        {
            Job invalidJob{};
            invalidJob.valid = false;
            return invalidJob;
        }

        bool IsValid() const
        {
            return valid;
        }

        friend bool operator==(const Job &lhs, const Job &rhs)
        {
            return (lhs.identifier == rhs.identifier);
        }

        friend bool operator!=(const Job &lhs, const Job &rhs)
        {
            return !(lhs == rhs);
        }
    };
}

#endif
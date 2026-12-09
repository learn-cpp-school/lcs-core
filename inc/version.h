/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef VERSION_H
#define VERSION_H

#include "utils/bytes_utils.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Lcs::Core
{
    /**
     * @brief Represents a version.
     */
    struct Version
    {
        uint16_t major; ///< Major update, increased on backwards compatibility break.
        uint16_t minor; ///< Minor update, increased on adding/removing/changing features without backwards compatibility break.
        uint16_t patch; ///< Patch update, bugs fix.

        static Version ToVersion(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
        {
            auto major = Utils::BytesUtils::BytesTo<uint16_t>(buffer, bufferLength, index);
            auto minor = Utils::BytesUtils::BytesTo<uint16_t>(buffer, bufferLength, index);
            auto patch = Utils::BytesUtils::BytesTo<uint16_t>(buffer, bufferLength, index);

            return Version{major, minor, patch};
        }

        static std::size_t Length()
        {
            return sizeof(major) + sizeof(minor) + sizeof(patch);
        }

        void Serialize(std::vector<uint8_t> &buffer)
        {
            Utils::BytesUtils::ToBytes(major, buffer);
            Utils::BytesUtils::ToBytes(minor, buffer);
            Utils::BytesUtils::ToBytes(patch, buffer);
        }

        std::string ToString() const
        {
            return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
        }

        friend bool operator==(const Version &lhs, const Version &rhs)
        {
            return (lhs.major == rhs.major) && (lhs.minor == rhs.minor) && (lhs.patch == rhs.patch);
        }

        friend bool operator!=(const Version &lhs, const Version &rhs)
        {
            return !(lhs == rhs);
        }

        friend bool operator>(const Version &lhs, const Version &rhs)
        {
            if (lhs.major > rhs.major)
            {
                return true;
            }
            else if (lhs.minor > rhs.minor)
            {
                return true;
            }
            else if (lhs.patch > rhs.patch)
            {
                return true;
            }
            else
            {
                return false;
            }
        }
    };
}

#endif
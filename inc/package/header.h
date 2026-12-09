/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef HEADER_H
#define HEADER_H

#include "../../inc/utils/bytes_utils.h"
#include "../../inc/version.h"

#include <cstdint>
#include <string>

namespace Lcs::Core::Package
{
    /**
     * @brief Represents a package header.
     */
    class Header
    {
    private:
        static inline const std::string Magic = "SLCS";

    public:
        static Header ToHeader(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
        {
            auto magic = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, Magic.length());
            auto version = Version::ToVersion(buffer, bufferLength, index);
            auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
            auto valid = magic == Magic;

            return Header{length, version, valid};
        }

        static std::size_t Length()
        {
            return sizeof(uint32_t) + Version::Length() + Magic.length();
        }

        Header() : m_length(0U), m_version(0U, 0U, 0U), m_valid(false)
        {
        }

        uint32_t GetLength() const { return m_length; }
        Version GetVersion() const { return m_version; }
        bool IsValid() const { return m_valid; }

    private:
        Header(uint32_t length, Version version, bool valid) : m_length(length), m_version(version), m_valid(valid)
        {
        }

        uint32_t m_length{}; ///< Header length.
        Version m_version{}; ///< Header version.
        bool m_valid{};      ///< Header validity.
    };
}

#endif

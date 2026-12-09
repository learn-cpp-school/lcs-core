/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef BYTES_UTILS_H
#define BYTES_UTILS_H

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace Lcs::Core::Utils
{
    /**
     * @brief Compile a list of utility methods for byte operations.
     */
    class BytesUtils
    {
    public:
        template <typename T>
        static inline T BytesTo(const uint8_t *buffer, const std::size_t bufferLength, std::size_t &index)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                if ((index + sizeof(bool)) > bufferLength)
                {
                    throw std::runtime_error("Not enough buffer to convert to uint8_t.");
                }
                return buffer[index++] != 0U;
            }
            else if constexpr (std::is_same_v<T, uint8_t>)
            {
                if ((index + sizeof(uint8_t)) > bufferLength)
                {
                    throw std::runtime_error("Not enough buffer to convert to uint8_t.");
                }
                return static_cast<uint8_t>(buffer[index++]);
            }
            else if constexpr (std::is_same_v<T, uint16_t>)
            {
                if ((index + sizeof(uint16_t)) > bufferLength)
                {
                    throw std::runtime_error("Not enough buffer to convert to uint16_t.");
                }
                uint16_t value = static_cast<uint16_t>(buffer[index++]) << 8U;
                value += static_cast<uint16_t>(buffer[index++]);
                return value;
            }
            else if constexpr (std::is_same_v<T, uint32_t>)
            {
                if ((index + sizeof(uint32_t)) > bufferLength)
                {
                    throw std::runtime_error("Not enough buffer to convert to uint32_t.");
                }
                uint32_t value = static_cast<uint32_t>(buffer[index++]) << 24U;
                value += static_cast<uint32_t>(buffer[index++]) << 16U;
                value += static_cast<uint32_t>(buffer[index++]) << 8U;
                value += static_cast<uint32_t>(buffer[index++]);
                return value;
            }
            else
            {
                throw std::runtime_error("Unsupported type.");
            }
        }

        template <typename T>
        static inline T BytesTo(const uint8_t *buffer, const std::size_t bufferLength, std::size_t &index, std::size_t length)
        {
            if constexpr (std::is_same_v<T, std::string>)
            {
                if ((index + length) > bufferLength)
                {
                    throw std::runtime_error("Not enough buffer to convert to uint32_t.");
                }
                std::string value{};
                while (length-- > 0U)
                {
                    value += static_cast<char>(buffer[index++]);
                }
                return value;
            }
            else
            {
                throw std::runtime_error("Unsupported type.");
            }
        }

        template <typename T>
        static std::vector<T> &&BytesToVector(const uint8_t *buffer, const std::size_t bufferLength, std::size_t &index, std::size_t length)
        {
            std::vector<T> value{};

            for (auto i = 0U; i < length; ++i)
            {
                value.push_back(BytesTo<T>(buffer, bufferLength, index));
            }

            return std::move(value);
        }

        template <typename T, std::size_t N>
        static std::array<T, N> &&BytesToArray(const uint8_t *buffer, const std::size_t bufferLength, std::size_t &index)
        {
            std::array<T, N> value{};

            for (auto i = 0U; i < N; ++i)
            {
                value[i] = BytesTo<T>(buffer, bufferLength, index);
            }

            return std::move(value);
        }

        template <typename T>
        static void ToBytes(T value, std::vector<uint8_t> &buffer)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                buffer.push_back(static_cast<uint8_t>(value));
            }
            else if constexpr (std::is_same_v<T, uint8_t>)
            {
                buffer.push_back(static_cast<uint8_t>(value));
            }
            else if constexpr (std::is_same_v<T, uint16_t>)
            {
                buffer.push_back(static_cast<uint8_t>(value >> 8U));
                buffer.push_back(static_cast<uint8_t>(value));
            }
            else if constexpr (std::is_same_v<T, uint32_t>)
            {
                buffer.push_back(static_cast<uint8_t>(value >> 24U));
                buffer.push_back(static_cast<uint8_t>(value >> 16U));
                buffer.push_back(static_cast<uint8_t>(value >> 8U));
                buffer.push_back(static_cast<uint8_t>(value));
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                buffer.insert(buffer.begin() + buffer.size(), value.begin(), value.end());
            }
        }

        template <typename T>
        static void ToBytes(std::vector<T> value, std::vector<uint8_t> &buffer)
        {
            for (const auto &valueSlice : value)
            {
                ToBytes(valueSlice, buffer);
            }
        }

        template <typename T, std::size_t N>
        static void ToBytes(std::array<T, N> value, std::vector<uint8_t> &buffer)
        {
            for (const auto &valueSlice : value)
            {
                ToBytes(valueSlice, buffer);
            }
        }
    };
}

#endif

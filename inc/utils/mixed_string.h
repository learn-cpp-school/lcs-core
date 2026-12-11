/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef MIXED_STRING_H
#define MIXED_STRING_H

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

namespace Lcs::Core::Utils
{
    /**
     * @brief Represents a mixed string (combination of ASCII and UTF characters).
     */
    class MixedString
    {
    public:
        MixedString()
        {
        }

        MixedString(std::string str)
        {
            if (!str.empty())
            {
                for (const auto &character : SplitByCharacters(str))
                {
                    m_content.push_back(character);
                }
            }
        }

        MixedString(std::size_t n, std::string str)
        {
            if (!str.empty())
            {
                for (auto i = 0U; i < n; ++i)
                {
                    for (const auto &character : SplitByCharacters(str))
                    {
                        m_content.push_back(character);
                    }
                }
            }
        }

        MixedString(std::size_t n, const MixedString other)
        {
            if (!other.Empty())
            {
                for (auto i = 0U; i < n; ++i)
                {
                    for (const auto &character : other.m_content)
                    {
                        m_content.push_back(character);
                    }
                }
            }
        }

        MixedString operator+(const MixedString &other) const
        {
            MixedString result{*this};

            for (const auto &contentFragment : other.m_content)
            {
                result.m_content.push_back(contentFragment);
            }

            return result;
        }

        MixedString &operator+=(const MixedString &other)
        {
            for (const auto &fragment : other.m_content)
            {
                m_content.push_back(fragment);
            }

            return *this;
        }

        std::string &operator[](std::size_t pos) &
        {
            if (pos >= Length())
            {
                return m_content[0U];
            }

            return m_content[pos];
        }

        MixedString &Insert(std::size_t pos, MixedString b)
        {
            if (b.Empty())
            {
                return *this;
            }

            for (auto i = 0U; i < b.Length(); ++i)
            {
                m_content.insert(m_content.begin() + pos + i, b[i]);
            }

            return *this;
        }

        MixedString &Replace(std::size_t pos, MixedString other)
        {
            const auto otherLength = other.Length();

            if (other.Empty() || (pos + otherLength) > Length())
            {
                return *this;
            }

            for (auto i = 0U; i < otherLength; ++i)
            {
                m_content[pos + i] = other[i];
            }

            return *this;
        }

        MixedString &Substitute(char oldChar, char newChar)
        {
            for (auto i = 0U; i < Length(); ++i)
            {
                for (auto j = 0U; j < m_content[i].length(); ++j)
                {
                    if (m_content[i][j] == oldChar)
                    {
                        m_content[i][j] = newChar;
                    }
                }
            }

            return *this;
        }

        MixedString &Capitalize(int count = -1)
        {
            const auto length = Length();

            // -1 means capitalization must be done on the full mixed string.
            // If provided count is too big, truncate to current length
            if ((count < 0) || (count > static_cast<int>(length)))
            {
                count = length;
            }

            for (auto i = 0; i < count; ++i)
            {
                std::transform(m_content[i].begin(), m_content[i].end(), m_content[i].begin(),
                               [](unsigned char character)
                               {
                                   return static_cast<char>(std::toupper(character));
                               });
            }

            return *this;
        }

        std::vector<MixedString> Split(std::size_t length) const
        {
            if (Empty())
            {
                return {};
            }

            std::vector<MixedString> result{};
            const auto splitLines = SplitByNewLine();

            for (const auto &line : splitLines)
            {
                auto index = 0U;
                const auto contentLength = line.Length();

                while (true)
                {
                    const auto split = line.FindNextCleanSplit(index, length);

                    result.push_back(line.Substring(index, split.end - index));
                    if (split.next < contentLength)
                    {
                        index = split.next;
                    }
                    else
                    {
                        break;
                    }
                }
            }

            return result;
        }

        std::vector<MixedString> SplitByNewLine() const
        {
            std::vector<MixedString> result{};
            MixedString line{};

            for (const auto &character : m_content)
            {
                // Skip carriage return
                if (std::string("\r") == character)
                {
                }
                // New line
                else if (std::string("\n") == character)
                {
                    result.push_back(line);
                    line.Reset();
                }
                // Feed the current line
                else
                {
                    line += MixedString(character);
                }
            }

            result.push_back(line);

            return result;
        }

        MixedString Substring(std::size_t pos, std::size_t length) const
        {
            const auto contentLength = Length();

            if (pos >= contentLength)
            {
                return MixedString();
            }

            MixedString result{};

            for (auto i = 0U; (i < length) && ((pos + i) < contentLength); ++i)
            {
                result += m_content[pos + i];
            }

            return result;
        }

        bool Contains(std::string entry) const
        {
            for (const auto &character : m_content)
            {
                if (character.contains(entry))
                {
                    return true;
                }
            }

            return false;
        }

        bool Empty() const
        {
            return m_content.size() == 0U;
        }

        void Reset()
        {
            m_content.clear();
        }

        constexpr std::size_t Length() const
        {
            return m_content.size();
        }

        std::string ToString() const
        {
            std::string result{};

            for (const auto &contentFragment : m_content)
            {
                result += contentFragment;
            }

            return result;
        }

    private:
        /**
         * @brief Holds the split position details.
         */
        struct SplitPosition
        {
            std::size_t end;  ///< End position of the current chunk.
            std::size_t next; ///< Start position of the next chunk.
        };

        std::vector<std::string> SplitByCharacters(std::string text) const
        {
            std::vector<std::string> result;
            std::string character;

            for (unsigned char byte : text)
            {
                if ((byte & 0xC0U) != 0x80U)
                {
                    if (!character.empty())
                    {
                        result.push_back(character);
                    }

                    character = std::string(1, static_cast<char>(byte));
                }
                else
                {
                    character += static_cast<char>(byte);
                }
            }

            if (!character.empty())
            {
                result.push_back(character);
            }

            return result;
        }

        SplitPosition FindNextCleanSplit(std::size_t pos, std::size_t length) const
        {
            const auto contentLength = Length();
            std::string nonText = " .,;";
            MixedString word{};
            MixedString nonWord{};
            MixedString line{};

            for (auto i = pos;
                 (i < contentLength) &&
                 ((i < pos + length) ||
                  ((i >= pos + length) && nonText.contains(m_content[i]) && !m_content[i].contains(std::string(" "))));
                 ++i)
            {
                if (nonText.contains(m_content[i]))
                {
                    nonWord += m_content[i];
                }
                else
                {
                    word += m_content[i];
                }

                if (nonWord.Length() > 0U)
                {
                    auto newLineLength = line.Length() + word.Length() + nonWord.Length();

                    // Test length with both word and non-word
                    if (newLineLength > length)
                    {
                        newLineLength = line.Length() + word.Length();

                        // Test length with word only
                        if (newLineLength > length)
                        {
                            const auto splitIndex = pos + line.Length();
                            return {splitIndex, splitIndex};
                        }
                        else
                        {
                            // If space, discard it
                            if (m_content[i].contains(std::string(" ")))
                            {
                                auto nonWordLength = nonWord.Length();

                                while ((nonWordLength > 0U) && m_content[i - nonWord.Length() + nonWordLength].contains(std::string(" ")))
                                {
                                    --nonWordLength;
                                }

                                const auto endIndex = pos + line.Length() + word.Length() + nonWordLength;
                                auto nextIndex = endIndex;

                                while ((nextIndex < contentLength) && m_content[nextIndex].contains(std::string(" ")))
                                {
                                    ++nextIndex;
                                }

                                return {endIndex, nextIndex};
                            }
                            // Any other non-word, keep it
                            else
                            {
                                const auto endIndex = pos + line.Length() + word.Length() + nonWord.Length();
                                auto nextIndex = endIndex;

                                while ((nextIndex < contentLength) && m_content[nextIndex].contains(std::string(" ")))
                                {
                                    ++nextIndex;
                                }

                                return {endIndex, nextIndex};
                            }
                        }
                    }
                    else
                    {
                        line += word + nonWord;
                    }

                    nonWord.Reset();
                    word.Reset();
                }
            }

            // If in a middle of a word, the word is not part of the clean split
            if (((pos + length) < contentLength) && !nonText.contains(m_content[pos + length]))
            {
                const auto splitIndex = pos + line.Length();
                return {splitIndex, splitIndex};
            }

            const auto endIndex = pos + line.Length() + word.Length() + nonWord.Length();
            auto nextIndex = endIndex;

            while ((nextIndex < contentLength) && m_content[nextIndex].contains(std::string(" ")))
            {
                ++nextIndex;
            }

            return {endIndex, nextIndex};
        }

        std::vector<std::string> m_content{}; ///< List of characters.
    };
};

#endif
/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef OBJECT_H
#define OBJECT_H

#include "../../inc/package/content.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Lcs::Core::Package
{
    /**
     * @brief Represents an object into a package.
     */
    class Object
    {
    public:
        static Object ToObject(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);
        static std::string ToObjectPrefix(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);
        static std::string ToObjectName(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);

        Object(Object &&other);

        const std::string &GetPrefix() const & { return m_prefix; }
        const std::string &GetName() const & { return m_name; }
        const std::vector<Content> &GetContent() const & { return m_content; }
        const ContentDataDescription *GetContentDescription() const &;
        const ContentDataQuiz *GetContentQuiz() const &;
        const ContentDataLinks *GetContentLinks() const &;
        std::vector<ContentDataOther> GetContentOthers() const;
        bool HasContent() const { return m_content.size() > 0U; }
        bool HasQuiz() const;
        bool HasExercise() const;
        bool HasLinks() const;
        bool HasOther() const;

    private:
        Object(std::string &&prefix, std::string &&name, std::vector<Content> &&content) : m_prefix(std::move(prefix)), m_name(std::move(name)), m_content(std::move(content))
        {
        }

        std::string m_prefix;           ///< Object prefix.
        std::string m_name;             ///< Object name.
        std::vector<Content> m_content; ///< Object content.
    };
}

#endif

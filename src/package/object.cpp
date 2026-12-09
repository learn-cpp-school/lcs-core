/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/object.h"
#include "../../inc/utils/bytes_utils.h"

namespace Lcs::Core::Package
{
    Object Object::ToObject(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        std::vector<Content> content{};
        auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto prefix = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);
        length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto name = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);

        auto contentCount = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        while (contentCount-- > 0U)
        {
            content.push_back(Content::ToContent(buffer, bufferLength, index));
        }

        return Object(std::move(prefix), std::move(name), std::move(content));
    }

    std::string Object::ToObjectPrefix(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        return Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length); // Ignore prefix
    }

    std::string Object::ToObjectName(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        std::ignore = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length); // Ignore prefix
        length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        return Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);
    }

    Object::Object(Object &&other)
    {
        m_name = std::move(other.m_name);
        m_content = std::move(other.m_content);

        other.m_name = "";
        other.m_content.clear();
    }

    const ContentDataDescription *Object::GetContentDescription() const &
    {
        for (const auto &content : m_content)
        {
            if (std::holds_alternative<ContentDataDescription>(content.GetData()))
            {
                return &std::get<ContentDataDescription>(content.GetData());
            }
        }
        return nullptr;
    }

    const ContentDataQuiz *Object::GetContentQuiz() const &
    {
        for (const auto &content : m_content)
        {
            if (std::holds_alternative<ContentDataQuiz>(content.GetData()))
            {
                return &std::get<ContentDataQuiz>(content.GetData());
            }
        }
        return nullptr;
    }

    const ContentDataLinks *Object::GetContentLinks() const &
    {
        for (const auto &content : m_content)
        {
            if (std::holds_alternative<ContentDataLinks>(content.GetData()))
            {
                return &std::get<ContentDataLinks>(content.GetData());
            }
        }
        return nullptr;
    }

    std::vector<ContentDataOther> Object::GetContentOthers() const
    {
        std::vector<ContentDataOther> others{};
        for (const auto &content : m_content)
        {
            if (std::holds_alternative<ContentDataOther>(content.GetData()))
            {
                others.push_back(std::get<ContentDataOther>(content.GetData()));
            }
        }
        return others;
    }

    bool Object::HasQuiz() const
    {
        for (const auto &contentPart : m_content)
        {
            if (contentPart.GetType() == ContentType::ContentTypeQuiz)
            {
                return true;
            }
        }
        return false;
    }

    bool Object::HasExercise() const
    {
        for (const auto &contentPart : m_content)
        {
            if ((contentPart.GetType() == ContentType::ContentTypeBaseCode) || (contentPart.GetType() == ContentType::ContentTypeSolutionCode) || (contentPart.GetType() == ContentType::ContentTypeComplementaryCode) || (contentPart.GetType() == ContentType::ContentTypeSources) || (contentPart.GetType() == ContentType::ContentTypeHeaders))
            {
                return true;
            }
        }
        return false;
    }

    bool Object::HasLinks() const
    {
        for (const auto &contentPart : m_content)
        {
            if (contentPart.GetType() == ContentType::ContentTypeLinks)
            {
                return true;
            }
        }
        return false;
    }

    bool Object::HasOther() const
    {
        for (const auto &contentPart : m_content)
        {
            if (contentPart.GetType() == ContentType::ContentTypeOther)
            {
                return true;
            }
        }
        return false;
    }
}

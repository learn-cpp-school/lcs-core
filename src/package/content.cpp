/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/content.h"
#include "../../inc/utils/bytes_utils.h"

namespace Lcs::Core::Package
{
    Content Content::ToContent(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        ContentData contentData{};
        auto type = static_cast<ContentType>(Utils::BytesUtils::BytesTo<uint8_t>(buffer, bufferLength, index));
        auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto name = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);

        if (type == ContentType::ContentTypeQuiz)
        {
            std::vector<ContentDataQuizEntry> entries{};
            auto entriesCount = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);

            while (entriesCount-- > 0U)
            {
                length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
                auto question = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);

                std::vector<std::string> options{};
                auto optionsCount = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);

                while (optionsCount-- > 0U)
                {
                    length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
                    options.push_back(Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length));
                }

                auto answer = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);

                entries.push_back(ContentDataQuizEntry{std::move(question), std::move(options), answer});
            }

            contentData.emplace<ContentDataQuiz>(std::move(entries));
        }
        else if (type == ContentType::ContentTypeLinks)
        {
            std::vector<std::string> links{};
            auto linksCount = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);

            while (linksCount-- > 0U)
            {
                length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
                auto link = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);
                links.push_back(link);
            }

            contentData.emplace<ContentDataLinks>(std::move(links));
        }
        else if (type == ContentType::ContentTypeOther)
        {
            length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
            name = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);
            length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
            auto content = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);

            contentData.emplace<ContentDataOther>(std::move(name), std::move(content));
        }
        else
        {
            length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
            auto data = Utils::BytesUtils::BytesTo<std::string>(buffer, bufferLength, index, length);

            switch (type)
            {
            case ContentType::ContentTypeDescription:
                contentData.emplace<ContentDataDescription>(std::move(data));
                break;
            case ContentType::ContentTypeBaseCode:
                contentData.emplace<ContentDataBaseCode>(std::move(data));
                break;
            case ContentType::ContentTypeSolutionCode:
                contentData.emplace<ContentDataSolutionCode>(std::move(data));
                break;
            case ContentType::ContentTypeComplementaryCode:
                contentData.emplace<ContentDataComplementaryCode>(std::move(data));
                break;
            case ContentType::ContentTypeSources:
                contentData.emplace<ContentDataSources>(std::move(data));
                break;
            case ContentType::ContentTypeHeaders:
                contentData.emplace<ContentDataHeaders>(std::move(data));
                break;
            case ContentType::ContentTypeNone:
            default:
                throw std::runtime_error("Unsupported content type");
            }
        }

        return Content{std::move(name), type, std::move(contentData)};
    }

    Content::Content(Content &&other)
    {
        m_name = std::move(other.m_name);
        m_type = other.m_type;
        m_data = std::move(other.m_data);

        other.m_name = "";
        other.m_type = ContentType::ContentTypeNone;
        other.m_data.emplace<std::monostate>();
    }
}

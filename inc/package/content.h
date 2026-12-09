/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef CONTENT_H
#define CONTENT_H

#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace Lcs::Core::Package
{
    /**
     * @brief List of content types.
     */
    enum class ContentType : uint32_t
    {
        ContentTypeNone = 0,          ///< Content type default.
        ContentTypeDescription,       ///< Content is a description.
        ContentTypeQuiz,              ///< Content is a quiz.
        ContentTypeBaseCode,          ///< Content is a base file.
        ContentTypeSolutionCode,      ///< Content is a solution file.
        ContentTypeComplementaryCode, ///< Content is a complementary file.
        ContentTypeSources,           ///< Content is a list of source files.
        ContentTypeHeaders,           ///< Content is a list of header files.
        ContentTypeLinks,             ///< Content is a list of links.
        ContentTypeOther,             ///< Content is another kind.
    };

    /**
     * @brief Represents a description content.
     */
    struct ContentDataDescription
    {
        std::string text{}; ///< Description text.
    };

    /**
     * @brief Represents a quiz entry content.
     */
    struct ContentDataQuizEntry
    {
        std::string question{};             ///< Question.
        std::vector<std::string> options{}; ///< List of answers.
        unsigned int answer{};              ///< Correct answer.
    };

    /**
     * @brief Represents a quiz content.
     */
    struct ContentDataQuiz
    {
        std::vector<ContentDataQuizEntry> entries{}; ///< List of quiz entries.
    };

    /**
     * @brief Represents a base file content.
     */
    struct ContentDataBaseCode
    {
        std::string code{}; ///< File content.
    };

    /**
     * @brief Represents a solution file content.
     */
    struct ContentDataSolutionCode
    {
        std::string code{}; ///< File content.
    };

    /**
     * @brief Represents a complementary file content.
     */
    struct ContentDataComplementaryCode
    {
        std::string code{}; ///< File content.
    };

    /**
     * @brief Represents a source files content.
     */
    struct ContentDataSources
    {
        std::string code{}; ///< File content.
    };

    /**
     * @brief Represents an header files content.
     */
    struct ContentDataHeaders
    {
        std::string code{}; ///< File content.
    };

    /**
     * @brief Represents a list of links content.
     */
    struct ContentDataLinks
    {
        std::vector<std::string> links{}; ///< List of links.
    };

    /**
     * @brief Represents another kind of content.
     */
    struct ContentDataOther
    {
        std::string name{};    ///< Content name.
        std::string content{}; ///< Content.
    };

    using ContentData = std::variant<std::monostate, ContentDataDescription, ContentDataQuiz, ContentDataBaseCode, ContentDataSolutionCode, ContentDataComplementaryCode, ContentDataSources, ContentDataHeaders, ContentDataLinks, ContentDataOther>;

    /**
     * @brief Represents a content into a package.
     */
    class Content
    {
    public:
        static Content ToContent(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);

        Content(Content &&other);

        const std::string &GetName() const & { return m_name; }
        ContentType GetType() const { return m_type; }
        const ContentData &GetData() const & { return m_data; }

    private:
        Content(std::string &&name, ContentType type, ContentData &&data) : m_name(std::move(name)), m_type(type), m_data(std::move(data))
        {
        }

        std::string m_name; ///< Content name.
        ContentType m_type; ///< Content type.
        ContentData m_data; ///< Content data.
    };
}

#endif

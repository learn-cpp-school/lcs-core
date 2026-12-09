/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/metadata_entry.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/package/package.h"
#include "../../inc/utils/bytes_utils.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace Lcs::Core::Package
{
    MetadataEntry MetadataEntry::ToMetadataEntry(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        auto identifier = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto offset = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto length = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        auto childrenCount = Utils::BytesUtils::BytesTo<uint32_t>(buffer, bufferLength, index);
        std::vector<MetadataEntry> children{};

        while (childrenCount-- > 0U)
        {
            children.push_back(ToMetadataEntry(buffer, bufferLength, index));
        }

        return MetadataEntry{identifier, offset, length, children};
    }

    MetadataEntry::MetadataEntry(const MetadataEntry &other)
    {
        m_identifier = other.m_identifier;
        m_offset = other.m_offset;
        m_length = other.m_length;
        m_children = std::move(other.m_children);
    }

    MetadataEntry::MetadataEntry(MetadataEntry &&other)
    {
        m_identifier = other.m_identifier;
        m_offset = other.m_offset;
        m_length = other.m_length;
        m_children = std::move(other.m_children);

        other.m_identifier = 0U;
        other.m_offset = 0U;
        other.m_length = 0U;
        other.m_children.clear();
    }

    MetadataEntry &MetadataEntry::operator=(const MetadataEntry &other)
    {
        m_identifier = other.m_identifier;
        m_offset = other.m_offset;
        m_length = other.m_length;
        m_children = std::move(other.m_children);

        return *this;
    }

    MetadataEntry &MetadataEntry::operator=(MetadataEntry &&other)
    {
        m_identifier = other.m_identifier;
        m_offset = other.m_offset;
        m_length = other.m_length;
        m_children = std::move(other.m_children);

        other.m_identifier = 0U;
        other.m_offset = 0U;
        other.m_length = 0U;
        other.m_children.clear();

        return *this;
    }

    void MetadataEntry::RefreshFamily(MetadataEntry *parent)
    {
        m_parent = parent;
        for (auto i = 0U; i < m_children.size(); ++i)
        {
            m_children[i].RefreshFamily(this);
        }
    }

    std::unique_ptr<Object> MetadataEntry::RetrieveObject() const
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto rawEntry = abstraction->ReadFileContentAsBinary(Package::GetPackageFilePath(), m_offset, m_length);

        try
        {
            std::size_t index = 0U;
            return std::make_unique<Object>(Object::ToObject(rawEntry.data(), rawEntry.size(), index));
        }
        catch (const std::exception &)
        {
            return {};
        }
    }

    std::string MetadataEntry::RetrievePrefix() const
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto rawEntry = abstraction->ReadFileContentAsBinary(Package::GetPackageFilePath(), m_offset, m_length);

        try
        {
            std::size_t index = 0U;
            return Object::ToObjectPrefix(rawEntry.data(), rawEntry.size(), index);
        }
        catch (const std::exception &)
        {
            return {};
        }
    }

    std::string MetadataEntry::RetrieveName() const
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto rawEntry = abstraction->ReadFileContentAsBinary(Package::GetPackageFilePath(), m_offset, m_length);

        try
        {
            std::size_t index = 0U;
            return Object::ToObjectName(rawEntry.data(), rawEntry.size(), index);
        }
        catch (const std::exception &)
        {
            return {};
        }
    }

    void MetadataEntry::UpdateStateRecursive(State state)
    {
        m_state = state;

        for (auto &child : m_children)
        {
            child.UpdateStateRecursive(state);
        }
    }

    std::size_t MetadataEntry::GetChildrenCompletedCount() const
    {
        auto count = 0U;

        for (const auto &child : m_children)
        {
            if (child.GetState() == State::Completed)
            {
                count++;
            }
        }

        return count;
    }

    bool MetadataEntry::HasChildrenNoQuizNoExercise()
    {
        return GetChildrenNoQuizNoExercise().size() > 0U;
    }

    std::vector<MetadataEntry *> MetadataEntry::GetChildrenNoQuizNoExercise() &
    {
        std::vector<MetadataEntry *> children{};

        for (auto &child : m_children)
        {
            auto object = child.RetrieveObject();

            if (object != nullptr)
            {
                if (!object->HasQuiz() && !object->HasExercise())
                {
                    children.push_back(&child);
                }
            }
        }

        return children;
    }

    std::size_t MetadataEntry::GetChildrenNoQuizNoExerciseCompletedCount()
    {
        std::size_t count{0U};
        auto children = GetChildrenNoQuizNoExercise();

        for (const auto &child : children)
        {
            if (child->GetState() == State::Completed)
            {
                count++;
            }
        }

        return count;
    }

    std::vector<MetadataEntry *> MetadataEntry::GetChildrenWithQuiz() &
    {
        std::vector<MetadataEntry *> children{};

        for (auto &child : m_children)
        {
            auto object = child.RetrieveObject();

            if (object != nullptr)
            {
                if (object->HasQuiz())
                {
                    children.push_back(&child);
                }
            }
        }

        return children;
    }

    std::size_t MetadataEntry::GetChildrenWithQuizCompletedCount()
    {
        std::size_t count{0U};
        auto children = GetChildrenWithQuiz();

        for (const auto &child : children)
        {
            if (child->GetState() == State::Completed)
            {
                count++;
            }
        }

        return count;
    }

    std::vector<MetadataEntry *> MetadataEntry::GetChildrenWithExercise() &
    {
        std::vector<MetadataEntry *> children{};

        for (auto &child : m_children)
        {
            auto object = child.RetrieveObject();

            if (object != nullptr)
            {
                if (object->HasExercise())
                {
                    children.push_back(&child);
                }
            }
        }

        return children;
    }

    std::size_t MetadataEntry::GetChildrenWithExerciseCompletedCount()
    {
        std::size_t count{0U};
        auto children = GetChildrenWithExercise();

        for (const auto &child : children)
        {
            if (child->GetState() == State::Completed)
            {
                count++;
            }
        }

        return count;
    }

    MetadataEntry *MetadataEntry::GetNextQuiz() &
    {
        if (m_parent == nullptr)
        {
            return nullptr;
        }

        bool foundMe = false;
        auto object = RetrieveObject();

        if (object != nullptr)
        {
            if (!object->HasQuiz())
            {
                foundMe = true;
            }
        }

        for (auto &sibling : m_parent->GetMutableChildren())
        {
            if (!foundMe)
            {
                if (sibling.GetIdentifier() == m_identifier)
                {
                    foundMe = true;
                }

                continue;
            }

            auto siblingObject = sibling.RetrieveObject();

            if (siblingObject == nullptr)
            {
                continue;
            }

            if (!siblingObject->HasQuiz())
            {
                continue;
            }

            return &sibling;
        }

        return nullptr;
    }

    MetadataEntry *MetadataEntry::GetNextExercise() &
    {
        if (m_parent == nullptr)
        {
            return nullptr;
        }

        bool foundMe = false;
        auto object = RetrieveObject();

        if (object != nullptr)
        {
            if (!object->HasExercise())
            {
                foundMe = true;
            }
        }

        for (auto &sibling : m_parent->GetMutableChildren())
        {
            if (!foundMe)
            {
                if (sibling.GetIdentifier() == m_identifier)
                {
                    foundMe = true;
                }

                continue;
            }

            auto siblingObject = sibling.RetrieveObject();

            if (siblingObject == nullptr)
            {
                continue;
            }

            if (!siblingObject->HasExercise())
            {
                continue;
            }

            return &sibling;
        }

        return nullptr;
    }

    MetadataEntry *MetadataEntry::GetNext() &
    {
        if (m_parent == nullptr)
        {
            return nullptr;
        }

        bool foundMe = false;

        for (auto &sibling : m_parent->GetMutableChildren())
        {
            if (!foundMe)
            {
                if (sibling.GetIdentifier() == m_identifier)
                {
                    foundMe = true;
                }

                continue;
            }

            auto siblingObject = sibling.RetrieveObject();

            if (siblingObject == nullptr)
            {
                continue;
            }

            return &sibling;
        }

        return nullptr;
    }
}

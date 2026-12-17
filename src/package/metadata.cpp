/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/metadata.h"

namespace Lcs::Core::Package
{
    Metadata Metadata::ToMetadata(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index)
    {
        return Metadata(MetadataEntry::ToMetadataEntry(buffer, bufferLength, index));
    }

    void Metadata::RefreshFamily()
    {
        m_entry.RefreshFamily(nullptr);
    }

    void Metadata::UpdateState(uint32_t identifier, State state)
    {
        UpdateState(m_entry, identifier, state);
    }

    void Metadata::RefreshState()
    {
        RefreshState(m_entry);
    }

    State Metadata::DetermineStateFromChidlren() const
    {
        return DetermineStateFromChidlren(m_entry);
    }

    std::vector<MetadataEntry *> Metadata::GetAllQuizzes(State state) &
    {
        std::vector<MetadataEntry *> list{};

        GetAllQuizzes(state, list, m_entry);

        return list;
    }

    std::vector<MetadataEntry *> Metadata::GetAllExercises(State state) &
    {
        std::vector<MetadataEntry *> list{};

        GetAllExercises(state, list, m_entry);

        return list;
    }

    Metadata &Metadata::operator=(const Metadata &other)
    {
        m_entry = other.m_entry;

        return *this;
    }

    Metadata::Metadata(Metadata &&other)
    {
        m_entry = std::move(other.m_entry);

        other.m_entry = {};
    }

    void Metadata::UpdateState(MetadataEntry &entry, uint32_t identifier, State state)
    {
        if (entry.GetIdentifier() == identifier)
        {
            entry.UpdateState(state);
        }
        else
        {
            for (auto &child : entry.GetMutableChildren())
            {
                UpdateState(child, identifier, state);
            }
        }
    }

    State Metadata::DetermineStateFromChidlren(const MetadataEntry &entry) const
    {
        const auto &children = entry.GetChildren();

        if (children.size() == 0U)
        {
            return entry.GetState();
        }

        auto areAllCompleted = true;
        auto areAllNotCompleted = true;

        for (auto &child : entry.GetChildren())
        {
            auto state = DetermineStateFromChidlren(child);

            if (state != State::Completed)
            {
                areAllCompleted = false;
            }
            if (state != State::NotCompleted)
            {
                areAllNotCompleted = false;
            }
        }

        if (areAllCompleted)
        {
            return State::Completed;
        }
        else if (areAllNotCompleted)
        {
            return State::NotCompleted;
        }
        else
        {
            return State::InProgress;
        }
    }

    void Metadata::RefreshState(MetadataEntry &entry)
    {
        auto &children = entry.GetMutableChildren();

        if (children.size() > 0U)
        {
            bool allCompleted = true;
            bool allNotCompleted = true;

            for (auto &child : children)
            {
                RefreshState(child);

                auto childState = child.GetState();

                if (childState != State::Completed)
                {
                    allCompleted = false;
                }

                if (childState != State::NotCompleted)
                {
                    allNotCompleted = false;
                }
            }

            if (allCompleted)
            {
                entry.UpdateState(State::Completed);
            }
            else if (allNotCompleted)
            {
                entry.UpdateState(State::NotCompleted);
            }
            else
            {
                entry.UpdateState(State::InProgress);
            }
        }
    }

    void Metadata::GetAllQuizzes(State state, std::vector<MetadataEntry *> &list, MetadataEntry &entry) &
    {
        auto object = entry.RetrieveObject();

        if (object != nullptr)
        {
            if (object->HasQuiz() && (state == entry.GetState()))
            {
                list.push_back(&entry);
            }
        }

        for (auto &child : entry.GetMutableChildren())
        {
            GetAllQuizzes(state, list, child);
        }
    }

    void Metadata::GetAllExercises(State state, std::vector<MetadataEntry *> &list, MetadataEntry &entry) &
    {
        auto object = entry.RetrieveObject();

        if (object != nullptr)
        {
            if (object->HasExercise() && (state == entry.GetState()))
            {
                list.push_back(&entry);
            }
        }

        for (auto &child : entry.GetMutableChildren())
        {
            GetAllExercises(state, list, child);
        }
    }

}

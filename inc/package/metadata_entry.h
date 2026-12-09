/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef METADATA_ENTRY_H
#define METADATA_ENTRY_H

#include "object.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace Lcs::Core::Package
{
    /**
     * @brief List of states.
     */
    enum class State : uint8_t
    {
        NotCompleted = 0U, ///< Not completed.
        InProgress,        ///< Still in progress.
        Completed          ///< Completed.
    };

    /**
     * @brief Represents a package metadata entry.
     */
    class MetadataEntry
    {
    public:
        static MetadataEntry ToMetadataEntry(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);

        MetadataEntry() : m_identifier(0U), m_offset(0U), m_length(0U), m_state(State::NotCompleted), m_children(), m_parent(nullptr)
        {
        }

        MetadataEntry(uint32_t identifier, uint32_t offset, uint32_t length, const std::vector<MetadataEntry> &children) : m_identifier(identifier), m_offset(offset), m_length(length), m_state(State::NotCompleted), m_children(std::move(children)), m_parent(nullptr)
        {
        }

        MetadataEntry(const MetadataEntry &other);
        MetadataEntry(MetadataEntry &&other);
        MetadataEntry &operator=(const MetadataEntry &other);
        MetadataEntry &operator=(MetadataEntry &&other);

        void RefreshFamily(MetadataEntry *parent);
        std::unique_ptr<Object> RetrieveObject() const;
        std::string RetrievePrefix() const;
        std::string RetrieveName() const;
        void UpdateState(State state) { m_state = state; }
        void UpdateStateRecursive(State state);
        uint32_t GetIdentifier() const { return m_identifier; }
        uint32_t GetOffset() const { return m_offset; }
        uint32_t GetLength() const { return m_length; }
        State GetState() const { return m_state; }
        MetadataEntry *GetParent() { return m_parent; }
        bool HasChildren() const { return m_children.size() > 0U; }
        const std::vector<MetadataEntry> &GetChildren() const & { return m_children; }
        std::vector<MetadataEntry> &GetMutableChildren() & { return m_children; }
        std::size_t GetChildrenCompletedCount() const;
        bool HasChildrenNoQuizNoExercise();
        std::vector<MetadataEntry *> GetChildrenNoQuizNoExercise() &;
        std::size_t GetChildrenNoQuizNoExerciseCompletedCount();
        std::vector<MetadataEntry *> GetChildrenWithQuiz() &;
        std::size_t GetChildrenWithQuizCompletedCount();
        std::vector<MetadataEntry *> GetChildrenWithExercise() &;
        std::size_t GetChildrenWithExerciseCompletedCount();
        MetadataEntry *GetNextQuiz() &;
        MetadataEntry *GetNextExercise() &;
        MetadataEntry *GetNext() &;

    private:
        MetadataEntry(uint32_t identifier, uint32_t offset, uint32_t length, const std::vector<MetadataEntry> &&children) : m_identifier(identifier), m_offset(offset), m_length(length), m_state(State::NotCompleted), m_children(std::move(children)), m_parent(nullptr)
        {
        }

        uint32_t m_identifier{};                 ///< Entry identifier.
        uint32_t m_offset{};                     ///< Entry offset.
        uint32_t m_length{};                     ///< Entry length.
        State m_state{};                         ///< Entry state.
        std::vector<MetadataEntry> m_children{}; ///< Entry's children (other entries).
        MetadataEntry *m_parent{nullptr};        ///< Entry's parent (null if root entry).
    };
}

#endif

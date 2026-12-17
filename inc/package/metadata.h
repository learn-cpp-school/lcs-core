/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef METADATA_H
#define METADATA_H

#include "../../inc/package/metadata_entry.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace Lcs::Core::Package
{
    /**
     * @brief Represents package metadata.
     */
    class Metadata
    {
    public:
        static Metadata ToMetadata(const uint8_t *buffer, std::size_t bufferLength, std::size_t &index);

        Metadata() : m_entry()
        {
        }

        Metadata &operator=(const Metadata &other);
        Metadata(Metadata &&other);

        void RefreshFamily();
        void UpdateState(uint32_t identifier, State state);
        void RefreshState();
        State DetermineStateFromChidlren() const;
        const MetadataEntry &GetEntry() const & { return m_entry; }
        MetadataEntry &GetMutableEntry() & { return m_entry; }
        std::vector<MetadataEntry *> GetAllQuizzes(State state) &;
        std::vector<MetadataEntry *> GetAllExercises(State state) &;

    private:
        Metadata(MetadataEntry &&entry) : m_entry(std::move(entry))
        {
        }

        void UpdateState(MetadataEntry &entry, uint32_t identifier, State state);
        void RefreshState(MetadataEntry &entry);
        State DetermineStateFromChidlren(const MetadataEntry &entry) const;
        void GetAllQuizzes(State state, std::vector<MetadataEntry *> &list, MetadataEntry &entry) &;
        void GetAllExercises(State state, std::vector<MetadataEntry *> &list, MetadataEntry &entry) &;

        MetadataEntry m_entry; ///< Metadata root entry.
    };
}

#endif

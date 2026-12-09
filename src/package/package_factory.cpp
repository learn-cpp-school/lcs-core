/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/package.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/package/package_factory.h"
#include "../../inc/utils/bytes_utils.h"

namespace Lcs::Core::Package
{
    const std::string PackageFactory::ProgressFilePath{"save.clcs"};
    LoadState PackageFactory::m_loadState{LoadState::New};

    void PackageFactory::Load()
    {
        auto buffer = Abstraction::AbstractionFactory::GetInstance()->ReadFileContentAsBinary(Data::DataFactory::To(ProgressFilePath));

        if (!buffer.empty())
        {
            auto ret = Deserialize(buffer);

            if (ret)
            {
                m_loadState = LoadState::LoadingSucceeded;
            }
            else
            {
                m_loadState = LoadState::LoadingFailed;
            }
        }
        else
        {
            m_loadState = LoadState::New;
        }

        Save();
    }

    void PackageFactory::Save()
    {
        std::vector<uint8_t> buffer{};
        Package::GetInstance().RefreshState();
        Serialize(buffer);
        std::ignore = Abstraction::AbstractionFactory::GetInstance()->WriteFileContent(Data::DataFactory::To(ProgressFilePath), buffer);
    }

    bool PackageFactory::Deserialize(const std::vector<uint8_t> &buffer)
    {
        std::size_t index = 0U;
        std::size_t bufferLength = buffer.size();
        auto version = Version::ToVersion(buffer.data(), bufferLength, index);

        if (version.major != Core::GetSaveVersion().major)
        {
            // Stop deserialization if major versions mismatch
            return false;
        }

        auto &metadata = Package::GetInstance().GetMutableMetadata();

        try
        {
            while (true)
            {
                auto identifier = Utils::BytesUtils::BytesTo<uint32_t>(buffer.data(), bufferLength, index);
                auto state = static_cast<State>(Utils::BytesUtils::BytesTo<uint8_t>(buffer.data(), bufferLength, index));

                metadata.UpdateState(identifier, state);
            }
        }
        catch (const std::exception &)
        {
            // Occurs when finished
        }

        return true;
    }

    void PackageFactory::Serialize(std::vector<uint8_t> &buffer)
    {
        auto &metadata = Package::GetInstance().GetMetadata();

        Core::GetSaveVersion().Serialize(buffer);
        Serialize(metadata.GetEntry(), buffer);
    }

    void PackageFactory::Serialize(const MetadataEntry &entry, std::vector<uint8_t> &buffer)
    {
        Utils::BytesUtils::ToBytes(entry.GetIdentifier(), buffer);
        Utils::BytesUtils::ToBytes(static_cast<uint8_t>(entry.GetState()), buffer);
        for (const auto &child : entry.GetChildren())
        {
            Serialize(child, buffer);
        }
    }
}

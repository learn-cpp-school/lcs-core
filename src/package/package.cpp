/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/package/package.h"
#include "../../inc/abstraction/abstraction_factory.h"
#include "../../inc/package/package_factory.h"
#include "../../inc/utils/bytes_utils.h"
#include "../../inc/utils/utils.h"
#include "../../inc/version.h"

#include <utility>

namespace Lcs::Core::Package
{
    Package Package::m_instance{};
    const std::string Package::MetadataUrl{"https://github.com/learn-cpp-school/lcs-package/releases/latest/download/metadata.lcs"};
    const std::string Package::PackageUrl{"https://github.com/learn-cpp-school/lcs-package/releases/latest/download/package.lcs"};
    const std::string Package::VersionUrl{"https://api.github.com/repos/learn-cpp-school/lcs-package/releases/latest"};
    const std::string Package::MetadataLocalFileName{"metadata.lcs"};
    const std::string Package::PackageLocalFileName{"package.lcs"};
    const std::array<uint8_t, 32> Package::PublicX{0x22, 0xab, 0x3c, 0x42, 0x89, 0x08, 0x61, 0x4f,
                                                   0x15, 0x1f, 0x70, 0xa4, 0xd4, 0x91, 0x39, 0x23,
                                                   0x3a, 0x1f, 0x0c, 0xb2, 0x70, 0xb0, 0xb4, 0x31,
                                                   0xca, 0x89, 0xe9, 0xf8, 0x1a, 0x55, 0xfc, 0xb5};
    const std::array<uint8_t, 32> Package::PublicY{0xd0, 0x96, 0x56, 0x9e, 0xa8, 0x6a, 0xf8, 0xaa,
                                                   0x0e, 0xc3, 0x5f, 0x7a, 0x14, 0xfe, 0xcf, 0xf2,
                                                   0xbc, 0xf0, 0x95, 0xe1, 0x37, 0xda, 0xda, 0xcd,
                                                   0x1c, 0x38, 0x62, 0x9c, 0x11, 0xfb, 0x33, 0x33};

    Result Package::InitP(std::stop_token token)
    {
        auto result = Result::Success;
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto metadataExists = abstraction->FileExist(Data::DataFactory::To(MetadataLocalFileName));
        auto packageExist = abstraction->FileExist(Data::DataFactory::To(PackageLocalFileName));

        if (!metadataExists || !packageExist)
        {
            result = DownloadFiles(token);
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = CheckFilesSignature();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = ReadFiles();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = CheckFilesVersion();
        }

        if ((result == Result::Success) && metadataExists && packageExist)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = CheckRemoteVersion();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            PackageFactory::Load();
            RefreshState();
            PackageFactory::Save();
        }

        return result;
    }

    Result Package::PickRemotePackageP(std::stop_token token)
    {
        m_result = Result::GettingNewVersion;

        auto result = DownloadFiles(token);

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = CheckFilesSignature();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = ReadFiles();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            result = CheckFilesVersion();
        }

        if (result == Result::Success)
        {
            CHECK_STOP_TOKEN_R(token, Result::Aborted);
            PackageFactory::Load();
            RefreshState();
            PackageFactory::Save();
        }

        return (result == Result::Success) ? Result::GotNewVersion : result;
    }

    Result Package::DownloadFiles(std::stop_token token)
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto success = abstraction->DownloadFile(MetadataUrl, Data::DataFactory::To(MetadataLocalFileName), token);

        if (success)
        {
            success = abstraction->DownloadFile(PackageUrl, Data::DataFactory::To(PackageLocalFileName), token);
        }

        return success ? Result::Success : Result::DownloadFailure;
    }

    Result Package::CheckFilesSignature()
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto verified = abstraction->CheckSha256Signature(Data::DataFactory::To(MetadataLocalFileName), PublicX, PublicY);

        if (!verified)
        {
            return Result::SigningFailure;
        }

        verified = abstraction->CheckSha256Signature(Data::DataFactory::To(PackageLocalFileName), PublicX, PublicY);

        if (!verified)
        {
            return Result::SigningFailure;
        }

        return Result::Success;
    }

    Result Package::ReadFiles()
    {
        auto result = ReadMetadata();

        if (result == Result::Success)
        {
            result = ReadPackage();
        }

        return result;
    }

    Result Package::ReadMetadata()
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto rawHeader = abstraction->ReadFileContentAsBinary(Data::DataFactory::To(MetadataLocalFileName), 0U, Header::Length());
        auto rawHeaderLength = rawHeader.size();

        try
        {
            std::size_t index = 0U;
            m_metadataHeader = Header::ToHeader(rawHeader.data(), rawHeaderLength, index);
        }
        catch (const std::exception &)
        {
            return Result::DecodingFailure;
        }

        if (!m_metadataHeader.IsValid())
        {
            return Result::DataInvalid;
        }

        auto rawMetadata = abstraction->ReadFileContentAsBinary(Data::DataFactory::To(MetadataLocalFileName), rawHeaderLength, m_metadataHeader.GetLength());
        auto rawMetadataLength = rawMetadata.size();

        try
        {
            std::size_t index = 0U;
            m_metadata = Metadata::ToMetadata(rawMetadata.data(), rawMetadataLength, index);
            m_metadata.RefreshFamily();
        }
        catch (const std::exception &)
        {
            return Result::DecodingFailure;
        }

        return Result::Success;
    }

    Result Package::ReadPackage()
    {
        auto abstraction = Abstraction::AbstractionFactory::GetInstance();
        auto verified = abstraction->CheckSha256Signature(Data::DataFactory::To(PackageLocalFileName), PublicX, PublicY);

        if (!verified)
        {
            return Result::SigningFailure;
        }

        auto rawHeader = abstraction->ReadFileContentAsBinary(Data::DataFactory::To(PackageLocalFileName), 0U, Header::Length());
        auto rawHeaderLength = rawHeader.size();

        try
        {
            std::size_t index = 0U;
            m_packageHeader = Header::ToHeader(rawHeader.data(), rawHeaderLength, index);
        }
        catch (const std::exception &)
        {
            return Result::DecodingFailure;
        }

        if (!m_packageHeader.IsValid())
        {
            return Result::DataInvalid;
        }

        return Result::Success;
    }

    Result Package::CheckFilesVersion()
    {
        if (m_metadataHeader.GetVersion() == m_packageHeader.GetVersion())
        {
            return Result::Success;
        }
        else
        {
            return Result::VersionMismatch;
        }
    }

    Result Package::CheckRemoteVersion()
    {
        auto rawContent = Abstraction::AbstractionFactory::GetInstance()->GetRest(VersionUrl);
        auto version = Utils::VersionExtractor::ExtractVersion(rawContent);

        if (version > m_packageHeader.GetVersion())
        {
            return Result::NewVersion;
        }

        return Result::Success;
    }

    void Package::RefreshState()
    {
        m_metadata.RefreshState();
    }
}

/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef PACKAGE_H
#define PACKAGE_H

#include "../../inc/package/header.h"
#include "../../inc/data/data_factory.h"
#include "../../inc/package/metadata.h"

#include <array>
#include <cstdint>
#include <memory>
#include <stop_token>
#include <string>

namespace Lcs::Core::Package
{
    /**
     * @brief Possible result for Package APIs.
     */
    enum class Result
    {
        // Ok
        Success,           ///< Result indicates success.
        NewVersion,        ///< Result indicates a new version.
        NotInitialized,    ///< Result indicates that initialization is not done.
        GettingNewVersion, ///< Result indicates that a new version is currently recovered.
        GotNewVersion,     ///< Result indicates that a new version has been recovered.
        // Nok
        DownloadFailure, ///< Result indicates a download failure.
        DecodingFailure, ///< Result indicates a decoding failure.
        SigningFailure,  ///< Result indicates a signing failure.
        DataInvalid,     ///< Result indicates that data is invalid.
        VersionMismatch, ///< Result indicates versions mismatch.
        Aborted,         ///< Result indicates an abortion.
    };

    /**
     * @brief Handles the package files and provides access to their content.
     */
    class Package
    {
    public:
        static Package &GetInstance()
        {
            return m_instance;
        }

        void Init(std::stop_token token)
        {
            m_result = InitP(token);
        }

        void PickRemotePackage(std::stop_token token)
        {
            m_result = PickRemotePackageP(token);
        }

        const Metadata &GetMetadata() const &
        {
            return m_metadata;
        }

        Metadata &GetMutableMetadata() &
        {
            return m_metadata;
        }

        const Version GetVersion() const
        {
            return m_metadataHeader.GetVersion();
        }

        Result GetResult() const
        {
            return m_result;
        }

        void RefreshState();

        static const std::string GetPackageFilePath()
        {
            return Data::DataFactory::To(PackageLocalFileName);
        }

    private:
        Package() : m_metadata(), m_metadataHeader(), m_packageHeader(), m_result(Result::NotInitialized)
        {
        }

        Result InitP(std::stop_token token);
        Result PickRemotePackageP(std::stop_token token);
        Result DownloadFiles(std::stop_token token);
        Result CheckFilesSignature();
        Result ReadFiles();
        Result ReadMetadata();
        Result ReadPackage();
        Result CheckFilesVersion();
        Result CheckRemoteVersion();

        static Package m_instance;
        static const std::string MetadataUrl;
        static const std::string PackageUrl;
        static const std::string VersionUrl;
        static const std::string MetadataLocalFileName;
        static const std::string PackageLocalFileName;
        static const std::array<uint8_t, 32> PublicX;
        static const std::array<uint8_t, 32> PublicY;

        Metadata m_metadata;     ///< Package metadata.
        Header m_metadataHeader; ///< Package metadata header.
        Header m_packageHeader;  ///< Package header.
        Result m_result;         ///< Package result.
    };
}

#endif
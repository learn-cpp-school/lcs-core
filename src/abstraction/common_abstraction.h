/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef COMMON_ABSTRACTION_H
#define COMMON_ABSTRACTION_H

#include "../../inc/abstraction/i_abstraction.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Lcs::Core::Abstraction
{
    /**
     * @brief CommonAbstraction abstraction module class.
     *
     * @details Abstraction APIs which are common to all platform.
     */
    class CommonAbstraction : public IAbstraction
    {
    public:
        bool MkDirectory(const std::string_view path) override;
        bool RmDirectory(const std::string_view path) override;
        bool CopyFileContent(const std::string_view sourcePath, const std::string_view destinationPath) override;
        bool FileExist(const std::string_view path) override;
        std::string ReadFileContentAsString(const std::string_view path) override;
        std::vector<uint8_t> ReadFileContentAsBinary(const std::string_view path) override;
        std::vector<uint8_t> ReadFileContentAsBinary(const std::string_view path, std::size_t index, std::size_t length) override;
        bool WriteFileContent(const std::string_view path, const std::string_view content) override;
        bool WriteFileContent(const std::string_view path, const std::vector<uint8_t> &buffer) override;
    };
}

#endif
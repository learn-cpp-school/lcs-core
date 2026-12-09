/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "common_abstraction.h"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace Lcs::Core::Abstraction
{
    bool CommonAbstraction::MkDirectory(const std::string_view path)
    {
        try
        {
            const std::filesystem::path directoryPath{path};

            return std::filesystem::create_directory(directoryPath) ||
                   std::filesystem::is_directory(directoryPath);
        }
        catch (const std::filesystem::filesystem_error &error)
        {
            std::cerr << "Could not create directory: " << error.what() << '\n';
            return false;
        }
    }

    bool CommonAbstraction::RmDirectory(const std::string_view path)
    {
        try
        {
            return std::filesystem::remove_all(std::filesystem::path{path}) > 0;
        }
        catch (const std::filesystem::filesystem_error &error)
        {
            std::cerr << "Could not remove directory: " << error.what() << '\n';
            return false;
        }
    }

    bool CommonAbstraction::CopyFileContent(const std::string_view sourcePath, const std::string_view destinationPath)
    {
        try
        {
            return std::filesystem::copy_file(
                std::filesystem::path{sourcePath},
                std::filesystem::path{destinationPath},
                std::filesystem::copy_options::overwrite_existing);
        }
        catch (const std::filesystem::filesystem_error &error)
        {
            std::cerr << "Copy failed: " << error.what() << '\n';
            return false;
        }
    }

    bool CommonAbstraction::FileExist(const std::string_view path)
    {
        std::error_code error;
        return std::filesystem::exists(std::filesystem::path{path}, error) && !error;
    }

    std::string CommonAbstraction::ReadFileContentAsString(const std::string_view path)
    {
        const std::filesystem::path filePath{path};
        std::ifstream file(filePath, std::ios::binary);

        if (!file)
        {
            std::cerr << "Could not open file: " << filePath.string() << '\n';
            return {};
        }

        return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }

    std::vector<uint8_t> CommonAbstraction::ReadFileContentAsBinary(const std::string_view path)
    {
        const std::filesystem::path filePath{path};
        std::ifstream file(filePath, std::ios::binary | std::ios::ate);

        if (!file)
        {
            std::cerr << "Could not open file: " << filePath.string() << '\n';
            return {};
        }

        const std::streamsize size = file.tellg();
        if (size < 0)
        {
            std::cerr << "Could not determine file size: " << filePath.string() << '\n';
            return {};
        }

        std::vector<uint8_t> buffer(static_cast<std::size_t>(size));
        file.seekg(0, std::ios::beg);

        if ((size > 0) && !file.read(reinterpret_cast<char *>(buffer.data()), size))
        {
            std::cerr << "Could not read file: " << filePath.string() << '\n';
            return {};
        }

        return buffer;
    }

    std::vector<uint8_t> CommonAbstraction::ReadFileContentAsBinary(const std::string_view path, std::size_t index, std::size_t length)
    {
        const std::filesystem::path filePath{path};
        std::ifstream file(filePath, std::ios::binary | std::ios::ate);

        if (!file)
        {
            std::cerr << "Could not open file: " << filePath.string() << '\n';
            return {};
        }

        const std::streamsize fileSize = file.tellg();
        if (fileSize < 0)
        {
            std::cerr << "Could not determine file size: " << filePath.string() << '\n';
            return {};
        }

        const auto size = static_cast<std::size_t>(fileSize);
        if (index >= size || length == 0)
        {
            return {};
        }

        const std::size_t bytesToRead = std::min(length, size - index);
        std::vector<uint8_t> buffer(bytesToRead);

        file.seekg(static_cast<std::streamoff>(index), std::ios::beg);
        if (!file)
        {
            std::cerr << "Could not seek in file: " << filePath.string() << '\n';
            return {};
        }

        if (!file.read(
                reinterpret_cast<char *>(buffer.data()),
                static_cast<std::streamsize>(bytesToRead)))
        {
            std::cerr << "Could not read file: " << filePath.string() << '\n';
            return {};
        }

        return buffer;
    }

    bool CommonAbstraction::WriteFileContent(const std::string_view path, const std::string_view content)
    {
        std::ofstream file(std::filesystem::path{path}, std::ios::binary);

        if (!file)
        {
            std::cerr << "Could not open file for writing: " << path << '\n';
            return false;
        }

        return static_cast<bool>(file.write(content.data(), static_cast<std::streamsize>(content.size())));
    }

    bool CommonAbstraction::WriteFileContent(const std::string_view path, const std::vector<uint8_t> &buffer)
    {
        std::ofstream file(std::filesystem::path{path}, std::ios::binary);

        if (!file)
        {
            std::cerr << "Could not open file for writing: " << path << '\n';
            return false;
        }

        return buffer.empty() || static_cast<bool>(file.write(
                                     reinterpret_cast<const char *>(buffer.data()),
                                     static_cast<std::streamsize>(buffer.size())));
    }
}
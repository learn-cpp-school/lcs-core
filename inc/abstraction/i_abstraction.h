/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef I_ABSTRACTION_H
#define I_ABSTRACTION_H

#include <array>
#include <cstdint>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace Lcs::Core::Abstraction
{
    /**
     * @brief List of key inputs supported.
     */
    enum class KeyInput
    {
        None,    ///< No key input.
        Up,      ///< Key input is up.
        Down,    ///< Key input is down.
        Left,    ///< Key input is left.
        Right,   ///< Key input is right.
        Enter,   ///< Key input is enter.
        Escape,  ///< Key input is escape.
        Quit,    ///< Key input is quit.
        Options, ///< Key input is options.
        Space    ///< Key input is space.
    };

    /**
     * @brief List of program status.
     */
    enum class ProgramStatus
    {
        Success,       ///< Program was successful.
        FailedToStart, ///< Failed to start the program.
        Timeout,       ///< Program has timeouted.
        Cancelled,     ///< Program has been cancelled.
        Error          ///< Program had an error.
    };

    /**
     * @brief Interface for the abstraction module.
     */
    class IAbstraction
    {
    public:
        virtual ~IAbstraction() = default;

        virtual ProgramStatus StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken = {}) = 0;
        ProgramStatus StartProgram(const std::string_view programPathAndArgs, std::size_t timeout, std::stop_token stopToken = {})
        {
            std::string output;

            return StartProgram(programPathAndArgs, timeout, output, stopToken);
        }

        virtual ProgramStatus StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::string &output, std::stop_token stopToken = {}) = 0;
        ProgramStatus StartProgramAsync(const std::string_view programPathAndArgs, std::size_t timeout, std::stop_token stopToken = {})
        {
            std::string output;

            return StartProgramAsync(programPathAndArgs, timeout, output, stopToken);
        }

        /**
         * @brief Creates a directory at the specified path.
         *
         * @param path The path where the directory should be created.
         *
         * @return true if the directory was created successfully, false otherwise.
         */
        virtual bool MkDirectory(const std::string_view path) = 0;

        /**
         * @brief Removes a directory at the specified path, and its contents recursively.
         *
         * @param path The path of the directory to delete.
         *
         * @return true if the directory was deleted successfully, false otherwise.
         */
        virtual bool RmDirectory(const std::string_view path) = 0;

        /**
         * @brief Check if a file exists at the specified path.
         *
         * @param path The path of the file to check.
         *
         * @return true if the file exists, false otherwise.
         */
        virtual bool FileExist(const std::string_view path) = 0;

        /**
         * @brief Copy a file from source path to destinatin path.
         *
         * @param sourcePath The path of the file to copy.
         * @param destinationPath The path where to copy the file.
         *
         * @return true if the file was copied successfully, false otherwise.
         */
        virtual bool CopyFileContent(const std::string_view sourcePath, const std::string_view destinationPath) = 0;

        /**
         * @brief Read content of the specified file as a string.
         *
         * @param path The path of the file to read.
         *
         * @return The file content, or an empty string if the file could not be read.
         */
        virtual std::string ReadFileContentAsString(const std::string_view path) = 0;

        /**
         * @brief Read content of the specified file as uint8_t buffer.
         *
         * @param path The path of the file to read.
         *
         * @return The file content, or an empty vector if the file could not be read.
         */
        virtual std::vector<uint8_t> ReadFileContentAsBinary(const std::string_view path) = 0;

        /**
         * @brief Read content of the specified file as uint8_t buffer starting at specified index and for given length
         *
         * @param path The path of the file to read.
         * @param index Index in the file where to start the read.
         * @param length Number of bytes to read.
         *
         * @return The file content, or an empty vector if the file could not be read.
         */
        virtual std::vector<uint8_t> ReadFileContentAsBinary(const std::string_view path, std::size_t index, std::size_t length) = 0;

        /**
         * @brief Write the content as string into the specified file.
         *
         * @param path The path of the file to write.
         * @param content Content to write.
         *
         * @return true if the file was written successfully, false otherwise.
         */
        virtual bool WriteFileContent(const std::string_view path, const std::string_view content) = 0;

        /**
         * @brief Write the content as uint8_t buffer into the specified file.
         *
         * @param path The path of the file to write.
         * @param buffer Content to write.
         *
         * @return true if the file was written successfully, false otherwise.
         */
        virtual bool WriteFileContent(const std::string_view path, const std::vector<uint8_t> &buffer) = 0;

        /**
         * @brief Open the specified file.
         *
         * @param path The path of the file to open.
         *
         * @return true if the file was opened successfully, false otherwise.
         */
        virtual bool OpenFile(const std::string_view path) = 0;

        /**
         * @brief Get the key pressed by the user.
         *
         * @param blocking Whether or not to block until the user press a key.
         *
         * @return KeyInput::None if none pressing (only when blocking = false), any other otherwise.
         */
        virtual KeyInput GetKeyInput(bool blocking) = 0;

        /**
         * @brief Download a file from the specified URL.
         *
         * @param url The URL of the file to download.
         *
         * @return The content of the downloaded file, or an empty vector if the download failed.
         */
        virtual std::vector<uint8_t> DownloadFile(const std::string_view url) = 0;

        /**
         * @brief Perform a GET request to the specified URL.
         *
         * @param url The URL to request.
         *
         * @return The response body, or an empty string if the request failed.
         */
        virtual std::string GetRest(std::string url) = 0;

        /**
         * @brief Download a file from the specified URL directly to disk.
         *
         * @param url The URL of the file to download.
         * @param path The path where the downloaded file should be written.
         *
         * @return true if the file was downloaded successfully, false otherwise.
         */
        virtual bool DownloadFile(const std::string_view url, const std::string_view path, std::stop_token stopToken = {}) = 0;

        /**
         * @brief Check the SHA-256 signature of the given file.
         *
         * @param path The path of the file to check the signature for.
         * @param publicX The public X coordinate.
         * @param publicY The public Y coordinate.
         *
         * @return true if the signature is valid, false otherwise.
         */
        virtual bool CheckSha256Signature(const std::string_view &path, const std::array<uint8_t, 32> &publicX, const std::array<uint8_t, 32> &publicY) = 0;

        /**
         * @brief Get the name of the operating system.
         *
         * @return The operating system name.
         */
        virtual std::string GetOperatingSystemName() = 0;

        /**
         * @brief Clear the console and reset the cursor position.
         */
        virtual void ClearConsole() = 0;

        /**
         * @brief Get the visible console width in columns.
         *
         * @return The width, or std::nullopt if it cannot be determined.
         */
        virtual std::optional<std::size_t> GetConsoleWidth() = 0;

        /**
         * @brief Set the console cursor position.
         *
         * @param row The row where to set the cursor.
         * @param column The column where to set the cursor.
         */
        virtual void SetConsoleCursorPosition(int row, int column) = 0;

        /**
         * @brief Open the specified URL in the default browser.
         *
         * @param url The URL to open.
         */
        virtual void OpenUrl(const std::string_view &url) = 0;

        /**
         * @brief Copy text to or read text from the local clipboard.
         *
         * @param text Text to copy when access is true; receives clipboard text otherwise.
         * @param access Whether to copy text to the clipboard.
         */
        virtual void ClipboardAccess(std::string &text, bool access) = 0;
    };
}

#endif
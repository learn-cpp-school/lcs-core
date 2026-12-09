/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef EXERCISE_H
#define EXERCISE_H

#include "metadata_entry.h"

#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace Lcs::Core::Package
{
    /**
     * @brief List of exercise results.
     */
    enum class ExerciseResult
    {
        None,                 ///< Exercise result default.
        InitializationFailed, ///< Exercise result indicates that initialization failed.
        Correct,              ///< Exercise result indicates success.
        CompilationError,     ///< Exercise result indicates a compilation error.
        TimeoutError,         ///< Exercise result indicates a timeout error.
        RuntimeError,         ///< Exercise result indicates a runtime error.
    };

    /**
     * @brief Represents a file entry.
     */
    struct FileEntry
    {
        std::string name{};    ///< File name.
        std::string content{}; ///< File content.
        std::string path{};    ///< File path.
    };

    /**
     * @brief Represents an exercise.
     */
    class Exercise
    {
    public:
        Exercise(MetadataEntry &entry);
        ~Exercise();

        void CheckUserSolution(std::stop_token token);
        void ResetUserCode();
        ExerciseResult GetResult() const { return m_result; }
        const std::string_view GetWorkingFolderName() const { return m_workingFolderName; }
        const std::string_view GetName() const { return m_name; }
        const FileEntry &GetDescription() const { return m_description; }
        const FileEntry &GetBaseCode() const { return m_baseCode; }
        const FileEntry &GetSolutionCode() const { return m_solutionCode; }
        const std::vector<FileEntry> &GetComplementaryCode() const { return m_complementaryCode; }
        const FileEntry &GetUserCode() const { return m_userSource; }
        const std::string GetBinaryPath() const { return m_workingFolderName + "/" + Binary; }
        const std::string_view GetInclude() const { return m_workingFolderName; }
        const std::string_view GetBuildOutput() const { return m_buildOutput; }
        const std::string_view GetRuntimeOutput() const { return m_runtimeOutput; }

    private:
        static constexpr std::size_t StartUserProgramTimeout = 10000U;
        static const std::string UserSource;
        static const std::string SourceExtension;
        static const std::string HeaderExtension;
        static const std::string Binary;

        ExerciseResult m_result;                    ///< Current result of the exercise.
        std::string m_workingFolderName;            ///< Name of the folder where are stored the exercise files.
        std::string m_name;                         ///< Exercise name.
        FileEntry m_description;                    ///< Exercise description.
        FileEntry m_baseCode;                       ///< Exercise base file (shown to user).
        FileEntry m_solutionCode;                   ///< Exercise solution file (optionally shown to user).
        std::vector<FileEntry> m_complementaryCode; ///< List of complementary files (shown to user).
        std::vector<FileEntry> m_sourceCode;        ///< List of source files.
        std::vector<FileEntry> m_headerCode;        ///< List of header files.
        FileEntry m_userSource;                     ///< Exercise user file (file that user work on).
        std::string m_buildOutput;                  ///< Build output.
        std::string m_runtimeOutput;                ///< Runtime output.
    };
}

#endif

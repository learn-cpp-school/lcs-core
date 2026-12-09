/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef TOOLCHAIN_FACTORY_H
#define TOOLCHAIN_FACTORY_H

#include "toolchain.h"
#include "../../inc/core.h"

#include <memory>
#include <stop_token>
#include <string_view>
#include <vector>

namespace Lcs::Core::Toolchain
{
    /**
     * @brief List of results.
     */
    enum class Result
    {
        None = 0,     ///< Result default.
        Success = 0,  ///< Result indicates a success.
        Failed,       ///< Result indicates a failure.
        AlreadyExists ///< Result indicates that object already exists.
    };

    /**
     * @brief Provides access to toolchains.
     */
    class ToolchainFactory
    {
    public:
        static void Load();
        static void Save();
        static void DetectToolchains(std::stop_token token);
        static void SetToolchain(const std::string_view path);
        static void AddToolchain(const std::string_view path, std::stop_token token = {});
        static void RemoveToolchain(const std::string_view path);

        static std::shared_ptr<Toolchain> GetToolchain()
        {
            if (m_selected != NoToolchain)
            {
                return m_instances[m_selected];
            }

            return nullptr;
        }

        static const std::vector<std::shared_ptr<Toolchain>> &GetToolchains()
        {
            return m_instances;
        }

        static LoadState GetLoadState()
        {
            return m_loadState;
        }

        static Result GetResult()
        {
            return m_result;
        }

    private:
        static bool Deserialize(const std::vector<uint8_t> &buffer);
        static void Serialize(std::vector<uint8_t> &buffer);
        static void CheckToolchains();

        static constexpr std::size_t TryToolchainTimeout = 5000U;
        static constexpr uint16_t NoToolchain = static_cast<uint16_t>(-1);
        static const std::string ToolchainFilePath;

        static Result m_result;                                     ///< Result of the last operation performed.
        static uint16_t m_selected;                                 ///< Currently selected toolchain.
        static std::vector<std::shared_ptr<Toolchain>> m_instances; ///< List of toolchains.
        static LoadState m_loadState;                               ///< Toolchain loading state.
    };
}

#endif
/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef UTILS_H
#define UTILS_H

#include "../version.h"

#include <string>

namespace Lcs::Core::Utils
{
#define CHECK_STOP_TOKEN(token) \
    if (token.stop_requested()) \
    {                           \
        return;                 \
    }
#define CHECK_STOP_TOKEN_R(token, ret) \
    if (token.stop_requested())        \
    {                                  \
        return ret;                    \
    }

    /**
     * @brief Extract version (with format x.x.x, with x being a numeric value in range from 0 to 65535) from raw string.
     */
    class VersionExtractor
    {
    public:
        static Version ExtractVersion(const std::string &content)
        {
            Version version{0U, 0U, 0U};
            auto state = 0U;
            auto digitFound = false;

            for (auto i = 0U; i < content.size(); ++i)
            {
                if (std::isdigit(content[i]))
                {
                    digitFound = true;

                    if (state == 0U)
                    {
                        version.major *= 10U;
                        version.major += content[i] - '0';
                    }
                    else if (state == 1U)
                    {
                        version.minor *= 10U;
                        version.minor += content[i] - '0';
                    }
                    else if (state == 2U)
                    {
                        version.patch *= 10U;
                        version.patch += content[i] - '0';
                    }
                }
                else if (digitFound && (content[i] == '.'))
                {
                    digitFound = false;
                    state++;
                }
                else
                {
                    if (state >= 2U)
                    {
                        return version;
                    }

                    state = 0U;
                    version.major = 0U;
                    version.minor = 0U;
                    version.patch = 0U;
                }
            }

            return version;
        }
    };
}

#endif
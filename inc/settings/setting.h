/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef SETTING_H
#define SETTING_H

#include <cstdint>

namespace Lcs::Core::Settings
{
    /**
     * @brief Represents one setting.
     */
    template <typename T>
    class Setting
    {
    public:
        Setting() : m_value()
        {
        }

        Setting(T value) : m_value(value)
        {
        }

        void SetValue(T value)
        {
            m_value = value;
        }

        T GetValue() const
        {
            return m_value;
        }

    private:
        T m_value; ///< Setting value.
    };
}

#endif
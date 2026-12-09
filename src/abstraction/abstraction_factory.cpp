/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#include "../../inc/abstraction/abstraction_factory.h"
#if defined(_WIN32)
#include "windows_abstraction.h"
#elif defined(__APPLE__) && defined(__MACH__)
#include "macos_abstraction.h"
#elif defined(__linux__)
#include "linux_abstraction.h"
#endif

namespace Lcs::Core::Abstraction
{
    std::shared_ptr<IAbstraction> AbstractionFactory::m_instance{nullptr};

    bool AbstractionFactory::CreateAbstraction()
    {
        if (m_instance != nullptr)
        {
            return false;
        }

#if defined(_WIN32)
        m_instance = std::make_shared<WindowsAbstraction>();
#elif defined(__APPLE__) && defined(__MACH__)
        m_instance = std::make_shared<MacosAbstraction>();
#elif defined(__linux__)
        m_instance = std::make_shared<LinuxAbstraction>();
#else
#error Unsupported platform
#endif

        return true;
    }
}

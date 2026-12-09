/**
 * Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)
 *
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 */

#ifndef ABSTRACTION_FACTORY_H
#define ABSTRACTION_FACTORY_H

#include "i_abstraction.h"

#include <memory>

namespace Lcs::Core::Abstraction
{
    /**
     * @brief Abstraction factory module class.
     *
     * @details Provide method helpers to create instances of abstraction module classes.
     */
    class AbstractionFactory
    {
    public:
        static bool CreateAbstraction();
        static std::shared_ptr<IAbstraction> GetInstance()
        {
            return m_instance;
        }

    private:
        static std::shared_ptr<IAbstraction> m_instance;
    };
}

#endif
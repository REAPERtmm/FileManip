#pragma once

#include <stdio.h>
#include <type_traits>

namespace fm
{
    template <typename T>
        requires(std::is_constructible_v<T>)
    class OptionalField
    {
        bool m_isDefined;
        T m_value;

    public:
        OptionalField() : m_isDefined(false), m_value()
        {
        }

        OptionalField(const T& value) : m_isDefined(true), m_value(value)
        {
        }

        void Define(const T& value)
        {
            m_value     = value;
            m_isDefined = true;
        }

        void Undefine() { m_isDefined = false; }

        [[nodiscard]] bool IsDefined() const { return m_isDefined; }

        OptionalField& operator=(const T& value)
        {
            Define(value);
            return *this;
        }

        OptionalField& operator=(T* value)
        {
            if (value == nullptr)
            {
                Undefine();
            }
            else
            {
                Define(*value);
            }
            return *this;
        }

        explicit operator T&() const
        {
            return m_value;
        }

        explicit operator const T&() const
        {
            return m_value;
        }

        operator T() const
        {
            return m_value;
        }
    };
} // namespace fm

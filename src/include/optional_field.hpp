#pragma once

#include <stdio.h>
#include <type_traits>

namespace fm {

    template<typename  T>
    requires(std::is_constructible_v<T>)
    class optional_field {
        bool _isDefined;
        T _value;

    public:
        optional_field() : _isDefined(false), _value() { }
        optional_field(const T& value) : _isDefined(true), _value(value) { }

        void Define(const T& value) { _value = value; _isDefined = true; }
        void Undefine() { _isDefined = false; }

        [[nodiscard]] bool IsDefined() const { return _isDefined; }

        optional_field& operator=(const T& value) { Define(value); return *this; }
        optional_field& operator=(T* value) {
            if (value == nullptr) {
                Undefine();
            }
            else {
                Define(*value);
            }
            return *this;
        }

        explicit operator T&() const {
            return _value;
        }

        explicit operator const T&() const {
            return _value;
        }

         operator T() const {
            return _value;
        }
    };

} // fm
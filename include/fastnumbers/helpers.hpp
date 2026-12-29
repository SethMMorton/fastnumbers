#pragma once

#include <cstring>
#include <type_traits>

#include <Python.h>

/// The lower limit of the max string digit limit - taken from Python's docs
constexpr const std::size_t PYTHON_LOWER_STR_DIGIT_LIMIT = 640;

/// The default max string digit limit - taken from Python's docs
constexpr const std::size_t PYTHON_DEFAULT_MAX_STR_DIGIT_LIMIT = 4300;

/// Always evaluates to false - helps with static_assert messages
template <class>
inline constexpr bool always_false_v = false;

/// Aid in constructing multiple overloads from lambdas for std::visit
/// See https://en.cppreference.com/w/cpp/utility/variant/visit
template <class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

/// In-place addition of a number, handling reference counting.
inline void in_place_add(PyObject*& self, PyObject* x)
{
    // The in-place method *might* return a new object. As a result
    // we should be good citizens and decref the after the operation.
    PyObject* temp = self;
    self = PyNumber_InPlaceAdd(temp, x);
    Py_DECREF(temp);
}

/// In-place multiplication of a number, handling reference counting.
inline void in_place_multiply(PyObject*& self, PyObject* x)
{
    // The in-place method *might* return a new object. As a result
    // we should be good citizens and decref the after the operation.
    PyObject* temp = self;
    self = PyNumber_InPlaceMultiply(temp, x);
    Py_DECREF(temp);
}

/// In-place division of a number, handling reference counting.
inline void in_place_divide(PyObject*& self, PyObject* x)
{
    // The in-place method *might* return a new object. As a result
    // we should be good citizens and decref the after the operation.
    PyObject* temp = self;
    self = PyNumber_InPlaceFloorDivide(temp, x);
    Py_DECREF(temp);
}

/// In-place power of a number, handling reference counting.
inline void in_place_pow(PyObject*& self, PyObject* x)
{
    // The in-place method *might* return a new object. As a result
    // we should be good citizens and decref the after the operation.
    PyObject* temp = self;
    self = PyNumber_InPlacePower(temp, x, Py_None);
    Py_DECREF(temp);
}

/// Convert an integer to a Python long
template <typename T, typename std::enable_if_t<std::is_integral_v<T>, bool> = true>
inline PyObject* pyobject_from_int(const T value) noexcept
{
    if constexpr (std::is_same_v<T, long>) {
        return PyLong_FromLong(value);
    } else if constexpr (std::is_same_v<T, unsigned long>) {
        return PyLong_FromUnsignedLong(value);
    } else if constexpr (std::is_same_v<T, long long>) {
        return PyLong_FromLongLong(value);
    } else if constexpr (std::is_same_v<T, unsigned long long>) {
        return PyLong_FromUnsignedLongLong(value);
    } else if constexpr (std::is_signed_v<T>) {
        return PyLong_FromLong(static_cast<long>(value));
    } else {
        return PyLong_FromUnsignedLong(static_cast<unsigned long>(value));
    };
}

/// Return the max number of digits allowed for string to integer conversion.
inline std::size_t get_python_int_max_str_digits() noexcept
{
    PyObject* func = PySys_GetObject("get_int_max_str_digits"); // borrowed ref
    if (func == nullptr) {
        // If this function does not exist then this python version
        // does not support this concept and we don't limit the string max.
        return static_cast<std::size_t>(0);
    }
    PyObject* func_result = PyObject_CallNoArgs(func);
    if (func_result == nullptr) {
        PyErr_Clear();
        return PYTHON_DEFAULT_MAX_STR_DIGIT_LIMIT;
    }
    const std::size_t retval = PyLong_AsSize_t(func_result);
    Py_DECREF(func_result);
    if (retval == (std::size_t)-1 && PyErr_Occurred()) {
        PyErr_Clear();
        return PYTHON_DEFAULT_MAX_STR_DIGIT_LIMIT;
    }
    return retval;
}

/// @brief Determine if a string violates the int_max_str_digit threshold
/// @param str The string to check
/// @param len The string length
/// @param base The base used to parse the string
/// @return True if the length violates, false otherwise
inline bool
violates_max_digit_threshold(const char* str, const std::size_t len, const int base)
{
    if (base == 2 || base == 4 || base == 8 || base == 16 || base == 32
        || len <= PYTHON_LOWER_STR_DIGIT_LIMIT) {
        return false;
    }

    const std::size_t max_digits = get_python_int_max_str_digits();
    if (max_digits == 0) {
        return false;
    }

    std::size_t digit_count = 0;
    for (std::size_t i = 0; i < len; ++i) {
        digit_count += static_cast<std::size_t>(str[i] != '_');
    }
    return digit_count > max_digits;
}
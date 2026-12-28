#pragma once

#include <cmath>
#include <type_traits>

#include <Python.h>

#include "fastnumbers/helpers.hpp"
#include "fastnumbers/parser/base.hpp"
#include "fastnumbers/payload.hpp"
#include "fastnumbers/selectors.hpp"
#include "fastnumbers/user_options.hpp"

/**
 * \class NumericParser
 * \brief Parses numeric python objects
 */
class NumericParser final : public Parser {
public:
    /// Construct with a Python object
    explicit NumericParser(PyObject* obj, const UserOptions& options) noexcept
        : Parser(ParserType::NUMERIC, options)
        , m_obj(obj)
    {
        // Store the type of number that was found
        const NumberFlags flags = get_number_type();
        set_number_type(flags);

        // Record the sign
        // XXX: We are cheating a bit here - we are only getting the sign
        // for simple floats because we *know* that that is the only time
        // the sign is used for numbers. Otherwise, we would have to spend
        // more effort getting the sign for all cases.
        if (flags & NumberType::Float && !(flags & NumberType::User)) {
            set_negative(std::signbit(get_double()));
        }
    }
    NumericParser(PyObject*, const UserOptions&&) = delete;

    // No default constructor
    NumericParser() = delete;

    // Move construction is supported, but copying and assignment are not
    NumericParser(const NumericParser&) = delete;
    NumericParser(NumericParser&&) = default;
    NumericParser& operator=(const NumericParser&) = delete;
    NumericParser& operator=(NumericParser&&) = delete;
    ~NumericParser() = default;

    /// Convert the stored object to a python int
    RawPayload<PyObject*> as_pyint() const noexcept(false) override
    {
        if (get_number_type() == static_cast<NumberFlags>(NumberType::INVALID)) {
            return ErrorType::TYPE_ERROR;
        }
        return PyNumber_Long(m_obj);
    }

    /**
     * \brief Convert the stored object to a python float but possibly
     *        coerce to an integer
     * \param force_int Force the output to integer (takes precidence)
     * \param coerce Return as integer if the float is int-like
     */
    RawPayload<PyObject*> as_pyfloat(
        const bool force_int = false, const bool coerce = false
    ) const noexcept(false) override
    {
        if (get_number_type() == static_cast<NumberFlags>(NumberType::INVALID)) {
            return ErrorType::TYPE_ERROR;
        } else if (force_int) {
            if (options().do_denoise() && (get_number_type() & NumberType::IntLike)) {
                return Parser::float_as_int_without_noise(m_obj);
            } else {
                return python_as_int(m_obj);
            }
        } else if (coerce) {
            if (options().do_denoise() && (get_number_type() & NumberType::IntLike)) {
                return Parser::float_as_int_without_noise(m_obj);
            } else if (get_number_type() & (NumberType::IntLike | NumberType::Integer)) {
                return python_as_int(m_obj);
            } else {
                return catch_int_to_float_overflow(python_as_float(m_obj), m_obj);
            }
        } else {
            return catch_int_to_float_overflow(python_as_float(m_obj), m_obj);
        }
    }

    /// Check the type of the number.
    NumberFlags get_number_type() const noexcept override
    {
        // If this value is cached, use that instead of re-calculating
        static constexpr NumberFlags unset = NumberType::UNSET;
        if (Parser::get_number_type() != unset) {
            return Parser::get_number_type();
        }

        // Return quickly if the object is strictly of float or long (int) type.
        if (PyFloat_Check(m_obj)) {
            return float_properties(get_double(), NumberType::Float);
        } else if (PyLong_Check(m_obj)) {
            return flag_wrap(NumberType::Integer);
        }

        // In addition to being strictly a float or long, an object can
        // behave like one of those types without being one by defining
        // the __float__, __int__, or __index__ dunder methods.
        // Check for these, and if so return the same as above but with
        // the additional "User" property.
        PyNumberMethods* nmeth = Py_TYPE(m_obj)->tp_as_number;
        if (nmeth != nullptr) {
            if (nmeth->nb_float != nullptr) {
                const double val = PyFloat_AsDouble(m_obj);
                if (val == -1.0 && PyErr_Occurred()) {
                    PyErr_Clear();
                    // Yes, an error occurred, but it still *looks* like a float.
                    // Attempting to retrieve the value will expose the error.
                    return flag_wrap(NumberType::Float | NumberType::User);
                }
                return float_properties(val, NumberType::Float | NumberType::User);

            } else if (nmeth->nb_index != nullptr || nmeth->nb_int != nullptr) {
                return flag_wrap(NumberType::Integer | NumberType::User);
            }
        }

        // If here, the object is not numeric.
        return NumberType::INVALID;
    }

    /**
     * \brief Convert the contained value into a number C++
     *
     * You will need to check for conversion errors and overflows.
     */
    template <typename T>
    RawPayload<T> as_number() const noexcept
    {
        // Special handling for floating point numbers
        if constexpr (std::is_floating_point_v<T>) {
            // Fast path if we know it is not numeric
            if (!(get_number_type() & (NumberType::Float | NumberType::Integer))) {
                return ErrorType::TYPE_ERROR;
            }

            // Otherwise use the Python conversion function - this should handle
            // converting integers to double as well. Watch out for errors here too.
            const double value = PyFloat_AsDouble(m_obj);
            if (value == -1.0 && PyErr_Occurred()) {
                PyErr_Clear();
                return ErrorType::BAD_VALUE;
            }

            // Don't worry about overflow on casting to a smaller type because
            // too big will just become infinity, too small becomes zero.
            return static_cast<T>(value);
        } else {
            // Fast path if we know it is not an integer
            if (!(get_number_type() & NumberType::Integer)) {
                return (get_number_type() & NumberType::Float) ? ErrorType::BAD_VALUE
                                                               : ErrorType::TYPE_ERROR;
            }

            // Lambda used to pass a value into a RawPayload<T> object
            auto pass_value = [&](const auto value) -> RawPayload<T> {
                return cast_num_check_overflow<T>(value);
            };

            // Lambda used to pass an ErrorType into a RawPayload<T> object
            auto pass_error = [](const ErrorType err) -> RawPayload<T> {
                return err;
            };

            // Use special logic for the largest types, otherwise use a generic logic.
            if constexpr (std::is_same_v<T, long long>) {
                return check_for_error_py<long long>(
                    m_obj, PyLong_AsLongLongAndOverflow
                );
            } else if constexpr (std::is_same_v<T, unsigned long long>) {
                return check_for_error_py(PyLong_AsUnsignedLongLong(m_obj));
            } else if constexpr (std::is_signed_v<T>) {
                return std::visit(
                    overloaded { pass_error, pass_value },
                    check_for_error_py<long>(m_obj, PyLong_AsLongAndOverflow)
                );
            } else if constexpr (std::is_unsigned_v<T>) {
                return std::visit(
                    overloaded { pass_error, pass_value },
                    check_for_error_py<unsigned long>(PyLong_AsUnsignedLong(m_obj))
                );
            } else {
                static_assert(
                    always_false_v<T>, "invalid type given to NumericParser::as_number()"
                );
            }
        }
    }

    /**
     * \brief Convert the contained value into a number C++
     *
     * You will need to check for conversion errors and overflows.
     */
    template <typename T>
    void as_number(RawPayload<T>& value) const noexcept
    {
        value = as_number<T>();
    }

private:
    /// The Python object potentially under analysis
    PyObject* m_obj;

private:
    /// Return the object as a double. No error checking is performed.
    double get_double() const noexcept { return PyFloat_AS_DOUBLE(m_obj); }

    /// Convert the numeric object to a Python int.
    PyObject* python_as_int(PyObject* obj) const noexcept
    {
        // PyNumber_Long does not consider __float__ so in that case
        // we have to extract the float explicitly and then convert to an int.
        const bool is_float = bool(get_number_type() & NumberType::Float);
        const bool is_user = bool(get_number_type() & NumberType::User);
        if (is_float && is_user && !options().replicate_builtin_behavior()) {
            const double val = PyFloat_AsDouble(obj);
            if (val == -1.0 && PyErr_Occurred()) {
                return nullptr;
            }
            return PyLong_FromDouble(val);
        }
        return PyNumber_Long(obj);
    }

    /// Convert the numeric object to a Python float.
    PyObject* python_as_float(PyObject* obj) const noexcept
    {
        // PyNumber_Float does not consider __int__ so in that case
        // we have to extract the int explicitly and then convert to a float.
        const bool has_nmeth = Py_TYPE(m_obj)->tp_as_number != nullptr;
        const bool is_int = bool(get_number_type() & NumberType::Integer);
        const bool is_user = bool(get_number_type() & NumberType::User);
        const bool has_index
            = has_nmeth && Py_TYPE(m_obj)->tp_as_number->nb_index != nullptr;
        const bool has_int
            = has_nmeth && Py_TYPE(m_obj)->tp_as_number->nb_int != nullptr;
        const bool allow = !options().replicate_builtin_behavior();
        if (is_int && is_user && !has_index && has_int && allow) {
            PyObject* int_obj = PyNumber_Long(obj);
            if (int_obj != nullptr) {
                PyObject* float_obj = PyNumber_Float(int_obj);
                Py_DECREF(int_obj);
                return float_obj;
            }
            return int_obj; // raise the exception
        }
        return PyNumber_Float(obj);
    }

    /// Catch an OverflowError from converting a huge integer to a float
    /// and translate it to an internal error type (clearing the python error).
    /// All other values (including other errors) are propagated as-is.
    RawPayload<PyObject*>
    catch_int_to_float_overflow(PyObject* obj, PyObject* orig) const noexcept
    {
        if (obj == nullptr && !options().replicate_builtin_behavior() && PyErr_Occurred()
            && PyErr_ExceptionMatches(PyExc_OverflowError)) {
            PyErr_Clear();
            const int is_negative
                = PyObject_RichCompareBool(orig, Selectors::POS_ZERO, Py_LT);
            if (is_negative < 0) {
                PyErr_Clear();
            }
            return is_negative > 0 ? ErrorType::NEG_OVERFLOW : ErrorType::POS_OVERFLOW;
        }
        return obj;
    }

    /// Use the value of the float to add qualifiers
    /// if the float is infinite, NaN, or intlike.
    NumberFlags float_properties(const double val, NumberFlags props) const noexcept
    {
        if (std::isinf(val)) {
            props |= NumberType::Infinity;
        } else if (std::isnan(val)) {
            props |= NumberType::NaN;
        } else if (Parser::float_is_intlike(val)) {
            props |= NumberType::IntLike;
        }
        return flag_wrap(props);
    }

    /// Add FromNum to the return NumberFlags
    static constexpr NumberFlags flag_wrap(const NumberFlags val) noexcept
    {
        return NumberType::FromNum | val;
    }

    /// Helper for performing error checking
    template <typename T>
    RawPayload<T> check_for_error_py(T value) const noexcept
    {
        if (value == static_cast<T>(-1) && PyErr_Occurred()) {
            const ErrorType err = PyErr_ExceptionMatches(PyExc_OverflowError)
                ? ErrorType::INT_OVERFLOW
                : ErrorType::BAD_VALUE;
            PyErr_Clear();
            return err;
        }
        return value;
    }

    /// Helper for performing error checking
    template <typename T, typename Function>
    RawPayload<T> check_for_error_py(PyObject* obj, Function func) const noexcept
    {
        int overflow = false;
        const T value = func(m_obj, &overflow);
        if (overflow) {
            return ErrorType::INT_OVERFLOW;
        }
        if (value == static_cast<T>(-1) && PyErr_Occurred()) {
            PyErr_Clear();
            return ErrorType::BAD_VALUE;
        }
        return value;
    }
};

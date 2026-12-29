#pragma once

#include <utility>
#include <variant>

#include <Python.h>

#include "fastnumbers/helpers.hpp"
#include "fastnumbers/payload.hpp"
#include "fastnumbers/selectors.hpp"
#include "fastnumbers/user_options.hpp"

/**
 * \class Resolver
 * \brief Can resolve user input into the desired data type
 */
class Resolver {
public:
    /// Construct with user options
    /// Construct with user options
    explicit Resolver(const UserOptions& options) noexcept
        : m_options(options)
        , m_inf(Selectors::ALLOWED)
        , m_nan(Selectors::ALLOWED)
        , m_underflow(Selectors::ALLOWED)
        , m_overflow(Selectors::ALLOWED)
        , m_fail(Selectors::RAISE)
        , m_type_error(Selectors::RAISE)
    { }

    /// Copy resolver actions while binding to the owner's options
    Resolver(const Resolver& rhs, const UserOptions& options) noexcept
        : m_options(options)
        , m_inf(Selectors::incref(rhs.m_inf))
        , m_nan(Selectors::incref(rhs.m_nan))
        , m_underflow(Selectors::incref(rhs.m_underflow))
        , m_overflow(Selectors::incref(rhs.m_overflow))
        , m_fail(Selectors::incref(rhs.m_fail))
        , m_type_error(Selectors::incref(rhs.m_type_error))
    { }

    /// Move resolver actions while binding to the owner's options
    Resolver(Resolver&& rhs, const UserOptions& options) noexcept
        : m_options(options)
        , m_inf(std::exchange(rhs.m_inf, nullptr))
        , m_nan(std::exchange(rhs.m_nan, nullptr))
        , m_underflow(std::exchange(rhs.m_underflow, nullptr))
        , m_overflow(std::exchange(rhs.m_overflow, nullptr))
        , m_fail(std::exchange(rhs.m_fail, nullptr))
        , m_type_error(std::exchange(rhs.m_type_error, nullptr))
    { }

    Resolver(const Resolver&) = delete;
    Resolver(Resolver&&) = delete;
    Resolver& operator=(const Resolver&) = delete;

    /// Destruct
    ~Resolver() noexcept
    {
        Selectors::decref(m_inf);
        Selectors::decref(m_nan);
        Selectors::decref(m_underflow);
        Selectors::decref(m_overflow);
        Selectors::decref(m_fail);
        Selectors::decref(m_type_error);
    };

    /// Define how a value of infinity will be interpreted
    void set_inf_action(PyObject* inf_value) noexcept
    {
        m_inf = Selectors::incref(inf_value);
    }

    /// Define how a value of NaN will be interpreted
    void set_nan_action(PyObject* nan_value) noexcept
    {
        m_nan = Selectors::incref(nan_value);
    }

    // Define how an underflow will be interpreted
    void set_underflow_action(PyObject* underflow_value) noexcept
    {
        m_underflow = Selectors::incref(underflow_value);
    }

    // Define how an overflow will be interpreted
    void set_overflow_action(PyObject* overflow_value) noexcept
    {
        m_overflow = Selectors::incref(overflow_value);
    }

    /// Define how a conversion failure will be interpreted
    void set_fail_action(PyObject* fail_value) noexcept
    {
        m_fail = Selectors::incref(fail_value);
    }

    /// Define how a type error will be interpreted
    void set_type_error_action(PyObject* type_error_value) noexcept
    {
        m_type_error = Selectors::incref(type_error_value);
    }

    /// Resolve the payload into a Python object
    PyObject* resolve(PyObject* input, const Payload& payload) const noexcept
    {
        // std::visit will call the appropriate logic depending on what value
        // is currently stored in the Payload object.
        return std::visit(
            overloaded {

                // If the payload contains a Python object, just return directly
                [this, input](PyObject* retval) -> PyObject* {
                    if (retval == nullptr) {
                        return fail_action(input);
                    }
                    return retval; // do not increment, already has a refcount
                },

                // If the payload contains an action type, act on it
                [this, input](const ActionType atype) -> PyObject* {
                    switch (atype) {
                    // Return the appropriate value for when infinity is found
                    case ActionType::INF_ACTION:
                        return inf_action(input, false);

                    // Return the appropriate value for when negative infinity is found
                    case ActionType::NEG_INF_ACTION:
                        return inf_action(input, true);

                    // Return the appropriate value for when NaN is found
                    case ActionType::NAN_ACTION:
                        return nan_action(input, false);

                    // Return the appropriate value for when negative NaN is found
                    case ActionType::NEG_NAN_ACTION:
                        return nan_action(input, true);

                    // Return the appropriate value for when an underflow found
                    case ActionType::UNDERFLOW_ACTION:
                        return underflow_action(input, false);

                    // Return the appropriate value for when negative underflow found
                    case ActionType::NEG_UNDERFLOW_ACTION:
                        return underflow_action(input, true);

                    // Return the appropriate value for when an overflow found
                    case ActionType::OVERFLOW_ACTION:
                        return overflow_action(input, false);

                    // Return the appropriate value for when negative overflow found
                    case ActionType::NEG_OVERFLOW_ACTION:
                        return overflow_action(input, true);

                    // Directly raise for a max digits error
                    case ActionType::ERROR_MAX_DIGITS:
                        return raise_appropriate_exception(input, atype);

                    // These actions are indicative of TypeErrors
                    case ActionType::ERROR_BAD_TYPE_INT:
                    case ActionType::ERROR_BAD_TYPE_FLOAT:
                    case ActionType::ERROR_ILLEGAL_EXPLICIT_BASE:
                        return type_error_action(input, atype);

                    default:
                        return fail_action(input, atype);
                    }
                },
            },
            payload
        );
    }

private:
    /// The options owned by the associated Implementation
    const UserOptions& m_options;

    /// The desired return action for infinity
    PyObject* m_inf;

    /// The desired return action for NaN
    PyObject* m_nan;

    /// The desired return action for underflow
    PyObject* m_underflow;

    /// The desired return action for overflow
    PyObject* m_overflow;

    /// The desired return action for conversion failure
    PyObject* m_fail;

    /// The desired return action for invalid types
    PyObject* m_type_error;

private:
    /// Increment the refcount of a non-null object, then return the object
    static PyObject* increment_reference(PyObject* obj) noexcept
    {
        Py_IncRef(obj);
        return obj;
    }

    /// Return the appropriate action for a infinity
    PyObject* inf_obj(PyObject* input) const noexcept
    {
        return m_inf == Selectors::INPUT ? input : m_inf;
    }

    /// Return the appropriate action for a NaN
    PyObject* nan_obj(PyObject* input) const noexcept
    {
        return m_nan == Selectors::INPUT ? input : m_nan;
    }

    /// Return the appropriate action for an underflow
    PyObject* underflow_obj(PyObject* input) const noexcept
    {
        return m_underflow == Selectors::INPUT ? input : m_underflow;
    }

    /// Return the appropriate action for an overflow
    PyObject* overflow_obj(PyObject* input) const noexcept
    {
        return m_overflow == Selectors::INPUT ? input : m_overflow;
    }

    /// Return the appropriate action for a conversion failure
    PyObject* fail_obj(PyObject* input) const noexcept
    {
        return m_fail == Selectors::INPUT ? input : m_fail;
    }

    /// Return the appropriate action for a type error
    PyObject* type_error_obj(PyObject* input) const noexcept
    {
        return m_type_error == Selectors::INPUT ? input : m_type_error;
    }

    /// Return the appropriate value.
    PyObject* take_action(
        PyObject* input,
        PyObject* value,
        const bool negative,
        PyObject* neg_selector,
        PyObject* pos_selector,
        const char* invalid_msg
    ) const noexcept
    {
        if (value == Selectors::ALLOWED) {
            return increment_reference(negative ? neg_selector : pos_selector);
        } else if (value == Selectors::RAISE) {
            PyErr_SetString(PyExc_ValueError, invalid_msg);
            return nullptr;
        } else if (PyCallable_Check(value)) {
            return PyObject_CallFunctionObjArgs(value, input, nullptr);
        } else { // handles INPUT and a custom default value
            const bool do_sign = m_options.apply_sign_on_replace();
            if (do_sign && negative && PyNumber_Check(value)) {
                return PyNumber_Negative(value);
            } else {
                return increment_reference(value);
            }
        }
    }

    /// Return the appropriate value if infinity was detected
    PyObject* inf_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            inf_obj(input),
            negative,
            Selectors::NEG_INFINITY,
            Selectors::POS_INFINITY,
            "infinity is disallowed"
        );
    }

    /// Return the appropriate value if NaN was detected
    PyObject* nan_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            nan_obj(input),
            negative,
            Selectors::NEG_NAN,
            Selectors::POS_NAN,
            "NaN is disallowed"
        );
    }

    /// Return the appropriate value if an underflow was detected
    PyObject* underflow_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            underflow_obj(input),
            negative,
            Selectors::NEG_ZERO,
            Selectors::POS_ZERO,
            "Float that underflows to zero is disallowed"
        );
    }

    /// Return the appropriate value if an overflow was detected
    PyObject* overflow_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            overflow_obj(input),
            negative,
            Selectors::NEG_INFINITY,
            Selectors::POS_INFINITY,
            "Float or integer that overflows to infinity is disallowed"
        );
    }

    /// Return the appropriate value if a conversion failure occured
    PyObject* fail_action(PyObject* input, ActionType atype) const noexcept
    {
        PyObject* my_fail = fail_obj(input);
        if (my_fail == Selectors::RAISE) {
            return raise_appropriate_exception(input, atype);
        }
        return fail_action_impl(input, my_fail);
    }

    /// Return the appropriate value if a conversion failure occured and
    /// an error has already been set
    PyObject* fail_action(PyObject* input) const noexcept
    {
        PyObject* my_fail = fail_obj(input);
        if (my_fail == Selectors::RAISE) {
            return nullptr; // an error has already been set
        }
        return fail_action_impl(input, my_fail);
    }

    /// Return the appropriate value if a type error occured
    PyObject* type_error_action(PyObject* input, ActionType atype) const noexcept
    {
        PyObject* my_type_error = type_error_obj(input);
        if (my_type_error == Selectors::RAISE) {
            return raise_appropriate_exception(input, atype);
        }
        return fail_action_impl(input, my_type_error);
    }

    /// Implementation for non-raising fail action
    PyObject* fail_action_impl(PyObject* input, PyObject* actionable) const noexcept
    {
        PyErr_Clear();
        if (PyCallable_Check(actionable)) {
            return PyObject_CallFunctionObjArgs(actionable, input, nullptr);
        } else { // handles INPUT and a custom default value
            return increment_reference(actionable);
        }
    }

    /// Prepare and raise the appropriate exception given an action type
    PyObject*
    raise_appropriate_exception(PyObject* input, const ActionType atype) const noexcept
    {
        switch (atype) {
        case ActionType::ERROR_MAX_DIGITS:
            // Raise an exception due to a string longer than the max digits threshold
            PyErr_Format(
                PyExc_ValueError,
                "Exceeds the limit for integer string conversion with non-10 base: "
                "%.200R; use sys.set_int_max_str_digits() to increase the limit",
                input
            );
            break;

        case ActionType::ERROR_BAD_TYPE_INT:
            // Raise an exception due to passing an invalid type to convert to an integer
            PyErr_Format(
                PyExc_TypeError,
                "int() argument must be a string, a bytes-like object or a number, not "
                "'%s'",
                Py_TYPE(input)->tp_name
            );
            break;

        case ActionType::ERROR_BAD_TYPE_FLOAT:
            // Raise an exception due passing an invalid type to convert to a float
            PyErr_Format(
                PyExc_TypeError,
                "float() argument must be a string or a number, not '%s'",
                Py_TYPE(input)->tp_name
            );
            break;

        case ActionType::ERROR_INVALID_INT:
            // Raise an exception due to an invalid integer
            PyErr_Format(
                PyExc_ValueError,
                "invalid literal for int() with base %d: %.200R",
                m_options.get_base(),
                input
            );
            break;

        case ActionType::ERROR_INVALID_FLOAT:
            // Raise an exception due to an invalid float
            PyErr_Format(
                PyExc_ValueError, "could not convert string to float: %.200R", input
            );
            break;

        default:
            // ERROR_ILLEGAL_EXPLICIT_BASE
            // ERROR_INVALID_BASE
            // Raise an exception due to an invalid base for integer conversion
            PyErr_SetString(
                PyExc_TypeError, "int() can't convert non-string with explicit base"
            );
            break;
        }

        return nullptr;
    }
};
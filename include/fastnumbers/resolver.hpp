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
    /// Default construct
    Resolver()
        : Resolver(10)
    { }

    /// Construct with a base
    explicit Resolver(const int base) noexcept
        : m_inf(Selectors::ALLOWED)
        , m_nan(Selectors::ALLOWED)
        , m_tiny(Selectors::ALLOWED)
        , m_huge(Selectors::ALLOWED)
        , m_fail(Selectors::RAISE)
        , m_type_error(Selectors::RAISE)
        , m_base(base)
    { }

    /// Copy constructor makes sure to increment references
    Resolver(const Resolver& rhs) noexcept
        : m_inf(Selectors::incref(rhs.m_inf))
        , m_nan(Selectors::incref(rhs.m_nan))
        , m_tiny(Selectors::incref(rhs.m_tiny))
        , m_huge(Selectors::incref(rhs.m_huge))
        , m_fail(Selectors::incref(rhs.m_fail))
        , m_type_error(Selectors::incref(rhs.m_type_error))
        , m_base(rhs.m_base)
    { }

    /// Move constructor steals object, no need to re-increment
    Resolver(Resolver&& rhs) noexcept
        : m_inf(std::exchange(rhs.m_inf, nullptr))
        , m_nan(std::exchange(rhs.m_nan, nullptr))
        , m_tiny(std::exchange(rhs.m_tiny, nullptr))
        , m_huge(std::exchange(rhs.m_huge, nullptr))
        , m_fail(std::exchange(rhs.m_fail, nullptr))
        , m_type_error(std::exchange(rhs.m_type_error, nullptr))
        , m_base(std::exchange(rhs.m_base, 0))
    { }

    // Assignment not allowed
    Resolver& operator=(const Resolver&) = delete;

    /// Destruct
    ~Resolver() noexcept
    {
        Selectors::decref(m_inf);
        Selectors::decref(m_nan);
        Selectors::decref(m_tiny);
        Selectors::decref(m_huge);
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

    // Define how a tiny return value will be interpreted
    void set_tiny_action(PyObject* tiny_value) noexcept
    {
        m_tiny = Selectors::incref(tiny_value);
    }

    // Define how a huge return value will be interpreted
    void set_huge_action(PyObject* huge_value) noexcept
    {
        m_huge = Selectors::incref(huge_value);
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

                    // Return the appropriate value for when a tiny value is found
                    case ActionType::TINY_ACTION:
                        return tiny_action(input, false);

                    // Return the appropriate value for when negative tiny value is found
                    case ActionType::NEG_TINY_ACTION:
                        return tiny_action(input, true);

                    // Return the appropriate value for when a huge value is found
                    case ActionType::HUGE_ACTION:
                        return huge_action(input, false);

                    // Return the appropriate value for when negative huge value is found
                    case ActionType::NEG_HUGE_ACTION:
                        return huge_action(input, true);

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
    /// The desired return action for infinity
    PyObject* m_inf;

    /// The desired return action for NaN
    PyObject* m_nan;

    /// The desired return action for tiny return values
    PyObject* m_tiny;

    /// The desired return action for huge return values
    PyObject* m_huge;

    /// The desired return action for conversion failure
    PyObject* m_fail;

    /// The desired return action for invalid types
    PyObject* m_type_error;

    /// Desired integer base - used in error message generation
    int m_base;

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

    /// Return the appropriate action for a tiny return value
    PyObject* tiny_obj(PyObject* input) const noexcept
    {
        return m_tiny == Selectors::INPUT ? input : m_tiny;
    }

    /// Return the appropriate action for a huge return value
    PyObject* huge_obj(PyObject* input) const noexcept
    {
        return m_huge == Selectors::INPUT ? input : m_huge;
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
            return increment_reference(value);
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

    /// Return the appropriate value if a tiny value was detected
    PyObject* tiny_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            tiny_obj(input),
            negative,
            Selectors::NEG_ZERO,
            Selectors::POS_ZERO,
            "Float that oveflows to zero is disallowed"
        );
    }

    /// Return the appropriate value if a huge value was detected
    PyObject* huge_action(PyObject* input, const bool negative) const noexcept
    {
        return take_action(
            input,
            huge_obj(input),
            negative,
            Selectors::NEG_INFINITY,
            Selectors::POS_INFINITY,
            "Float that oveflows to infinity is disallowed"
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
                m_base,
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
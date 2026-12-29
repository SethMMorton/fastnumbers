#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

#include <Python.h>

/// \brief Stores the canonical Python objects used as fastnumbers selectors.
/// \details Initialize during module startup before using the selector objects.
/// The public selector sentinels are also added to the module namespace.
struct Selectors {
    /// Python represenation of positive infinity
    inline static PyObject* POS_INFINITY = nullptr;

    /// Python represenation of negative infinity
    inline static PyObject* NEG_INFINITY = nullptr;

    /// Python represenation of positive NaN
    inline static PyObject* POS_NAN = nullptr;

    /// Python represenation of negative NaN
    inline static PyObject* NEG_NAN = nullptr;

    /// Python represenation of positive zero
    inline static PyObject* POS_ZERO = nullptr;

    /// Python represenation of negative negative
    inline static PyObject* NEG_ZERO = nullptr;

    /// Selector for allowed things
    inline static PyObject* ALLOWED = nullptr;

    /// Selector for disallowed things
    inline static PyObject* DISALLOWED = nullptr;

    /// Selector to use original input
    inline static PyObject* INPUT = nullptr;

    /// Selector to raise exceptions
    inline static PyObject* RAISE = nullptr;

    /// Selector to only allow strings
    inline static PyObject* STRING_ONLY = nullptr;

    /// Selector to only allow numbers
    inline static PyObject* NUMBER_ONLY = nullptr;

    /// \brief Create the selector objects and publish the public sentinels.
    /// \param module Module that receives the public selector sentinels.
    /// \return \c true on success; \c false if creation or publication fails.
    static bool initialize(PyObject* module) noexcept
    {
        auto selectors = all();
        constexpr double inf = std::numeric_limits<double>::infinity();
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();
        const std::array<double, 6> values { inf, -inf, nan, std::copysign(nan, -1.0),
                                             0.0, -0.0 };
        for (std::size_t i = 0; i < values.size(); ++i) {
            selectors[i] = PyFloat_FromDouble(values[i]);
            if (selectors[i] == nullptr) {
                decref_all(selectors);
                return false;
            }
        }
        for (std::size_t i = 6; i < selectors.size(); ++i) {
            selectors[i] = PyObject_New(PyObject, &PyBaseObject_Type);
            if (selectors[i] == nullptr) {
                decref_all(selectors);
                return false;
            }
        }

        if (!add_to_module(module, selectors)) {
            decref_all(selectors);
            return false;
        }

        POS_INFINITY = selectors[0];
        NEG_INFINITY = selectors[1];
        POS_NAN = selectors[2];
        NEG_NAN = selectors[3];
        POS_ZERO = selectors[4];
        NEG_ZERO = selectors[5];
        ALLOWED = selectors[6];
        DISALLOWED = selectors[7];
        INPUT = selectors[8];
        RAISE = selectors[9];
        STRING_ONLY = selectors[10];
        NUMBER_ONLY = selectors[11];
        return true;
    }

    /// \brief Check whether an object is one of the canonical selectors.
    /// \param obj Python object to check.
    /// \return \c true if \p obj is a selector; otherwise \c false.
    static bool is_selector(PyObject* obj) noexcept
    {
        for (const auto* selector : all()) {
            if (obj == selector) {
                return true;
            }
        }
        return false;
    }

    /// Increment a Python object's reference count if the object is not a selector
    static PyObject* incref(PyObject* obj) noexcept
    {
        return Selectors::is_selector(obj) ? obj : Py_XNewRef(obj);
    }

    /// Decrement a Python object's reference count if the object is not a selector
    static PyObject* decref(PyObject* obj) noexcept
    {
        if (!Selectors::is_selector(obj)) {
            Py_XDECREF(obj);
        }
        return obj;
    }

private:
    /// Return the selector objects in their canonical storage order.
    static std::array<PyObject*, 12> all() noexcept
    {
        return {
            POS_INFINITY, NEG_INFINITY, POS_NAN, NEG_NAN, POS_ZERO,    NEG_ZERO,
            ALLOWED,      DISALLOWED,   INPUT,   RAISE,   STRING_ONLY, NUMBER_ONLY
        };
    }

    /// \brief Add the public selector objects to a module without stealing references.
    /// \param module Module to receive the selector objects.
    /// \param selectors Selector objects in the order returned by all().
    /// \return \c true on success; \c false if adding an object fails.
    static bool
    add_to_module(PyObject* module, const std::array<PyObject*, 12>& selectors) noexcept
    {
        constexpr std::array<const char*, 6> names { "ALLOWED",     "DISALLOWED",
                                                     "INPUT",       "RAISE",
                                                     "STRING_ONLY", "NUMBER_ONLY" };
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (PyModule_AddObjectRef(module, names[i], selectors[i + 6]) < 0) {
                return false;
            }
        }
        return true;
    }

    /// Decrement each non-null reference in a selector array.
    static void decref_all(const std::array<PyObject*, 12>& selectors) noexcept
    {
        for (auto* selector : selectors) {
            Py_XDECREF(selector);
        }
    }
};

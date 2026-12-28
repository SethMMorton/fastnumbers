#pragma once

#include <limits>

#include <Python.h>

#include "fastnumbers/selectors.hpp"

/// The conversion the user has requested
enum class UserType {
    REAL, ///< Convert to/check a real
    FLOAT, ///< Convert to/check a float
    INT, ///< Convert to/check an int
    INTLIKE, ///< Check int-like
    FORCEINT, ///< Force conversion to int
};

/**
 * \class UserOptions
 * \brief Container for options the user specifies that affect evaluation
 */
class UserOptions final {
public:
    UserOptions() noexcept
        : m_base(10)
        , m_default_base(true)
        , m_underscore_allowed(false)
        , m_coerce(false)
        , m_denoise(false)
        , m_apply_sign_to_default(false)
        , m_nan_allowed_str(false)
        , m_nan_allowed_num(false)
        , m_inf_allowed_str(false)
        , m_inf_allowed_num(false)
        , m_unicode_allowed(true)
        , m_replicate_builtin_behavior(false)
    { }
    UserOptions(const UserOptions&) = default;
    UserOptions(UserOptions&&) = default;
    UserOptions& operator=(const UserOptions&) = default;
    ~UserOptions() = default;

    /// Tell the analyzer the base to use when parsing ints
    void set_base(const int base) noexcept
    {
        m_default_base = base == std::numeric_limits<int>::min();
        m_base = m_default_base ? 10 : base;
    }

    /// Get the stored base
    int get_base() const noexcept { return m_base; }

    /// Was the default base given?
    bool is_default_base() const noexcept { return m_default_base; }

    /// Define whether or not underscores are allowed
    void set_underscores_allowed(const bool val) noexcept { m_underscore_allowed = val; }

    /// Are underscores allowed?
    bool allow_underscores() const noexcept { return m_underscore_allowed; }

    /// Tell the analyzer whether or not to coerce to int for REAL
    void set_coerce(const bool coerce) noexcept { m_coerce = coerce; }

    /// Indicate if we are allowing coersion of floats to ints
    bool allow_coerce() const noexcept { return m_coerce; }

    /// Tell the analyzer whether or not to denoise float to int
    void set_denoise(const bool denoise) noexcept { m_denoise = denoise; }

    /// Indicate if we are allowing denoise for float to int
    bool do_denoise() const noexcept { return m_denoise; }

    /// Set whether the input sign is applied to default replacement values
    void set_apply_sign_to_default(const bool apply_sign_to_default) noexcept
    {
        m_apply_sign_to_default = apply_sign_to_default;
    }

    /// Indicate if the input sign should be applied to default replacement values
    bool apply_sign_to_default() const noexcept { return m_apply_sign_to_default; }

    /// Tell the analyzer if NaN is allowed when type checking
    void set_nan_allowed(const bool nan_allowed) noexcept
    {
        m_nan_allowed_num = m_nan_allowed_str = nan_allowed;
    }

    /// Tell the analyzer if NaN is allowed when type checking
    void set_nan_allowed(const PyObject* selector) noexcept
    {
        set_nan_allowed_num(
            selector == Selectors::ALLOWED || selector == Selectors::NUMBER_ONLY
        );
        set_nan_allowed_str(
            selector == Selectors::ALLOWED || selector == Selectors::STRING_ONLY
        );
    }

    /// Tell the analyzer if NaN is allowed for strings when type checking
    void set_nan_allowed_str(const bool nan_allowed) noexcept
    {
        m_nan_allowed_str = nan_allowed;
    }

    /// Tell the analyzer if NaN is allowed for numbers when type checking
    void set_nan_allowed_num(const bool nan_allowed) noexcept
    {
        m_nan_allowed_num = nan_allowed;
    }

    /// Indicate if "NaN" is a valid input string
    bool allow_nan_str() const noexcept { return m_nan_allowed_str; }

    /// Indicate if "NaN" is a valid input number
    bool allow_nan_num() const noexcept { return m_nan_allowed_num; }

    /// Tell the analyzer if infinity is allowed when type checking
    void set_inf_allowed(const bool inf_allowed) noexcept
    {
        m_inf_allowed_num = m_inf_allowed_str = inf_allowed;
    }

    /// Tell the analyzer if infinity is allowed when type checking
    void set_inf_allowed(const PyObject* selector) noexcept
    {
        set_inf_allowed_num(
            selector == Selectors::ALLOWED || selector == Selectors::NUMBER_ONLY
        );
        set_inf_allowed_str(
            selector == Selectors::ALLOWED || selector == Selectors::STRING_ONLY
        );
    }

    /// Tell the analyzer if infinity is allowed for strings when type checking
    void set_inf_allowed_str(const bool inf_allowed) noexcept
    {
        m_inf_allowed_str = inf_allowed;
    }

    /// Tell the analyzer if infinity is allowed for numbers when type checking
    void set_inf_allowed_num(const bool inf_allowed) noexcept
    {
        m_inf_allowed_num = inf_allowed;
    }

    /// Indicate if "inf" is a valid input string
    bool allow_inf_str() const noexcept { return m_inf_allowed_str; }

    /// Indicate if "inf" is a valid input number
    bool allow_inf_num() const noexcept { return m_inf_allowed_num; }

    /// Tell the analyzer if unicode characters are allowed as input
    void set_unicode_allowed(const bool unicode_allowed) noexcept
    {
        m_unicode_allowed = unicode_allowed;
    }

    /// Indicate if we allow non-ASCII unicode characters as input
    bool allow_unicode() const noexcept { return m_unicode_allowed; }

    /// Tell the analyzer if we replicate builtin behavior for corner cases
    void set_replicate_builtin_behavior(const bool extend) noexcept
    {
        m_replicate_builtin_behavior = extend;
    }

    /// Indicate if we replicate builtin behavior for corner cases
    bool replicate_builtin_behavior() const noexcept
    {
        return m_replicate_builtin_behavior;
    }

private:
    /// The desired base of integers when parsing
    int m_base;

    /// If the user-given base is the default base
    bool m_default_base;

    /// Whether or not underscores are allowed when parsing
    bool m_underscore_allowed;

    /// Whether or not floats should be coerced to integers if user wants REAL
    bool m_coerce;

    /// When converting float to integer, remove digits that could be incorrect
    /// due to floating-point representations
    bool m_denoise;

    /// Whether to apply the input sign to default replacement values
    bool m_apply_sign_to_default;

    /// Whether or not an NaN is allowed for strings
    bool m_nan_allowed_str;

    /// Whether or not an NaN is allowed for numbers
    bool m_nan_allowed_num;

    /// Whether or not an infinity is allowed for strings
    bool m_inf_allowed_str;

    /// Whether or not an infinity is allowed for numbers
    bool m_inf_allowed_num;

    /// Whether or not a unicode character is allowed
    bool m_unicode_allowed;

    /// Whether or not to replicate builtin behavior for corner cases
    bool m_replicate_builtin_behavior;
};
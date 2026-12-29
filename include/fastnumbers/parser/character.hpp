#pragma once

#include <cmath>
#include <cstring>
#include <vector>

#include <Python.h>

#include "fastnumbers/buffer.hpp"
#include "fastnumbers/c_str_parsing.hpp"
#include "fastnumbers/parser/base.hpp"
#include "fastnumbers/payload.hpp"
#include "fastnumbers/user_options.hpp"

/**
 * \class CharacterParser
 * \brief Parses an ASCII character array for numeric properties
 */
class CharacterParser final : public Parser {

public:
    /// Construct with a single unicode character and sign
    CharacterParser(
        const char* str,
        const std::size_t len,
        const UserOptions& options,
        const bool explict_base_allowed = true
    ) noexcept;
    CharacterParser(
        const char*, const std::size_t, const UserOptions&&, const bool = true
    ) = delete;

    // No default constructor
    CharacterParser() = delete;

    // Move construction is supported, but copying and assignment are not
    CharacterParser(const CharacterParser&) = delete;
    CharacterParser(CharacterParser&&) = default;
    CharacterParser& operator=(const CharacterParser&) = delete;
    CharacterParser& operator=(CharacterParser&&) = delete;
    ~CharacterParser() = default;

    /// Convert the stored object to a python int
    RawPayload<PyObject*> as_pyint() const noexcept(false) override;

    /**
     * \brief Convert the stored object to a python float but possibly
     *        coerce to an integer
     * \param force_int Force the output to integer (takes precidence)
     * \param coerce Return as integer if the float is int-like
     */
    RawPayload<PyObject*> as_pyfloat(
        const bool force_int = false, const bool coerce = false
    ) const noexcept(false) override;

    /// Check the type of the number.
    NumberFlags get_number_type() const noexcept override;

    /// Check if the number is INF
    bool peek_inf() const noexcept override
    {
        return quick_detect_infinity(m_start, m_str_len);
    }

    /// Check if the number is NaN
    bool peek_nan() const noexcept override
    {
        return quick_detect_nan(m_start, m_str_len);
    }

    /// Check if the should be parsed as an integer
    bool peek_try_as_int() const noexcept override
    {
        // Attempt to simply see if all the characters are digits.
        // If so it is an integer.
        const char* str = m_start;
        consume_digits(str, m_str_len, has_valid_underscores());
        return str != m_start && str == (m_start + m_str_len);
    }

    /**
     * \brief Convert the contained value into a number C++
     *
     * This template specialization is for integral types.
     */
    template <typename T, typename std::enable_if_t<std::is_integral_v<T>, bool> = true>
    RawPayload<T> as_number() const noexcept(false)
    {
        bool error;
        bool overflow;
        int base = options().get_base();
        T result = parse_int<T>(signed_start(), end(), base, error, overflow);

        // If an error occured because of underscores or a base prefix
        // or leading zeros, remove them and re-parse.
        const bool underscore_error = error && has_valid_underscores();
        const bool is_based = has_base_prefix(m_start, m_str_len);
        const bool leading_zeros = has_leading_zeros(m_start, m_str_len);
        if (underscore_error || base == 0 || is_based || leading_zeros) {
            Buffer buffer(signed_start(), signed_len());
            if (underscore_error) {
                buffer.remove_valid_underscores(base != 10);
            }
            if (base == 0) {
                base = detect_base(buffer.start(), buffer.end());
            }
            // A "0b"/"0o"/"0x" prefix is only valid for a non-decimal base; at base
            // 10 it is invalid input, so leave it in place to let the re-parse reject
            // it (otherwise e.g. "0b1_0" would be silently miscomputed as 10).
            if (base != 10) {
                buffer.remove_base_prefix();
            }
            buffer.remove_leading_zeros();
            result = parse_int<T>(buffer.start(), buffer.end(), base, error, overflow);
        }

        // If there is still an error then it is real
        // We also will short-circuit overflows here
        if (error) {
            return ErrorType::BAD_VALUE;
        } else if (overflow) {
            return ErrorType::INT_OVERFLOW;
        }

        // If here, we can just return the result
        return static_cast<T>(result);
    }

    /**
     * \brief Convert the contained value into a number C++
     *
     * This template specialization is for floating point types.
     */
    template <
        typename T,
        typename std::enable_if_t<std::is_floating_point_v<T>, bool> = true>
    RawPayload<T> as_number() const noexcept(false)
    {
        bool error;
        bool overflow;
        T result = parse_float<T>(signed_start(), end(), error, overflow);

        // If an error occured because of underscores, remove them and re-parse.
        if (error && has_valid_underscores()) {
            Buffer buffer(signed_start(), signed_len());
            buffer.remove_valid_underscores();
            result = parse_float<T>(buffer.start(), buffer.end(), error, overflow);
        }

        // If there is an overflow then report the type of overflow.
        if (overflow) {
            bool negative = std::signbit(result);
            if (std::isinf(result)) {
                return negative ? ErrorType::NEG_OVERFLOW : ErrorType::POS_OVERFLOW;
            } else {
                return negative ? ErrorType::NEG_UNDERFLOW : ErrorType::POS_UNDERFLOW;
            }
        }

        // If there is still an error then it is real
        if (error) {
            return ErrorType::BAD_VALUE;
        }

        // Return with the sign
        return static_cast<T>(result);
    }

    /**
     * \brief Convert the contained value into a number C++
     *
     * You will need to check for conversion errors and overflows.
     */
    template <typename T>
    void as_number(RawPayload<T>& value) const noexcept(false)
    {
        value = as_number<T>();
    }

private:
    /// The potential start of the character array
    const char* m_start;

    /// The original end of the character array
    const char* m_end_orig;

    /// The potential length of the character array
    std::size_t m_str_len;

private:
    /// Check if the character array contains valid underscores
    bool has_valid_underscores() const noexcept
    {
        return options().allow_underscores() && m_str_len > 0
            && std::memchr(m_start, '_', m_str_len);
    }

    /// Check if the character array contains invalid underscores
    bool has_invalid_underscores() const noexcept
    {
        return !options().allow_underscores() && m_str_len > 0
            && std::memchr(m_start, '_', m_str_len);
    }

    /// The end of the stored character array
    const char* end() const noexcept { return m_start + m_str_len; }

    /// Return the start of the character array when accounting for '-'
    const char* signed_start() const noexcept
    {
        return m_start - static_cast<int>(is_negative());
    }

    /// Return the length of the character array when accounting for '-'
    std::size_t signed_len() const noexcept
    {
        return m_str_len + static_cast<int>(is_negative());
    }

    /// Convert the string containing a float to an int.
    RawPayload<PyObject*> noiseless_float_as_int() const
    {
        StringChecker checker(m_start, end(), options().get_base());
        if (checker.is_intlike_float()) {
            return Parser::float_as_int_without_noise(checker, is_negative());
        } else if (checker.is_invalid() && has_valid_underscores()) {
            Buffer buffer(m_start, m_str_len);
            buffer.remove_valid_underscores(options().get_base() != 10);
            StringChecker checker_(buffer.start(), buffer.end(), options().get_base());
            if (checker_.is_intlike_float()) {
                return Parser::float_as_int_without_noise(checker_, is_negative());
            }
        }
        return ErrorType::BAD_VALUE;
    }

    /// Add FromStr to the return NumberFlags
    static constexpr NumberFlags flag_wrap(const NumberFlags val) noexcept
    {
        return NumberType::FromStr | val;
    }
};

#pragma once

/*
 * cloakstr - Single-header C++17/20/23 compile-time string obfuscation
 *
 * IMPORTANT: This library provides lightweight string obfuscation to deter
 * casual static analysis (e.g. `strings` or hex-editor inspection). It is NOT
 * a cryptographic library and must NOT be used to protect passwords, API keys,
 * or sensitive credentials.
 */

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

#if defined(_MSC_VER)
#  define CLOAKSTR_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#  define CLOAKSTR_INLINE __attribute__((always_inline)) inline
#else
#  define CLOAKSTR_INLINE inline
#endif

namespace cloakstr {

enum class State : std::uint8_t {
    Encrypted = 0,
    Decrypted = 1,
    Cleared   = 2
};

namespace detail {

template <typename T>
using strip_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

constexpr std::uint64_t fnv1a_64(const char* str, std::uint64_t basis = 14695981039346656037ULL) noexcept {
    std::uint64_t hash = basis;
    for (std::size_t i = 0; str[i] != '\0'; ++i) {
        hash ^= static_cast<std::uint8_t>(str[i]);
        hash *= 1099511628211ULL;
    }
    return hash;
}

constexpr std::uint64_t splitmix64(std::uint64_t& state) noexcept {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

constexpr std::uint64_t derive_seed(const char* file,
                                    std::uint64_t line,
                                    std::uint64_t counter,
                                    const char* time_str,
                                    const char* date_str) noexcept {
    std::uint64_t h = fnv1a_64(file);
    h = fnv1a_64(time_str, h);
    h = fnv1a_64(date_str, h);
    h ^= line * 0x9E3779B97F4A7C15ULL;
    h ^= counter * 0xBF58476D1CE4E5B9ULL;
    return splitmix64(h);
}

template <std::size_t N, std::uint64_t Seed, typename CharT>
struct EncryptedLiteral {
    CharT data[N]{};

    CLOAKSTR_INLINE constexpr explicit EncryptedLiteral(const CharT* src) noexcept {
        std::uint64_t rng = Seed;
        for (std::size_t i = 0; i < N; ++i) {
            const std::uint64_t k = splitmix64(rng);
            const auto mask = static_cast<CharT>(
                static_cast<std::uint8_t>(k ^ (k >> 24) ^ (i * 0x5Du)));
            data[i] = static_cast<CharT>(src[i] ^ mask);
        }
    }
};

} // namespace detail

template <std::size_t N, std::uint64_t Seed, typename CharT>
class ObfuscatedString {
    static_assert(N > 0, "cloakstr: string size must be greater than 0");

public:
    using value_type = CharT;

    CLOAKSTR_INLINE explicit ObfuscatedString(
        const detail::EncryptedLiteral<N, Seed, CharT>& literal) noexcept
        : _state(State::Encrypted) {
        for (std::size_t i = 0; i < N; ++i) {
            _buffer[i] = literal.data[i];
        }
    }

    ObfuscatedString(const ObfuscatedString& other) noexcept
        : _state(other._state) {
        for (std::size_t i = 0; i < N; ++i) {
            _buffer[i] = other._buffer[i];
        }
    }

    ObfuscatedString& operator=(const ObfuscatedString& other) noexcept {
        if (this != &other) {
            clear();
            _state = other._state;
            for (std::size_t i = 0; i < N; ++i) {
                _buffer[i] = other._buffer[i];
            }
        }
        return *this;
    }

    ObfuscatedString(ObfuscatedString&& other) noexcept
        : _state(other._state) {
        for (std::size_t i = 0; i < N; ++i) {
            _buffer[i] = other._buffer[i];
        }
        other.clear();
    }

    ObfuscatedString& operator=(ObfuscatedString&& other) noexcept {
        if (this != &other) {
            clear();
            _state = other._state;
            for (std::size_t i = 0; i < N; ++i) {
                _buffer[i] = other._buffer[i];
            }
            other.clear();
        }
        return *this;
    }

    ~ObfuscatedString() noexcept {
        clear();
    }

    CLOAKSTR_INLINE CharT* decrypt() noexcept {
        if (_state == State::Encrypted) {
            apply_keystream();
            _state = State::Decrypted;
        }
        return _buffer;
    }

    CLOAKSTR_INLINE CharT* encrypt() noexcept {
        if (_state == State::Decrypted) {
            apply_keystream();
            _state = State::Encrypted;
        }
        return _buffer;
    }

    CLOAKSTR_INLINE void clear() noexcept {
        volatile CharT* p = _buffer;
        for (std::size_t i = 0; i < N; ++i) {
            p[i] = CharT(0);
        }
        _state = State::Cleared;
    }

    CLOAKSTR_INLINE CharT* get() noexcept {
        return decrypt();
    }

    CLOAKSTR_INLINE const CharT* c_str() noexcept {
        return decrypt();
    }

    CLOAKSTR_INLINE std::basic_string_view<CharT> view() noexcept {
        if (_state == State::Cleared) {
            return {};
        }
        return std::basic_string_view<CharT>(decrypt(), N - 1);
    }

    CLOAKSTR_INLINE operator CharT*() noexcept {
        return decrypt();
    }

    [[nodiscard]] CLOAKSTR_INLINE State state() const noexcept {
        return _state;
    }

    [[nodiscard]] CLOAKSTR_INLINE bool is_encrypted() const noexcept {
        return _state == State::Encrypted;
    }

    [[nodiscard]] CLOAKSTR_INLINE bool is_decrypted() const noexcept {
        return _state == State::Decrypted;
    }

    [[nodiscard]] CLOAKSTR_INLINE bool is_cleared() const noexcept {
        return _state == State::Cleared;
    }

    [[nodiscard]] CLOAKSTR_INLINE constexpr std::size_t size() const noexcept {
        return N;
    }

    [[nodiscard]] CLOAKSTR_INLINE constexpr std::size_t length() const noexcept {
        return N - 1;
    }

private:
    CLOAKSTR_INLINE void apply_keystream() noexcept {
        std::uint64_t rng = Seed;
        for (std::size_t i = 0; i < N; ++i) {
            const std::uint64_t k = detail::splitmix64(rng);
            const auto mask = static_cast<CharT>(
                static_cast<std::uint8_t>(k ^ (k >> 24) ^ (i * 0x5Du)));
            _buffer[i] = static_cast<CharT>(_buffer[i] ^ mask);
        }
    }

    CharT _buffer[N]{};
    State _state{State::Encrypted};
};

} // namespace cloakstr

#define CLOAKSTR_KEY(str, line, counter)                                           \
    ([]() noexcept {                                                               \
        static_assert(                                                             \
            std::is_array_v<std::remove_reference_t<decltype(str)>>,               \
            "CLOAKSTR requires a string literal or fixed-size character array");   \
        using CharT = cloakstr::detail::strip_cvref_t<decltype(str[0])>;           \
        constexpr std::size_t N = sizeof(str) / sizeof(str[0]);                    \
        constexpr std::uint64_t Seed = cloakstr::detail::derive_seed(              \
            __FILE__,                                                              \
            static_cast<std::uint64_t>(line),                                      \
            static_cast<std::uint64_t>(counter),                                   \
            __TIME__,                                                              \
            __DATE__);                                                             \
        constexpr cloakstr::detail::EncryptedLiteral<N, Seed, CharT> literal(    \
            static_cast<const CharT*>(str));                                       \
        return cloakstr::ObfuscatedString<N, Seed, CharT>(literal);                \
    }())

#define CLOAKSTR(str) CLOAKSTR_KEY(str, __LINE__, __COUNTER__)

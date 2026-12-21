#include "cloakstr.hpp"

#include <cassert>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

namespace {

void test_empty_string() {
    auto s = CLOAKSTR("");
    assert(s.is_encrypted());
    assert(s.size() == 1);
    assert(s.length() == 0);

    assert(std::strcmp(s.get(), "") == 0);
    assert(s.is_decrypted());
    assert(s.view().empty());

    s.encrypt();
    assert(s.is_encrypted());

    s.clear();
    assert(s.is_cleared());
    assert(std::strcmp(s.get(), "") == 0);
}

void test_short_and_long_strings() {
    auto short_s = CLOAKSTR("a");
    assert(short_s.length() == 1);
    assert(std::strcmp(short_s.get(), "a") == 0);

    auto long_s = CLOAKSTR(
        "This is a much longer string used to verify that O(N) compile-time "
        "XOR obfuscation and runtime deobfuscation work reliably without hitting "
        "constexpr evaluation step limits, even when exceeding 256 characters "
        "in length across multiple lines of C++ source code.");
    assert(long_s.length() > 200);
    assert(long_s.view().find("constexpr evaluation step limits") != std::string_view::npos);
    assert(long_s.is_decrypted());
}

void test_unicode_strings() {
    auto ws = CLOAKSTR(L"Unicode: \u00E9\u00E0\u00FC\u03A9");
    assert(ws.is_encrypted());
    assert(std::wcscmp(ws.get(), L"Unicode: \u00E9\u00E0\u00FC\u03A9") == 0);
    assert(ws.is_decrypted());

    auto u16 = CLOAKSTR(u"UTF-16 \u00E9");
    assert(u16.view() == u"UTF-16 \u00E9");

    auto u32 = CLOAKSTR(U"UTF-32 \U0001F680");
    assert(u32.view() == U"UTF-32 \U0001F680");

#if defined(__cpp_char8_t) && __cpp_char8_t >= 201811L
    auto u8 = CLOAKSTR(u8"UTF-8 \u00E9");
    assert(u8.view() == u8"UTF-8 \u00E9");
#endif
}

void test_state_and_clear() {
    auto s = CLOAKSTR("sensitive-token");
    assert(s.state() == cloakstr::State::Encrypted);
    assert(s.is_encrypted());
    assert(!s.is_decrypted());
    assert(!s.is_cleared());

    // Idempotent encrypt while already encrypted
    s.encrypt();
    assert(s.is_encrypted());

    // Decrypt
    assert(std::strcmp(s.decrypt(), "sensitive-token") == 0);
    assert(s.is_decrypted());

    // Idempotent decrypt while already decrypted
    assert(std::strcmp(s.decrypt(), "sensitive-token") == 0);
    assert(s.is_decrypted());

    // Re-encrypt
    s.encrypt();
    assert(s.is_encrypted());

    // Clear
    s.clear();
    assert(s.is_cleared());
    assert(!s.is_encrypted());
    assert(!s.is_decrypted());

    // Calling encrypt() or decrypt() after clear() must NOT resurrect data
    s.encrypt();
    assert(s.is_cleared());
    assert(s.view().empty());
    assert(s.c_str()[0] == '\0');
}

void test_copy_and_move() {
    auto original = CLOAKSTR("copy-and-move-test");
    auto copy_enc = original;
    assert(copy_enc.is_encrypted());
    assert(std::strcmp(copy_enc.get(), "copy-and-move-test") == 0);
    assert(original.is_encrypted());

    auto moved = std::move(copy_enc);
    assert(copy_enc.is_cleared());
    assert(moved.is_decrypted());
    assert(std::strcmp(moved.get(), "copy-and-move-test") == 0);

    auto target = original;
    target.decrypt();
    target = original;
    assert(target.is_encrypted());
    assert(std::strcmp(target.get(), "copy-and-move-test") == 0);
}

void test_unique_seeds_and_manual_key() {
    auto a = CLOAKSTR("identical");
    auto b = CLOAKSTR("identical");
    assert(std::strcmp(a.get(), "identical") == 0);
    assert(std::strcmp(b.get(), "identical") == 0);

    auto manual = CLOAKSTR_KEY("manual-seed", 42, 7);
    assert(std::strcmp(manual.get(), "manual-seed") == 0);
}

} // namespace

int main() {
    test_empty_string();
    test_short_and_long_strings();
    test_unicode_strings();
    test_state_and_clear();
    test_copy_and_move();
    test_unique_seeds_and_manual_key();
    return 0;
}

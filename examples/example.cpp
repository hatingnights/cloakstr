#include "cloakstr.hpp"

#include <cstdio>
#include <cstring>

int main() {
    {
        auto greeting = CLOAKSTR("Hello from cloakstr!");
        std::printf("%s\n", greeting.c_str());
    } // greeting is automatically wiped here

    {
        auto endpoint = CLOAKSTR("https://api.example.com/v1/status");
        std::printf("Endpoint: %s\n", static_cast<const char*>(endpoint));
        endpoint.encrypt(); // re-obfuscate after use
    }

    {
        auto wide = CLOAKSTR(L"Wide string: \u00E9\u00E0\u00FC");
        std::wprintf(L"%ls\n", wide.c_str());
    }

    {
        auto manual = CLOAKSTR_KEY("custom-seed-example", 100, 1);
        std::printf("%s\n", manual.c_str());
        manual.clear(); // explicit wipe
    }

    return 0;
}

#ifdef _WIN32
#include <windows.h>
#endif

#include "App.h"

#include <exception>
#include <iostream>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        App app;
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "[Помилка] " << ex.what() << '\n';
        std::cerr << "Переконайтеся, що архів повністю розпаковано (разом із папками shaders, textures, models).\n";
        std::cerr << "Натисніть Enter для виходу...\n";
        std::cin.get();
        return 1;
    }
}

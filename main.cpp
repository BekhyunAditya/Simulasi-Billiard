#include "GameApp.h"
#include <exception>
#include <iostream>

int main() {
    try {
        GameApp app;
        app.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

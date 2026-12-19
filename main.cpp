#include "src/console.hpp"
#include <filesystem>
#include <iostream>

int main() {
    try {
        const std::string path = "data/store.txt";
        Store store = Store::load(std::filesystem::exists(path) ? path : "data/catalog.txt");
        Console app(store, path);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Paperlane could not start. " << error.what() << '\n';
        return 1;
    }
}

#include "src/console.hpp"
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <sys/file.h>
#include <unistd.h>

// Keep two running copies from overwriting each other's local sales.
class StoreLock {
    int fd = -1;

  public:
    explicit StoreLock(bool demo) {
        if (demo) {
            return;
        }
        fd = open("data/store.lock", O_CREAT | O_RDWR, 0600);
        if (fd < 0) {
            throw std::runtime_error("Open the Paperlane folder and check that data/ is writable.");
        }
        if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
            close(fd);
            throw std::runtime_error(
                "Cannot lock this store. Close the other session or use make demo.");
        }
    }
    StoreLock(const StoreLock&) = delete;
    StoreLock& operator=(const StoreLock&) = delete;
    ~StoreLock() {
        if (fd >= 0) {
            close(fd);
        }
    }
};

int main(int argc, char** argv) {
    bool demo = argc == 2 && std::string(argv[1]) == "--demo";
    if (argc != 1 && !demo) {
        std::cerr << "Usage: ./paperlane [--demo]\n";
        return 1;
    }
    try {
        StoreLock lock(demo);
        const std::string path = demo ? "" : "data/store.txt";
        Store store =
            Store::load(!demo && std::filesystem::exists(path) ? path : "data/catalog.txt");
        Console app(store, path);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Paperlane could not start. " << error.what() << '\n';
        return 1;
    }
}

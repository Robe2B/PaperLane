#pragma once
#include "store.hpp"

class Console {
  public:
    Console(Store& store, const std::string& path) : store(store), path(path) {}
    void run();

  private:
    Store& store;
    std::string path;
    void catalog();
    void editProduct();
    void cart();
    void kitBuilder();
    void orders();
    void recommendations();
    void reports();
    void activity();
    void commit(Store& changed);
};

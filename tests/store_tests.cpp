#include "store.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>

template <class Action> void rejects(Action action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::logic_error("Expected a validation error.");
}

int main() {
    Store store = Store::load("data/catalog.txt");
    assert(store.size() == 100 && store.search("").size() == 100);
    assert(store.search("NOTEBOOKS").size() == 10);
    for (int id = 101; id <= 200; ++id) {
        assert(store.find(id).id == id);
    }
    rejects([&] { store.add("", "Pens", 5, 1); });
    rejects([&] { store.add("Ink", "Pens", -1, 1); });
    int id = store.add("Test Item", "Pens", 10, 5);
    store.update(id, "New Item", "Paper", 12, 6);
    assert(store.search("new item").front().stock == 6);
    store.connect(id, 101);
    store.connect(id, 111);
    auto neighbors = store.related(id);
    assert(neighbors.size() >= 3 && neighbors[0].second == 1);
    for (auto [other, distance] : neighbors) {
        assert(other != id && distance <= 2);
    }
    rejects([&] { store.connect(101, id); });
    rejects([&] { store.connect(id, id); });
    store.disconnect(id, 111);
    assert(store.related(id).front().first == 101);
    rejects([&] { store.disconnect(111, id); });
    store.setQuantity(id, 3);
    store.setQuantity(id, 0);
    store.update(id, "New Item", "Paper", 12, 1);
    rejects([&] { store.undo(); });
    store.setQuantity(id, 1);
    store.setQuantity(id, 0);
    store.remove(id);
    rejects([&] { store.undo(); });
    for (auto item : store.related(101)) {
        assert(item.first != id);
    }
    rejects([&] { store.find(id); });
    rejects([&] { store.checkout(); });
    rejects([&] { store.setQuantity(101, 5); });
    store.setQuantity(101, 2);
    rejects([&] { store.update(101, "A", "B", 5, 1); });
    rejects([&] { store.remove(101); });
    store.setQuantity(111, 3);
    store.setQuantity(111, 0);
    store.undo();
    assert(store.cartTotal() == 1170);
    store.save("snapshot");
    store = Store::load("snapshot");
    assert(store.items().size() == 2);
    store.checkout();
    rejects([&] { store.undo(); });
    assert(store.receipts().front().total() == 1170);
    assert(store.find(101).stock == 2 && store.bestsellers(1).front().id == 111);
    store.update(101, "Different", "Changed", 999, 2);
    store.remove(111);
    store.save("snapshot");
    auto reload = Store::load("snapshot");
    assert(reload.receipts()[0].total() == 1170 &&
           reload.receipts()[0].lines[0].name == "Dot Grid Journal");
    assert(reload.find(101).sold == 2 && reload.bestsellers(5).size() == 1);
    assert(reload.add("Card", "Paper", 10, 2) == 202);
    for (int i = 0; i < 40; ++i) {
        reload.setQuantity(101, i % 2 + 1);
    }
    assert(reload.activity().size() == 30);
    std::ofstream("bad") << "PAPERLANE1 201\nPRODUCTS 100\n";
    rejects([] { Store::load("bad"); });
    rejects([&] { store.save("missing/path"); });
    std::cout << "Catalog, 100 lookups, graph, cart, receipts, heap and file checks passed.\n";
}

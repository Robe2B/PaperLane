#include "store.hpp"
#include <array>
#include <cassert>
#include <climits>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

template <class Action> void rejects(Action action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::logic_error("Expected a validation error.");
}

static void checkKits() {
    Store store = Store::load("data/catalog.txt");
    rejects([&] { store.buildKit(101, 449); });
    rejects([&] { store.buildKit(9999, 700); });
    const auto neighbors = store.related(101);
    assert(neighbors.size() == 7);
    // Verify the greedy choice against all 128 subsets at each budget.
    for (int budget = 450; budget <= 1100; ++budget) {
        int bestCost = 450;
        size_t bestCount = 1;
        for (unsigned mask = 0; mask < (1u << neighbors.size()); ++mask) {
            std::set<std::string> categories{"Notebooks"};
            int cost = 450;
            for (size_t i = 0; i < neighbors.size(); ++i) {
                if (!(mask & (1u << i))) {
                    continue;
                }
                const auto& p = store.find(neighbors[i].first);
                categories.insert(p.category);
                cost += p.price;
            }
            if (cost <= budget && (categories.size() > bestCount ||
                                   (categories.size() == bestCount && cost < bestCost))) {
                bestCost = cost;
                bestCount = categories.size();
            }
        }
        auto kit = store.buildKit(101, budget);
        assert(kit.total == bestCost && kit.items.size() == bestCount);
    }
    store.setQuantity(102, 2);
    store.useKit(101, 700);
    assert(store.cartTotal() == 660 && store.items().size() == 3 && store.items()[1].id == 111);
    store.undo();
    assert(store.cartTotal() == 500 && store.items().size() == 1);
    store.update(111, "Black Gel Pen", "Pens", 90, 0);
    assert(store.buildKit(101, 700).items[1].id == 112);
    store.update(101, "Journal", "Notebooks", 450, 0);
    rejects([&] { store.buildKit(101, 1000); });
    std::cout
        << "Kit choices matched exhaustive search at 651 budgets. Undo and stock checks passed.\n";
}

// Compare cart behavior with an independent table of expected quantities.
static void checkCartSequence() {
    Store store = Store::load("data/catalog.txt");
    std::mt19937 random(216);
    std::array<int, 100> quantities{};
    std::vector<decltype(quantities)> undo;
    for (int step = 0; step < 1000; ++step) {
        int index = random() % quantities.size();
        int id = 101 + index;
        int change = static_cast<int>(random() % 19) - 9;
        int expected = quantities[index] + change;
        if (step % 7 == 0 && !undo.empty()) {
            store.undo();
            quantities = undo.back();
            undo.pop_back();
        } else if (change == 0 || expected < 0 || expected > store.find(id).stock) {
            rejects([&] { store.changeQuantity(id, change); });
        } else {
            undo.push_back(quantities);
            store.changeQuantity(id, change);
            quantities[index] = expected;
        }
        if (step % 100 == 99) {
            store.save("cart-check");
            store = Store::load("cart-check");
            undo.clear();
        }
        long long total = 0;
        int units = 0;
        for (int i = 0; i < 100; ++i) {
            assert(store.quantityOf(i + 101) == quantities[i]);
            total += quantities[i] * store.find(i + 101).price;
            units += quantities[i];
        }
        assert(store.unitCount() == units && store.cartTotal() == total);
    }
    const auto expected = store.cartTotal();
    store.checkout();
    store.save("cart-check");
    auto saved = Store::load("cart-check");
    assert(saved.revenue() == expected && saved.receipts().size() == 1);
    for (int i = 0; i < 100; ++i) {
        assert(saved.find(101 + i).sold == quantities[i]);
    }
    std::cout << "1,000 mixed cart actions, 10 reloads and final checkout passed.\n";
}

static void checkEdgeCases() {
    auto store = Store::load("data/catalog.txt");
    store.useKit(101, 700);
    rejects([&] { store.useKit(101, 700); });
    store.undo();
    assert(store.items().empty());
    store.changeQuantity(112, 8);
    rejects([&] { store.changeQuantity(112, INT_MIN); });
    rejects([&] { store.changeQuantity(112, INT_MAX); });
    store.changeQuantity(112, -3);
    store.changeQuantity(112, 7);
    assert(store.quantityOf(112) == 12);
    store.changeQuantity(111, 10);
    store.changeQuantity(112, -2);
    store.checkout();
    assert(store.find(111).stock == 0 && store.bestsellers(1).front().id == 111);
    int id = store.add("Max price", "Test", 1000000, 100000);
    store.setQuantity(id, 100000);
    store.checkout();
    store.remove(id);
    store.disconnect(101, 111);
    store.connect(101, 115);
    store.save("limits");
    auto loaded = Store::load("limits");
    assert(loaded.revenue() == 100000001800LL);
    assert(loaded.receipts()[1].total() == 100000000000LL);
    rejects([&] { loaded.connect(101, 115); });
    rejects([&] { loaded.disconnect(101, 111); });
    for (auto time : {"bad", "2026-02-30 00:00", "2026-12-25 26:00"}) {
        std::ofstream("invalid-time") << "PAPERLANE1 102\nPRODUCTS 0\nLINKS 0\nCART 0\nORDERS 1\n\""
                                      << time << "\" 1\n101 \"Pen\" 10 1\nACTIVITY 0\nEND\n";
        rejects([] { Store::load("invalid-time"); });
    }
    std::ofstream("broken-log")
        << "PAPERLANE1 101\nPRODUCTS 0\nLINKS 0\nCART 0\nORDERS 0\nACTIVITY 1\n\"broken\"\nEND\n";
    rejects([] { Store::load("broken-log"); });
    std::cout << "Duplicate kit, extreme quantities, price limits, ranking ties and damaged record "
                 "checks passed.\n";
}

int main() {
    checkCartSequence();
    checkEdgeCases();
    checkKits();
    Store mixed = Store::load("data/catalog.txt");
    for (int id = 101; id <= 108; ++id) {
        mixed.setQuantity(id, 1);
    }
    for (int id = 101; id <= 103; ++id) {
        mixed.setQuantity(id, 0);
    }
    for (int id = 109; id <= 115; ++id) {
        mixed.setQuantity(id, 1);
    }
    assert(mixed.items().size() == 12 && mixed.unitCount() == 12);
    assert(mixed.quantityOf(101) == 0 && mixed.quantityOf(115) == 1);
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

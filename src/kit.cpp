#include "store.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <tuple>

static std::string categoryKey(std::string category) {
    for (char& ch : category) {
        ch = std::tolower(static_cast<unsigned char>(ch));
    }
    return category;
}

// The starter is mandatory. Each other category adds one point of variety.
// For the same price prefer the nearer product, then the smaller ID.
Kit Store::buildKit(int starter, int budget) const {
    const auto& first = find(starter);
    if (first.stock == 0) {
        throw std::runtime_error("Starter product is out of stock.");
    }
    if (budget < first.price) {
        throw std::runtime_error("Budget must cover the starter product.");
    }

    Kit kit{{{starter, 0}}, first.price};
    std::map<std::string, KitItem> cheapest;
    auto rank = [&](KitItem item) {
        return std::make_tuple(find(item.id).price, item.distance, item.id);
    };
    const auto baseCategory = categoryKey(first.category);
    for (auto [id, distance] : related(starter)) {
        const auto& product = find(id);
        auto category = categoryKey(product.category);
        if (category == baseCategory || !product.stock) {
            continue;
        }
        KitItem candidate{id, distance};
        auto current = cheapest.find(category);
        if (current == cheapest.end() || rank(candidate) < rank(current->second)) {
            cheapest[category] = candidate;
        }
    }

    std::vector<KitItem> options;
    for (const auto& entry : cheapest) {
        options.push_back(entry.second);
    }
    std::sort(options.begin(), options.end(),
              [&](KitItem a, KitItem b) { return rank(a) < rank(b); });

    // Once the cheapest remaining category is too expensive, all later ones are too.
    for (auto item : options) {
        int price = find(item.id).price;
        if (price > budget - kit.total) {
            break;
        }
        kit.items.push_back(item);
        kit.total += price;
    }
    return kit;
}

void Store::useKit(int starter, int budget) {
    auto kit = buildKit(starter, budget);
    std::vector<CartItem> replacement;
    for (auto item : kit.items) {
        replacement.push_back({item.id, 1});
    }
    // Reordering the same products is not a cart edit.
    if (replacement.size() == cart.size()) {
        std::set<int> selected;
        for (auto item : replacement) {
            selected.insert(item.id);
        }
        bool same = std::all_of(cart.begin(), cart.end(), [&](CartItem item) {
            return item.quantity == 1 && selected.count(item.id);
        });
        if (same) {
            throw std::runtime_error("This kit is already in your cart. No changes made.");
        }
    }
    previousCarts.push(cart);
    cart = std::move(replacement);
    log("Budget kit | " + std::to_string(cart.size()) + " categories | PKR " +
        std::to_string(kit.total));
}

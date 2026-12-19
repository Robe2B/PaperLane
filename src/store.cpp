#include "store.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <limits>
#include <stdexcept>

using std::runtime_error;
using std::string;

static string timestamp() {
    auto now = std::time(nullptr);
    char buffer[32];
    const auto* local = std::localtime(&now);
    if (!local || !std::strftime(buffer, sizeof buffer, "%Y-%m-%d %H:%M", local)) {
        throw runtime_error("Cannot read local time.");
    }
    return buffer;
}

static string lower(string text) {
    for (char& ch : text) {
        ch = std::tolower(static_cast<unsigned char>(ch));
    }
    return text;
}

void Store::log(const string& message) {
    recent.push_front(timestamp() + "  " + message);
    if (recent.size() > 30) {
        recent.pop_back();
    }
}

void Store::validate(const Product& product) {
    auto validText = [](const string& text, size_t limit) {
        return text.size() <= limit && text.find_first_not_of(' ') != string::npos &&
               std::all_of(text.begin(), text.end(),
                           [](unsigned char c) { return c >= 32 && c <= 126; });
    };
    if (!validText(product.name, 28) || !validText(product.category, 16)) {
        throw runtime_error("Use a name (1-28) and category (1-16) in printable English text.");
    }
    if (product.price < 1 || product.price > 1000000 || product.stock < 0 ||
        product.stock > 100000 || product.sold < 0) {
        throw runtime_error("Price must be 1-1000000 and stock 0-100000.");
    }
}

const Product& Store::find(int id) const {
    auto it = products.find(id);
    if (it == products.end()) {
        throw runtime_error("Product ID not found.");
    }
    return it->second;
}

std::vector<Product> Store::search(const string& text) const {
    std::vector<Product> matches;
    string query = lower(text);
    for (const auto& entry : products) {
        const auto& product = entry.second;
        if (lower(product.name).find(query) != string::npos ||
            lower(product.category).find(query) != string::npos) {
            matches.push_back(product);
        }
    }
    std::sort(matches.begin(), matches.end(),
              [](const Product& a, const Product& b) { return a.id < b.id; });
    return matches;
}

int Store::add(string name, string category, int price, int stock) {
    if (nextId >= 1000000) {
        throw runtime_error("No more product IDs available.");
    }
    Product product{nextId, name, category, price, stock};
    validate(product);
    products.emplace(nextId, product);
    log("Added " + name);
    return nextId++;
}

void Store::update(int id, string name, string category, int price, int stock) {
    Product edited{id, name, category, price, stock, find(id).sold};
    validate(edited);
    for (auto item : cart) {
        if (item.id == id && item.quantity > stock) {
            throw runtime_error("Reduce the cart quantity before lowering stock.");
        }
    }
    // An older cart may need stock that has just been withdrawn.
    if (stock < find(id).stock && !previousCarts.empty()) {
        previousCarts = {};
        log("Cleared cart undo after stock reduction");
    }
    products.at(id) = edited;
    log("Updated " + name);
}

void Store::remove(int id) {
    string name = find(id).name;
    for (auto item : cart) {
        if (item.id == id) {
            throw runtime_error("Remove this product from the cart first.");
        }
    }
    for (int neighbor : links[id]) {
        links[neighbor].erase(id);
    }
    linkCount -= links[id].size();
    links.erase(id);
    products.erase(id);
    if (!previousCarts.empty()) {
        previousCarts = {};
        log("Cleared cart undo after product deletion");
    }
    log("Deleted " + name);
}

void Store::validateCart(const std::vector<CartItem>& items) const {
    std::set<int> seen;
    for (auto item : items) {
        if (item.quantity < 1 || item.quantity > find(item.id).stock ||
            !seen.insert(item.id).second) {
            throw runtime_error(
                "Cart quantities must fit available stock. Use one line per product.");
        }
    }
}

int Store::quantityOf(int id) const {
    for (auto item : cart) {
        if (item.id == id) {
            return item.quantity;
        }
    }
    return 0;
}

long long Store::unitCount() const {
    long long total = 0;
    for (auto item : cart) {
        total += item.quantity;
    }
    return total;
}

void Store::changeQuantity(int id, int difference) {
    int current = quantityOf(id);
    int available = find(id).stock - current;
    // Compare before adding so even a very large input cannot overflow.
    if (difference > available) {
        throw runtime_error("Not enough stock. Units you can add: " + std::to_string(available));
    }
    if (difference < -current) {
        throw runtime_error("Cannot remove more than the current quantity: " +
                            std::to_string(current));
    }
    setQuantity(id, current + difference);
}

void Store::setQuantity(int id, int quantity) {
    const auto& product = find(id);
    if (quantity < 0 || quantity > product.stock) {
        throw runtime_error("Quantity exceeds available stock or is negative.");
    }
    auto it = std::find_if(cart.begin(), cart.end(), [id](CartItem item) { return item.id == id; });
    if (quantity == (it == cart.end() ? 0 : it->quantity)) {
        throw runtime_error("Cart is already at that quantity.");
    }
    previousCarts.push(cart);
    if (quantity == 0) {
        cart.erase(it);
    } else if (it == cart.end()) {
        cart.push_back({id, quantity});
    } else {
        it->quantity = quantity;
    }
    log("Cart quantity " + std::to_string(quantity) + " | " + product.name);
}

void Store::undo() {
    if (previousCarts.empty()) {
        throw runtime_error("No cart edits to undo in this session.");
    }
    validateCart(previousCarts.top());
    cart = previousCarts.top();
    previousCarts.pop();
    log("Undid cart edit");
}

long long Store::cartTotal() const {
    long long total = 0;
    for (auto item : cart) {
        total += 1LL * find(item.id).price * item.quantity;
    }
    return total;
}

long long Order::total() const {
    long long sum = 0;
    for (const auto& line : lines) {
        sum += 1LL * line.price * line.quantity;
    }
    return sum;
}

void Store::checkout() {
    if (cart.empty()) {
        throw runtime_error("Cart is empty.");
    }
    if (orders.size() >= maxOrders) {
        throw runtime_error("Order limit reached.");
    }
    validateCart(cart);
    if (cartTotal() > std::numeric_limits<long long>::max() - totalRevenue) {
        throw runtime_error("Revenue limit reached.");
    }
    Order order{timestamp(), {}};
    for (auto item : cart) {
        const auto& product = find(item.id);
        if (product.sold > 2000000000 - item.quantity) {
            throw runtime_error("Sales counter limit reached.");
        }
        // A receipt keeps the original name and price even after a catalog edit.
        order.lines.push_back({item.id, product.name, product.price, item.quantity});
    }
    orders.push_back(order);
    totalRevenue += order.total();
    for (auto item : cart) {
        auto& product = products.at(item.id);
        product.stock -= item.quantity;
        product.sold += item.quantity;
    }
    cart.clear();
    previousCarts = {};
    log("Checkout #" + std::to_string(orders.size()) + " | PKR " + std::to_string(order.total()));
}

void Store::connect(int first, int second) {
    find(first);
    find(second);
    if (first == second) {
        throw runtime_error("Choose two different products.");
    }
    if (linkCount >= maxLinks) {
        throw runtime_error("Link limit reached.");
    }
    if (!links[first].insert(second).second) {
        throw runtime_error("Products already linked.");
    }
    links[second].insert(first);
    ++linkCount;
    log("Linked " + find(first).name + " and " + find(second).name);
}

void Store::disconnect(int first, int second) {
    find(first);
    find(second);
    if (!links.count(first) || !links.at(first).erase(second)) {
        throw runtime_error("No direct link exists.");
    }
    links.at(second).erase(first);
    --linkCount;
    log("Unlinked " + find(first).name + " and " + find(second).name);
}

// Breadth-first search shows direct pairs first, then friends of friends.
std::vector<std::pair<int, int>> Store::related(int id) const {
    find(id);
    std::queue<std::pair<int, int>> pending;
    std::set<int> visited{id};
    std::vector<std::pair<int, int>> result;
    pending.push({id, 0});
    while (!pending.empty()) {
        auto [current, depth] = pending.front();
        pending.pop();
        if (depth == 2 || !links.count(current)) {
            continue;
        }
        for (int neighbor : links.at(current)) {
            if (!visited.insert(neighbor).second) {
                continue;
            }
            result.push_back({neighbor, depth + 1});
            pending.push({neighbor, depth + 1});
        }
    }
    return result;
}

std::vector<Product> Store::bestsellers(int limit) const {
    // In a tie the smaller product ID appears first.
    auto lowerRank = [](const Product& a, const Product& b) {
        if (a.sold == b.sold) {
            return a.id > b.id;
        }
        return a.sold < b.sold;
    };
    std::priority_queue<Product, std::vector<Product>, decltype(lowerRank)> heap(lowerRank);
    for (const auto& entry : products) {
        if (entry.second.sold > 0) {
            heap.push(entry.second);
        }
    }
    std::vector<Product> top;
    while (!heap.empty() && int(top.size()) < limit) {
        top.push_back(heap.top());
        heap.pop();
    }
    return top;
}

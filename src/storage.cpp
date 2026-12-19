#include "store.hpp"
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

using std::quoted;
using std::runtime_error;
using std::string;

static void require(bool valid) {
    if (!valid) {
        throw runtime_error("Invalid store data. Check the file before restarting.");
    }
}

// Reject damaged dates, including invalid month lengths such as 31 April.
static bool validTime(const string& text) {
    if (text.size() != 16) {
        return false;
    }
    std::tm date{};
    std::istringstream input(text);
    input >> std::get_time(&date, "%Y-%m-%d %H:%M");
    if (input.fail()) {
        return false;
    }
    const auto seconds = timegm(&date);
    if (seconds == -1) {
        return false;
    }
    char normalized[32];
    return std::strftime(normalized, sizeof normalized, "%Y-%m-%d %H:%M", &date) &&
           text == normalized;
}

static int section(std::istream& input, const string& expected, int maxCount = 1000000) {
    string tag;
    int count;
    require(bool(input >> tag >> count) && tag == expected && count >= 0 && count <= maxCount);
    return count;
}

Store Store::load(const string& path) {
    std::ifstream input(path);
    if (!input) {
        throw runtime_error("Cannot open " + path + ". Start inside the Paperlane folder.");
    }
    Store store;
    store.nextId = section(input, "PAPERLANE1");
    require(store.nextId >= 101);
    int count = section(input, "PRODUCTS");
    for (int i = 0; i < count; ++i) {
        Product p{};
        require(bool(input >> p.id >> quoted(p.name) >> quoted(p.category) >> p.price >> p.stock));
        validate(p);
        require(p.id >= 101 && p.id < store.nextId && store.products.emplace(p.id, p).second);
    }
    int edges = section(input, "LINKS", maxLinks);
    store.linkCount = edges;
    for (int i = 0; i < edges; ++i) {
        int a, b;
        require(bool(input >> a >> b) && a < b && store.products.count(a) &&
                store.products.count(b));
        require(store.links[a].insert(b).second);
        store.links[b].insert(a);
    }
    int items = section(input, "CART", count);
    for (int i = 0; i < items; ++i) {
        CartItem item{};
        require(bool(input >> item.id >> item.quantity));
        store.cart.push_back(item);
    }
    store.validateCart(store.cart);

    // Receipts are the single source of truth for sales rankings.
    int orders = section(input, "ORDERS", maxOrders);
    for (int i = 0; i < orders; ++i) {
        Order order;
        int lines;
        require(bool(input >> quoted(order.time) >> lines) && lines > 0 && lines <= store.nextId);
        require(validTime(order.time));
        std::set<int> ids;
        for (int j = 0; j < lines; ++j) {
            ReceiptLine line{};
            require(bool(input >> line.id >> quoted(line.name) >> line.price >> line.quantity));
            require(line.id >= 101 && line.id < store.nextId && ids.insert(line.id).second);
            validate({line.id, line.name, "Receipt", line.price, line.quantity});
            require(line.quantity > 0);
            if (store.products.count(line.id)) {
                auto& p = store.products.at(line.id);
                require(p.sold <= 2000000000 - line.quantity);
                p.sold += line.quantity;
            }
            order.lines.push_back(line);
        }
        const auto amount = order.total();
        require(amount <= std::numeric_limits<long long>::max() - store.totalRevenue);
        store.totalRevenue += amount;
        store.orders.push_back(std::move(order));
    }
    int logs = section(input, "ACTIVITY", 30);
    for (int i = 0; i < logs; ++i) {
        string text;
        require(bool(input >> quoted(text)));
        require(text.size() > 18 && text.size() <= 160 && text.substr(16, 2) == "  " &&
                validTime(text.substr(0, 16)) &&
                std::all_of(text.begin(), text.end(),
                            [](unsigned char ch) { return ch >= 32 && ch <= 126; }));
        store.recent.push_back(text);
    }
    string end;
    require(bool(input >> end) && end == "END");
    input >> std::ws;
    require(input.eof() && !input.bad());
    return store;
}

void Store::save(const string& path) const {
    // Replace the previous snapshot only after the whole new file is written.
    string temp = path + ".tmp";
    std::ofstream output(temp);
    if (!output) {
        throw runtime_error("Cannot write to the data folder.");
    }
    output << "PAPERLANE1 " << nextId << "\nPRODUCTS " << products.size() << '\n';
    for (const auto& p : search("")) {
        output << p.id << ' ' << quoted(p.name) << ' ' << quoted(p.category) << ' ' << p.price
               << ' ' << p.stock << '\n';
    }
    output << "LINKS " << linkCount << '\n';
    for (const auto& [id, neighbors] : links) {
        for (int other : neighbors) {
            if (id < other) {
                output << id << ' ' << other << '\n';
            }
        }
    }
    output << "CART " << cart.size() << '\n';
    for (auto item : cart) {
        output << item.id << ' ' << item.quantity << '\n';
    }
    output << "ORDERS " << orders.size() << '\n';
    for (const auto& order : orders) {
        output << quoted(order.time) << ' ' << order.lines.size() << '\n';
        for (const auto& line : order.lines) {
            output << line.id << ' ' << quoted(line.name) << ' ' << line.price << ' '
                   << line.quantity << '\n';
        }
    }
    output << "ACTIVITY " << recent.size() << '\n';
    for (const auto& message : recent) {
        output << quoted(message) << '\n';
    }
    output << "END\n";
    output.close();
    if (!output || std::rename(temp.c_str(), path.c_str()) != 0) {
        std::remove(temp.c_str());
        throw runtime_error("Save failed. The previous store file is unchanged.");
    }
}

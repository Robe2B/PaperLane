#include "console.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unistd.h>

using std::cout;
using std::runtime_error;
using std::setw;
using std::string;

namespace {
const bool terminal = isatty(STDOUT_FILENO);
const bool color = terminal && !std::getenv("NO_COLOR");
const char* teal = color ? "\033[1;36m" : "";
const char* gold = color ? "\033[1;33m" : "";
const char* reset = color ? "\033[0m" : "";
struct EndInput {};

void heading(const string& title) {
    if (terminal) {
        cout << "\033[2J\033[H";
    }
    cout << '\n'
         << teal << "  PAPERLANE" << reset << "    /    " << title << "\n  " << string(74, '-')
         << "\n";
}

string ask(const string& prompt) {
    cout << gold << "  " << prompt << reset;
    string text;
    if (!std::getline(std::cin, text)) {
        throw EndInput{};
    }
    auto start = text.find_first_not_of(" \t\r");
    if (start == string::npos) {
        return "";
    }
    return text.substr(start, text.find_last_not_of(" \t\r") - start + 1);
}

int number(const string& prompt) {
    std::istringstream input(ask(prompt));
    int value;
    char extra;
    if (!(input >> value) || input >> extra) {
        throw runtime_error("Enter a whole number.");
    }
    return value;
}

void columns() {
    cout << teal << "  " << std::left << setw(7) << "ID" << setw(29) << "Product" << setw(17)
         << "Category" << std::right << setw(8) << "PKR" << setw(7) << "Stock" << setw(6) << "Sold"
         << reset << '\n';
}

void row(const Product& p) {
    cout << "  " << std::left << setw(7) << p.id << setw(29) << p.name << setw(17) << p.category
         << std::right << setw(8) << p.price << setw(7) << p.stock << setw(6) << p.sold << '\n';
}

void list(const std::vector<Product>& products) {
    if (products.empty()) {
        cout << "  No matching products.\n";
        return;
    }
    for (size_t i = 0; i < products.size(); ++i) {
        if (i % 10 == 0) {
            if (i && ask("Enter for more or 0 to stop > ") == "0") {
                break;
            }
            cout << "\n  Showing " << i + 1 << "-" << std::min(i + 10, products.size()) << " of "
                 << products.size() << "\n";
            columns();
        }
        row(products[i]);
    }
}

bool confirmed(const string& prompt) {
    string response = ask(prompt + " [y/N] > ");
    return response == "y" || response == "Y";
}
} // namespace

// Each command edits a working copy. Failed validation or saving leaves the live store unchanged.
void Console::commit(Store& changed) {
    if (!path.empty()) {
        changed.save(path);
    }
    store = std::move(changed);
}

void Console::catalog() {
    heading("Catalog");
    cout << "  1  Browse all     2  Find by ID     3  Search name or category\n";
    int choice = number("Choice > ");
    if (choice == 1) {
        list(store.search(""));
    } else if (choice == 2) {
        const auto& p = store.find(number("Product ID > "));
        columns();
        row(p);
    } else if (choice == 3) {
        list(store.search(ask("Search > ")));
    } else {
        throw runtime_error("Choose 1, 2 or 3.");
    }
}

void Console::editProduct() {
    heading("Inventory");
    cout << "  Deleting a product or lowering stock clears cart undo.\n";
    cout << "  1  Add product    2  Update product    3  Delete product\n";
    int choice = number("Choice > ");
    if (choice < 1 || choice > 3) {
        throw runtime_error("Choose 1, 2 or 3.");
    }
    Store next = store;
    int id = 0;
    if (choice != 1) {
        id = number("Product ID > ");
        const auto& product = store.find(id);
        columns();
        row(product);
    }
    if (choice == 3) {
        if (!confirmed("Delete product and related links?")) {
            return;
        }
        next.remove(id);
        commit(next);
        cout << "  Product deleted. Existing receipts are unchanged.\n";
        return;
    }
    string name = ask("Product name > ");
    string category = ask("Category > ");
    int price = number("Unit price in PKR > ");
    int stock = number("Available units > ");
    if (choice == 1) {
        id = next.add(name, category, price, stock);
    } else {
        next.update(id, name, category, price, stock);
        if (store.quantityOf(id) && store.find(id).price != price) {
            cout << "  Current cart total PKR " << store.cartTotal() << "   New total PKR "
                 << next.cartTotal() << '\n';
            if (!confirmed("Apply this price change to the cart too?")) {
                return;
            }
        }
    }
    commit(next);
    cout << "  Saved product #" << id << ".\n";
}

void Console::cart() {
    heading("Shopping cart");
    if (store.items().empty()) {
        cout << "  Your cart is empty. Use option 1 on the main menu to find a product.\n";
    }
    for (auto item : store.items()) {
        const auto& p = store.find(item.id);
        cout << "  " << p.id << "  " << std::left << setw(29) << p.name << std::right
             << item.quantity << " x " << p.price << "  =  PKR " << 1LL * p.price * item.quantity
             << '\n';
    }
    cout << teal << "\n  Units: " << store.unitCount() << "    Total    PKR " << store.cartTotal()
         << reset << "\n\n  1  Set quantity (0 removes)    2  Undo edit    3  Checkout\n"
         << "  4  Add units                   5  Remove units    0  Back\n";
    int choice = number("Choice > ");
    if (choice == 0) {
        return;
    }
    Store next = store;
    if (choice == 1 || choice == 4 || choice == 5) {
        int id = number("Product ID > ");
        const auto& product = store.find(id);
        int current = store.quantityOf(id);
        cout << "  " << product.name << "  /  In cart: " << current
             << "  /  Stock: " << product.stock << '\n';
        if (choice == 1) {
            next.setQuantity(id, number("New total quantity > "));
        } else {
            int units = number(choice == 4 ? "Units to add > " : "Units to remove > ");
            if (units <= 0) {
                throw runtime_error("Enter a positive number of units.");
            }
            next.changeQuantity(id, choice == 4 ? units : -units);
        }
    } else if (choice == 2) {
        next.undo();
    } else if (choice == 3) {
        if (store.items().empty()) {
            throw runtime_error("Add a product before checkout.");
        }
        if (!confirmed("Place this simulated order?")) {
            return;
        }
        next.checkout();
    } else {
        throw runtime_error("Choose 0 to 5.");
    }
    commit(next);
    if (choice == 3) {
        cout << teal << "\n  Order #" << store.receipts().size() << " confirmed  /  PKR "
             << store.receipts().back().total() << reset
             << "\n  Stock and sales updated. View receipt with 4.\n";
    } else {
        cout << "  Cart updated. Total PKR " << store.cartTotal()
             << "  |  Units: " << store.unitCount() << '\n';
    }
}

void Console::kitBuilder() {
    heading("Budget kit  /  one item per category");
    cout << "  Pick a starter from the catalog. The budget covers the entire kit.\n"
         << "  Goal: cover the most categories within two links at the lowest price.\n";
    int starter = number("Starter ID > ");
    int budget = number("Budget in PKR > ");
    auto kit = store.buildKit(starter, budget);
    cout << teal << "\n  " << std::left << setw(7) << "ID" << setw(29) << "Item" << setw(17)
         << "Category" << setw(12) << "Link" << "PKR" << reset << '\n';
    for (auto item : kit.items) {
        const auto& p = store.find(item.id);
        string reason = item.distance == 0   ? "Starter"
                        : item.distance == 1 ? "Direct"
                                             : "Two steps";
        cout << "  " << setw(7) << p.id << setw(29) << p.name << setw(17) << p.category << setw(12)
             << reason << p.price << '\n';
    }
    cout << std::right << teal << "\n  Categories: " << kit.items.size() << "    Total: PKR "
         << kit.total << "    Left: PKR " << budget - kit.total << reset << '\n'
         << "  Cheapest available choice per category. Ties favor closer links.\n";
    if (kit.items.size() == 1) {
        cout << "  No other eligible category fits.\n";
    }
    if (!confirmed("Replace the cart with this kit? One undo restores it.")) {
        return;
    }
    Store next = store;
    next.useKit(starter, budget);
    commit(next);
    cout << "  Kit added. Open 3 to check out or undo.\n";
}

void Console::orders() {
    heading("Order history");
    const auto& orders = store.receipts();
    if (orders.empty()) {
        cout << "  No orders yet. Use 3 to check out.\n";
        return;
    }
    for (size_t i = orders.size(); i > 0; --i) {
        size_t shown = orders.size() - i;
        if (shown && shown % 10 == 0 &&
            ask("Enter for older orders or 0 to pick a receipt > ") == "0") {
            break;
        }
        cout << "  #" << i << "   " << orders[i - 1].time << "   PKR " << orders[i - 1].total()
             << '\n';
    }
    int id = number("Receipt number (0 to return) > ");
    if (!id) {
        return;
    }
    if (id < 1 || size_t(id) > orders.size()) {
        throw runtime_error("Unknown order.");
    }
    const auto& order = orders[id - 1];
    cout << teal << "\n  RECEIPT #" << id << reset << "    " << order.time << '\n';
    for (const auto& line : order.lines) {
        cout << "  " << line.id << "  " << std::left << setw(29) << line.name << std::right
             << line.quantity << " x " << line.price << "  =  PKR "
             << 1LL * line.price * line.quantity << '\n';
    }
    cout << teal << "  Paid in simulation    PKR " << order.total() << reset << '\n';
}

void Console::recommendations() {
    heading("Product connections");
    cout << "  1  Show related products     2  Link pair     3  Unlink pair\n";
    int choice = number("Choice > ");
    if (choice < 1 || choice > 3) {
        throw runtime_error("Choose 1, 2 or 3.");
    }
    int id = number("Product ID > ");
    const auto& product = store.find(id);
    if (choice == 1) {
        auto related = store.related(id);
        cout << teal << "\n  Pairs with " << product.name << reset << "\n";
        if (related.empty()) {
            cout << "  No links yet. Use option 2 to add one.\n";
        }
        for (auto [other, distance] : related) {
            const auto& p = store.find(other);
            cout << "  " << (distance == 1 ? "Direct       " : "Two steps    ") << p.id << "  "
                 << std::left << setw(29) << p.name << std::right << " PKR " << p.price
                 << (p.stock ? "" : "  Out of stock") << '\n';
        }
    } else if (choice == 2 || choice == 3) {
        int other = number("Second product ID > ");
        Store next = store;
        if (choice == 2) {
            next.connect(id, other);
        } else {
            next.disconnect(id, other);
        }
        commit(next);
        cout << "  Connections saved in both directions.\n";
    } else {
        throw runtime_error("Choose 1, 2 or 3.");
    }
}

void Console::reports() {
    heading("Sales and inventory");
    std::vector<Product> low;
    for (const auto& p : store.search("")) {
        if (p.stock <= 5) {
            low.push_back(p);
        }
    }
    cout << "  Orders  " << store.receipts().size() << "     Revenue  PKR " << store.revenue()
         << "     Low stock  " << low.size()
         << "\n\n  1  Bestsellers    2  Low stock (5 or fewer)\n";
    int choice = number("Choice > ");
    if (choice == 2) {
        list(low);
        return;
    }
    if (choice != 1) {
        throw runtime_error("Choose 1 or 2.");
    }
    int k = number("How many bestsellers (1-100)? > ");
    if (k < 1 || k > 100) {
        throw runtime_error("Use a number from 1 to 100.");
    }
    auto top = store.bestsellers(k);
    if (top.empty()) {
        cout << "  No active products sold yet. Complete an order first.\n";
    } else {
        list(top);
    }
}

void Console::activity() {
    heading("Recent activity  /  newest first");
    if (store.activity().empty()) {
        cout << "  No activity yet.\n";
    }
    size_t shown = 0;
    for (const auto& message : store.activity()) {
        if (shown && shown % 10 == 0 && ask("Enter for more or 0 to stop > ") == "0") {
            break;
        }
        ++shown;
        cout << "  " << message << '\n';
    }
}

void Console::run() {
    try {
        while (true) {
            heading("Stationery store    /    CS216L");
            cout << "  Kashaf ul Eman  +  Zaina\n\n"
                 << "  " << store.size() << " products     " << store.items().size()
                 << " cart lines / " << store.unitCount() << " units     "
                 << store.receipts().size() << " orders\n\n"
                 << teal << "  SHOP                               MANAGE\n"
                 << reset << "  1  Browse and search               2  Edit inventory\n"
                 << "  3  Cart and checkout               4  Order history\n"
                 << "  5  Related products                6  Sales and stock reports\n"
                 << "  8  Budget kit                      7  Recent activity\n  0  Exit\n\n"
                 << (path.empty()
                         ? "  DEMO    Practice freely. All changes disappear on exit.\n"
                         : "  Changes save automatically. Cart undo lasts this session.\n");
            try {
                switch (number("Choose an option > ")) {
                case 0:
                    return;
                case 1:
                    catalog();
                    break;
                case 2:
                    editProduct();
                    break;
                case 3:
                    cart();
                    break;
                case 4:
                    orders();
                    break;
                case 5:
                    recommendations();
                    break;
                case 6:
                    reports();
                    break;
                case 7:
                    activity();
                    break;
                case 8:
                    kitBuilder();
                    break;
                default:
                    throw runtime_error("Choose a menu option from 0 to 8.");
                }
            } catch (const std::runtime_error& error) {
                cout << "\n  " << error.what() << '\n';
            }
            ask("Enter to return > ");
        }
    } catch (const EndInput&) {
        cout << "\n";
    }
}

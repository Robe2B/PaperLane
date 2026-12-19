#pragma once

#include <deque>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

struct Product {
    int id;
    std::string name;
    std::string category;
    int price; // Whole Pakistani rupees.
    int stock;
    int sold = 0;
};

struct CartItem {
    int id;
    int quantity;
};

struct ReceiptLine {
    int id;
    std::string name;
    int price;
    int quantity;
};

struct Order {
    std::string time;
    std::vector<ReceiptLine> lines;
    long long total() const;
};

struct KitItem {
    int id;
    int distance;
};

struct Kit {
    std::vector<KitItem> items;
    int total;
};

class Store {
  public:
    const Product& find(int id) const;
    std::vector<Product> search(const std::string& text) const;
    int add(std::string name, std::string category, int price, int stock);
    void update(int id, std::string name, std::string category, int price, int stock);
    void remove(int id);

    int quantityOf(int id) const;
    long long unitCount() const;
    void changeQuantity(int id, int difference);
    void setQuantity(int id, int quantity);
    void undo();
    long long cartTotal() const;
    long long revenue() const { return totalRevenue; }
    void checkout();
    Kit buildKit(int starter, int budget) const;
    void useKit(int starter, int budget);

    void connect(int first, int second);
    void disconnect(int first, int second);
    std::vector<std::pair<int, int>> related(int id) const;
    std::vector<Product> bestsellers(int limit) const;

    const auto& items() const { return cart; }
    const auto& receipts() const { return orders; }
    const auto& activity() const { return recent; }
    size_t size() const { return products.size(); }

    static Store load(const std::string& path);
    void save(const std::string& path) const;

  private:
    static constexpr int maxOrders = 1000000;
    static constexpr int maxLinks = 10000000;
    long long totalRevenue = 0;
    size_t linkCount = 0;
    int nextId = 101;
    std::unordered_map<int, Product> products;
    std::map<int, std::set<int>> links;
    std::vector<CartItem> cart;
    std::stack<std::vector<CartItem>> previousCarts;
    std::vector<Order> orders;
    std::deque<std::string> recent;

    void log(const std::string& message);
    void validateCart(const std::vector<CartItem>& items) const;
    static void validate(const Product& product);
};

# Follow a sale through the code

Start with [main.cpp](main.cpp). It loads the saved shop if present. Otherwise it reads the starter catalog. It passes this Store object by reference to Console. The two classes keep the same data in view.

| File | Read this first | Purpose |
|---|---|---|
| src/store.hpp | Product, CartItem, ReceiptLine and Order | Records, public operations and private containers |
| src/console.hpp and src/console.cpp | Console::run | Numbered menu, input checks and display |
| src/store.cpp | Store::find and Store::setQuantity | Inventory, cart, checkout, connected products and rankings |
| src/storage.cpp | Store::load and Store::save | Read and write the store snapshot |
| data/catalog.txt | PRODUCTS 100 | Starting products and direct connections |
| tests/store_tests.cpp | main | Automated checks for individual operations |
| tests/run.sh | Test input sequences | Builds a temporary shop and checks actual terminal output |
| Makefile | run and test | Build all the needed source files |
| .vscode/tasks.json | Paperlane Run | VS Code shortcuts for building and testing |

## Why the data structures matter

1. Search for ID 101. The hash table maps that key to a Dot Grid Journal. Searching by text scans product names and categories. Display sorts the results by ID.
2. Set the journal quantity to two. A vector keeps the cart lines in order. Before an edit the program pushes the previous vector onto a stack. Undo restores the top entry first.
3. Checkout validates all lines before deducting inventory. A receipt stores copies of names and prices. A later product edit cannot change what the customer paid.
4. A max heap ranks current products by units sold. When sales tie, the smaller ID comes first. Deleted products stay on past receipts but drop off the active ranking.
5. Related products form an undirected graph. Each edge appears in both adjacency sets. The queue visits every direct match before the second level. A visited set prevents duplicates, including in cycles.
6. Each change places a timestamped message at the front of a deque. Only the 30 newest remain.

## Two structures with all four required operations

| Operation | Product hash table | Relationship graph |
|---|---|---|
| Insert | add inserts an ID and product | connect inserts both directions |
| Delete | remove erases an ID | disconnect erases both directions |
| Search | find looks up one key | related finds reachable products within two steps |
| Traverse | search visits the whole table | related runs breadth-first search from the chosen ID |

## Cost of the main operations

Let n be the number of products, c the number of cart lines, k the requested ranking size, V the vertices and E the links. These costs describe operations in memory.

- Hash lookup, insertion and erase average O(1) with O(n) worst case. Product deletion also checks the cart and cleans up neighbors.
- Catalog search and sort cost O(n + m log m) for m matching products with bounded name length.
- Editing and copying a cart cost O(c). Checking unique cart IDs at checkout costs O(c log c) with average constant-time product lookups. The stack stores one cart copy per edit until cleared.
- Building a heap by repeated insertion costs O(n log n). Taking k results costs up to O(k log n).
- Graph search costs at most O((V + E) log V) with ordered adjacency maps and visited sets. It stops at distance two.
- Deque insertions and removals at either end cost O(1).

For simplicity the console copies the state before an edit and saves a complete snapshot. The full command also pays for copying the state, sorting the catalog and writing the records. File storage is designed for a small single-user lab project.

## Read the save file

PAPERLANE1 records the next unused ID. PRODUCTS lists each product, LINKS stores each pair once, CART stores the current quantities, ORDERS records receipts and ACTIVITY stores recent changes. END marks a complete file. The loader reconstructs sales counts from receipts. An unsuccessful save leaves the previous snapshot in place.

# Demonstration and viva practice

## Opening question

“A customer needs a journal and has PKR 700. How many different types of supplies can we offer? What changes if we add PKR 300?”

Run `make demo`. Use option 8 with ID 101 at both budgets. The first result is three categories for PKR 660. The second is four for PKR 985. Use option 5 to show that the pencil case is two links away.

**What makes this different from an ordinary cart?** The graph decides which items are related, the budget algorithm selects a kit, and one stack operation can undo the whole choice.

**When would the greedy rule fail?** If some categories were worth more points than others, buying the cheapest item first might miss a higher-value combination. Here each new category is worth exactly one point.

## Suggested split

Both members should be ready to explain the whole program. This is a suggested speaking order.

**Kashaf ul Eman** can introduce the problem, search the catalog and explain why product IDs use a hash table. Use menu 2 to add a temporary item, change its stock, find it and remove it. Show the graph using 5, 1, 101.

**Zaina** can demonstrate the stack by adding two items, undoing the last edit and placing the order. Open the receipt, rank the products, then restart the application to demonstrate file handling.

## Questions to practise

**Why use an ID instead of a product name?** Two items can share a name. The program assigns each new product a unique number and never recycles a deleted ID.

**What makes this object-oriented?** Store owns private data and enforces its rules. Console handles interaction. Order calculates its own total. The menu cannot directly change stock.

**Why does the graph need a visited set?** Every link points both ways. Without a visited set, a search could return to its starting product and show the same suggestion twice.

**Why use a stack and a queue?** Undo needs the latest edit first. Breadth-first search needs the earliest discovered item first.

**Why does the pen rank above the journal?** Rankings use units sold. Three pens beat two journals by quantity even though the journals earn more money.

**What if a checkout fails?** It runs on a working copy. Invalid quantities are rejected, and the live store is replaced only after saving succeeds.

**What would you improve for a larger store?** Use transactional storage for concurrent users, store smaller undo records and paginate long order histories.

# Code Explanation: A C++ Guide for DSA Students

Since you already know C++ from your Data Structures and Algorithms (DSA) classes, this document focuses entirely on the modern C++ syntax and the real-world application of the data structures in `backend/main.cpp`. 

We will skip the web development (HTML/CSS/JS) and look directly at what makes the backend tick.

---

## 1. The Real-World Data Structures Used

In DSA class, you usually write data structures from scratch using nodes and pointers. In the real world, we use the **Standard Template Library (STL)**, which provides highly optimized, pre-written versions of these structures.

### `std::vector<Product> catalog;`
- **What it is**: A dynamic array. 
- **DSA Equivalent**: An array that automatically resizes itself when it gets full (like an `ArrayList` in Java).
- **Why we used it**: To hold the main list of all products. Vectors are best when you need contiguous memory and `O(1)` access by index, or when you just need to loop over every item from start to finish.

### `std::unordered_map<int, Product> product_map;`
- **What it is**: A Hash Table (or Hash Map). The `int` is the Key (Product ID), and the `Product` is the Value.
- **DSA Equivalent**: A hash table using chaining or open addressing to resolve collisions.
- **Why we used it**: When the frontend asks to add "Product #4" to the cart, we need to find its price. If we used an array, we'd have to do an `O(N)` linear search. With a Hash Map, looking up `product_map[4]` is an **`O(1)`** operation.

### `std::multimap<double, Product> products_by_price;`
- **What it is**: A self-balancing Binary Search Tree (specifically, C++ uses a Red-Black Tree under the hood). The `double` is the Key (Price), and the `Product` is the Value.
- **DSA Equivalent**: A Binary Search Tree (BST) or AVL tree where the left child is smaller and the right child is larger.
- **Why we used it**: We use `map` to automatically sort products by price. As we insert products into the tree, it places them in sorted order. If a user wants to view products from cheapest to most expensive, we simply do an in-order traversal of this tree. (We use `multimap` instead of standard `map` because two different products can have the *exact same price*).

### `std::queue<Order> order_queue;`
- **What it is**: A First-In-First-Out (FIFO) Queue.
- **DSA Equivalent**: A linked-list or array-based FIFO queue.
- **Why we used it**: To manage checkout orders. Just like a real checkout line, the first person to place an order should be the first one processed by the admin.
- **Syntax**: `order_queue.push(order);`, `Order front = order_queue.front();`, `order_queue.pop();`

### `std::stack<Order> order_history;`
- **What it is**: A Last-In-First-Out (LIFO) Stack.
- **DSA Equivalent**: An array or linked-list based LIFO stack.
- **Why we used it**: To keep track of processed orders. A stack is perfect for "History" because usually, you want to see the *most recently* completed order first (at the top of the stack).
- **Syntax**: `order_history.push(order);`, `Order top = order_history.top();`, `order_history.pop();`

### `std::unordered_map<std::string, std::string> admin_users;`
- **What it is**: Another Hash Map.
- **Why we used it**: To store the usernames and passwords loaded from `auth.json`. This gives `O(1)` password verification when an admin tries to log in. We use another one (`active_sessions`) to map authentication tokens to usernames to keep admins logged in.

### `std::unordered_map<int, std::vector<std::string>> product_reviews;`
- **What it is**: A Hash Map where the Value is a Dynamic Array (Vector).
- **Why we used it**: A single product can have multiple reviews. We map a Product ID (`int`) to a `std::vector` of review strings. Adding a review is as simple as finding the vector in `O(1)` time and doing `.push_back(review)`.

### `std::unordered_map<std::string, std::vector<Order>> customer_order_history;`
- **What it is**: Another Hash Map of Vectors.
- **Why we used it**: To track each customer's specific order history. We map the customer's Username (`std::string`) to a vector of `Order` structs. This gives instant `O(1)` access to a user's entire history when they click "My Orders".

---

## 2. File I/O (Input/Output)

In the real world, you don't hardcode passwords. We load them from a JSON file.
```cpp
std::ifstream file("backend/auth.json");
if (file.is_open()) {
    json auth_json;
    file >> auth_json;
}
```
- **`std::ifstream`**: Stands for "Input File Stream". It opens a file from your hard drive so the C++ program can read the text inside it.
- **`file >> auth_json`**: We "stream" the text from the file directly into our JSON parser, which perfectly extracts the keys and values.

### Parsing a CSV File (`users.csv`)
For customer accounts, we store the data in a CSV file (Comma-Separated Values).
```cpp
std::ifstream file("backend/users.csv");
std::string line, user, pass;
while (std::getline(file, line)) {
    std::stringstream ss(line);
    std::getline(ss, user, ',');
    std::getline(ss, pass);
    customer_users[user] = pass;
}
```
- **`std::getline(file, line)`**: Reads the file line-by-line.
- **`std::stringstream`**: Treats the `line` string like an input stream (just like reading from `cin` or a file).
- **`std::getline(ss, user, ',')`**: Reads characters from the stringstream until it hits a comma `,`, pulling out the username!

---

## 3. Modern C++ Syntax You Might Not Know

If you've only done basic competitive programming or DSA, some of the syntax in `main.cpp` might look alien. Here is what it all means:

### The `auto` Keyword & Range-Based For Loops
```cpp
for (const auto& p : catalog) { ... }
```
- **`auto`**: Tells the compiler to figure out the data type automatically. Instead of typing `for (const Product& p : catalog)`, we just write `auto`.
- **`&` (Reference)**: We use `&` so we don't accidentally create a copy of the `Product` in memory. We just look at the original one.
- **`const`**: Ensures we don't accidentally modify the product while looping over it.
- **Range-based for loop**: Instead of doing `for(int i = 0; i < n; i++)`, this cleanly loops through every element in the vector or map.

### Lambda Functions (Anonymous Functions)
```cpp
svr.Get("/api/products", [](const httplib::Request& req, httplib::Response& res) {
    // function body
});
```
- **What it is**: A lambda is a function without a name. It is defined inline, right exactly where it is used.
- **The `[]`**: This is the "capture clause", which marks the start of a lambda function.
- **Why we used it**: The web server (`svr`) needs to know what code to run when a user visits `/api/products`. Instead of creating a separate function somewhere else in the file and passing a pointer to it, we just write a lambda function directly inside the parenthesis.

### Raw Strings `R"(...)"`
```cpp
svr.Get(R"(/api/products/(\d+))", ...);
```
- The `R"( )"` syntax is a "Raw String". It tells C++ to ignore escape characters like `\`. This is used here for a Regular Expression, which tells the server to match any URL that looks like `/api/products/123`.

### JSON Parsing
```cpp
json j = json::array();
j.push_back({{"id", p.id}, {"name", p.name}});
```
- We use the `nlohmann::json` library. It overloads standard C++ operators so you can build JSON objects just like you are writing arrays or dictionaries in Python or JavaScript.

---

## 3. What is a Mutex and why do we need it? (`std::mutex`)

In your DSA class, you usually write **single-threaded** code. The code runs line 1, then line 2, then line 3, in perfect order. 

A web server is **multi-threaded**. If 500 customers visit the website at the exact same millisecond, the `httplib` server spins up 500 separate "threads" (mini parallel programs) that all run the C++ code at the exact same time.

### The Problem (Race Conditions)
Imagine two customers hit the checkout button at the same time:
- Thread A is halfway through adding Order #1 to the `order_queue`.
- Thread B simultaneously tries to add Order #2 to the same `order_queue`.
Because both threads are modifying the memory of the Queue at the same time, the pointers get tangled, memory gets corrupted, and the C++ program crashes with a "Segmentation Fault".

### The Solution: `std::mutex`
```cpp
std::mutex state_mutex;

// Inside the lambda function:
std::lock_guard<std::mutex> lock(state_mutex);
```
- **Mutex (Mutual Exclusion)**: Think of a mutex as a single key to a bathroom. 
- When Thread A reaches `std::lock_guard`, it grabs the key and enters the bathroom (the critical code block). 
- If Thread B arrives a microsecond later, it sees the key is gone. Thread B is forced to pause and wait outside.
- When Thread A is finished and the function ends, `lock_guard` automatically returns the key.
- Now Thread B can grab the key and safely modify the queue. 

This guarantees that **only one thread can modify or read the data structures at a time**, preventing the program from crashing.

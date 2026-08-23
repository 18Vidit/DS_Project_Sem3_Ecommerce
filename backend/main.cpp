#include "httplib.h"
#include "json.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <queue>
#include <sstream>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

using json = nlohmann::json;

// Data Structures
struct Product {
  int id;
  std::string name;
  std::string description;
  double price;
  std::string image_url;
};

struct OrderItem {
  int product_id;
  int quantity;
};

struct Order {
  int order_id;
  std::string customer_name;
  std::vector<OrderItem> items;
  double total_price;
};

// Global Store State
std::vector<Product> catalog;
std::unordered_map<int, Product> product_map;
std::multimap<double, Product> products_by_price;
std::queue<Order> order_queue;
std::stack<Order> admin_order_history;
std::unordered_map<int, std::vector<std::string>>
    product_reviews; // Product ID -> Reviews
std::unordered_map<std::string, std::vector<Order>>
    customer_order_history; // Username -> Orders

// Auth State
std::unordered_map<std::string, std::string> admin_users;
std::unordered_map<std::string, std::string> active_admin_sessions;
std::unordered_map<std::string, std::string> customer_users; // Loaded from CSV
std::unordered_map<std::string, std::string>
    active_customer_sessions; // token -> username

int next_order_id = 1;
std::mutex state_mutex;

void load_admin_auth() {
  std::ifstream file("backend/auth.json");
  if (file.is_open()) {
    json auth_json;
    file >> auth_json;
    for (auto &el : auth_json.items())
      admin_users[el.key()] = el.value();
  }
}

// CSV Parsing for Customer Users
void load_customer_auth() {
  std::ifstream file("backend/users.csv");
  if (file.is_open()) {
    std::string line, user, pass;
    while (std::getline(file, line)) {
      std::stringstream ss(line);
      if (std::getline(ss, user, ',') && std::getline(ss, pass)) {
        if (!pass.empty() && pass.back() == '\r')
          pass.pop_back(); // Handle Windows CRLF
        customer_users[user] = pass;
      }
    }
    std::cout << "Loaded " << customer_users.size() << " customers from CSV.\n";
  }
}

void save_new_customer(const std::string &user, const std::string &pass) {
  std::ofstream file("backend/users.csv", std::ios::app);
  if (file.is_open()) {
    file << user << "," << pass << "\n";
  }
}

void initialize_data() {
  catalog = {{1, "Laptop", "High-performance laptop for programming.", 1200.0,
              "https://picsum.photos/id/0/300/200"},
             {2, "Headphones", "Noise-cancelling over-ear headphones.", 150.0,
              "https://picsum.photos/id/11/300/200"},
             {3, "Smartphone", "Latest model smartphone with great camera.",
              800.0, "https://picsum.photos/id/160/300/200"},
             {4, "Mechanical Keyboard", "Clicky mechanical keyboard.", 100.0,
              "https://picsum.photos/id/366/300/200"},
             {5, "Wireless Mouse", "Ergonomic wireless mouse.", 50.0,
              "https://picsum.photos/id/367/300/200"},
             {6, "Monitor", "4K Ultra HD Monitor.", 300.0,
              "https://picsum.photos/id/1/300/200"}};

  for (const auto &p : catalog) {
    product_map[p.id] = p;
    products_by_price.insert({p.price, p});
    product_reviews[p.id] = std::vector<std::string>();
  }
  product_reviews[1].push_back("This laptop compiles C++ code so fast!");
  product_reviews[2].push_back("Great sound quality.");
}

bool is_admin_authorized(const httplib::Request &req) {
  if (req.has_header("Authorization")) {
    std::string auth = req.get_header_value("Authorization");
    if (auth.find("Bearer ") == 0) {
      std::string token = auth.substr(7);
      return active_admin_sessions.find(token) != active_admin_sessions.end();
    }
  }
  return false;
}

std::string get_customer_from_token(const httplib::Request &req) {
  if (req.has_header("Authorization")) {
    std::string auth = req.get_header_value("Authorization");
    if (auth.find("Bearer ") == 0) {
      std::string token = auth.substr(7);
      if (active_customer_sessions.find(token) !=
          active_customer_sessions.end()) {
        return active_customer_sessions[token];
      }
    }
  }
  return "";
}

int main() {
  load_admin_auth();
  load_customer_auth();
  initialize_data();
  httplib::Server svr;

  svr.set_mount_point("/", "./public");

  // CUSTOMER AUTH & ACCOUNT APIS

  svr.Post("/api/customer/signup", [](const httplib::Request &req,
                                      httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    try {
      json body = json::parse(req.body);
      std::string user = body["username"];
      std::string pass = body["password"];

      if (customer_users.find(user) != customer_users.end()) {
        res.status = 400;
        res.set_content("{\"error\": \"Username already exists\"}",
                        "application/json");
        return;
      }

      customer_users[user] = pass;
      save_new_customer(user, pass); // Save to CSV

      json res_body = {{"message", "Signup successful"}};
      res.set_content(res_body.dump(), "application/json");
    } catch (...) {
      res.status = 400;
      res.set_content("{\"error\": \"Bad request\"}", "application/json");
    }
  });

  svr.Post("/api/customer/login", [](const httplib::Request &req,
                                     httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    try {
      json body = json::parse(req.body);
      std::string user = body["username"];
      std::string pass = body["password"];

      if (customer_users.find(user) != customer_users.end() &&
          customer_users[user] == pass) {
        std::string token = "cust_" + user + "_" + std::to_string(rand());
        active_customer_sessions[token] = user;

        json res_body = {{"token", token}, {"message", "Login successful"}};
        res.set_content(res_body.dump(), "application/json");
      } else {
        res.status = 401;
        res.set_content("{\"error\": \"Invalid credentials\"}",
                        "application/json");
      }
    } catch (...) {
      res.status = 400;
      res.set_content("{\"error\": \"Bad request\"}", "application/json");
    }
  });

  // PRODUCT & REVIEW APIS

  svr.Get("/api/products",
          [](const httplib::Request &req, httplib::Response &res) {
            std::lock_guard<std::mutex> lock(state_mutex);
            json j = json::array();
            bool sort_by_price =
                req.has_param("sort") && req.get_param_value("sort") == "price";

            if (sort_by_price) {
              for (const auto &pair : products_by_price) {
                j.push_back({{"id", pair.second.id},
                             {"name", pair.second.name},
                             {"price", pair.second.price},
                             {"image_url", pair.second.image_url}});
              }
            } else {
              for (const auto &p : catalog) {
                j.push_back({{"id", p.id},
                             {"name", p.name},
                             {"price", p.price},
                             {"image_url", p.image_url}});
              }
            }
            res.set_content(j.dump(), "application/json");
          });

  svr.Get(R"(/api/products/(\d+))",
          [](const httplib::Request &req, httplib::Response &res) {
            std::lock_guard<std::mutex> lock(state_mutex);
            int id = std::stoi(req.matches[1]);

            if (product_map.find(id) != product_map.end()) {
              Product p = product_map[id];
              json j = {{"id", p.id},
                        {"name", p.name},
                        {"description", p.description},
                        {"price", p.price},
                        {"image_url", p.image_url},
                        {"reviews", product_reviews[id]}};
              res.set_content(j.dump(), "application/json");
            } else {
              res.status = 404;
              res.set_content("{\"error\": \"Not found\"}", "application/json");
            }
          });

  svr.Post(R"(/api/products/(\d+)/reviews)", [](const httplib::Request &req,
                                                httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    std::string customer = get_customer_from_token(req);
    if (customer.empty()) {
      res.status = 401;
      res.set_content("{\"error\": \"Unauthorized\"}", "application/json");
      return;
    }

    int id = std::stoi(req.matches[1]);
    if (product_map.find(id) == product_map.end()) {
      res.status = 404;
      return;
    }

    try {
      json body = json::parse(req.body);
      std::string review = body["review"];
      product_reviews[id].push_back(customer + ": " + review);
      res.set_content("{\"message\": \"Review added\"}", "application/json");
    } catch (...) {
      res.status = 400;
    }
  });

  // CART & CHECKOUT APIS

  svr.Post(
      "/api/checkout", [](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(state_mutex);
        std::string customer = get_customer_from_token(req);
        if (customer.empty()) {
          res.status = 401;
          res.set_content("{\"error\": \"Unauthorized\"}", "application/json");
          return;
        }

        try {
          json body = json::parse(req.body);
          Order new_order;
          new_order.order_id = next_order_id++;
          new_order.customer_name = customer; // Link order to user
          new_order.total_price = 0.0;

          for (auto &item : body["items"]) {
            int pid = item["product_id"];
            int qty = item["quantity"];
            new_order.items.push_back({pid, qty});
            if (product_map.find(pid) != product_map.end()) {
              new_order.total_price += product_map[pid].price * qty;
            }
          }

          order_queue.push(new_order);
          customer_order_history[customer].push_back(
              new_order); // Save to customer history

          json res_body = {{"message", "Order placed"},
                           {"order_id", new_order.order_id}};
          res.set_content(res_body.dump(), "application/json");
        } catch (...) {
          res.status = 400;
          res.set_content("{\"error\": \"Bad request\"}", "application/json");
        }
      });

  svr.Get("/api/customer/orders", [](const httplib::Request &req,
                                     httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    std::string customer = get_customer_from_token(req);
    if (customer.empty()) {
      res.status = 401;
      res.set_content("{\"error\": \"Unauthorized\"}", "application/json");
      return;
    }

    json j = json::array();
    for (const auto &o : customer_order_history[customer]) {
      json items_j = json::array();
      for (const auto &item : o.items) {
        items_j.push_back({{"name", product_map[item.product_id].name},
                           {"quantity", item.quantity}});
      }
      j.push_back({{"order_id", o.order_id},
                   {"total_price", o.total_price},
                   {"items", items_j}});
    }
    res.set_content(j.dump(), "application/json");
  });

  // ADMIN APIS

  svr.Post("/api/admin/login", [](const httplib::Request &req,
                                  httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    try {
      json body = json::parse(req.body);
      std::string user = body["username"];
      std::string pass = body["password"];

      if (admin_users.find(user) != admin_users.end() &&
          admin_users[user] == pass) {
        std::string token = user + "_token_" + std::to_string(rand());
        active_admin_sessions[token] = user;
        json res_body = {{"token", token}, {"message", "Login successful"}};
        res.set_content(res_body.dump(), "application/json");
      } else {
        res.status = 401;
        res.set_content("{\"error\": \"Invalid credentials\"}",
                        "application/json");
      }
    } catch (...) {
      res.status = 400;
    }
  });

  svr.Get("/api/admin/orders",
          [](const httplib::Request &req, httplib::Response &res) {
            std::lock_guard<std::mutex> lock(state_mutex);
            if (!is_admin_authorized(req)) {
              res.status = 401;
              return;
            }

            json j = json::array();
            std::queue<Order> temp_queue = order_queue;
            while (!temp_queue.empty()) {
              Order o = temp_queue.front();
              temp_queue.pop();
              json items_j = json::array();
              for (auto &item : o.items) {
                items_j.push_back({{"name", product_map[item.product_id].name},
                                   {"quantity", item.quantity}});
              }
              j.push_back({{"order_id", o.order_id},
                           {"customer_name", o.customer_name},
                           {"total_price", o.total_price},
                           {"items", items_j}});
            }
            res.set_content(j.dump(), "application/json");
          });

  svr.Post("/api/admin/process_order", [](const httplib::Request &req,
                                          httplib::Response &res) {
    std::lock_guard<std::mutex> lock(state_mutex);
    if (!is_admin_authorized(req)) {
      res.status = 401;
      return;
    }
    if (order_queue.empty()) {
      res.status = 400;
      res.set_content("{\"error\": \"Empty\"}", "application/json");
      return;
    }

    Order o = order_queue.front();
    order_queue.pop();
    admin_order_history.push(o);

    json res_body = {{"message", "Processed"}, {"order_id", o.order_id}};
    res.set_content(res_body.dump(), "application/json");
  });

  svr.Get("/api/admin/history",
          [](const httplib::Request &req, httplib::Response &res) {
            std::lock_guard<std::mutex> lock(state_mutex);
            if (!is_admin_authorized(req)) {
              res.status = 401;
              return;
            }

            json j = json::array();
            std::stack<Order> temp_stack = admin_order_history;
            while (!temp_stack.empty()) {
              Order o = temp_stack.top();
              temp_stack.pop();
              json items_j = json::array();
              for (auto &item : o.items) {
                items_j.push_back({{"name", product_map[item.product_id].name},
                                   {"quantity", item.quantity}});
              }
              j.push_back({{"order_id", o.order_id},
                           {"customer_name", o.customer_name},
                           {"total_price", o.total_price},
                           {"items", items_j}});
            }
            res.set_content(j.dump(), "application/json");
          });

  std::cout << "Server starting on http://localhost:8080\n";
  svr.listen("0.0.0.0", 8080);
  return 0;
}

# Data Structures E-Commerce Project

A basic end-to-end E-Commerce web application built using C++ for the backend and HTML/CSS/Vanilla JS for the frontend. Designed to demonstrate the practical use of fundamental data structures.

## Prerequisites
- `g++` compiler (supports C++11 or higher).

## How to Run

1. **Open a terminal** and navigate to this project folder.
2. **Compile the server**:
   - **For Linux, Mac, or Windows WSL:**
     ```bash
     g++ -std=c++11 -Wall -pthread -Ibackend backend/main.cpp -o server
     ```
   - **For Native Windows (MinGW/PowerShell):**
     ```bash
     g++ -std=c++11 -Wall -pthread -Ibackend backend/main.cpp -o server.exe -lws2_32
     ```

3. **Run the server**:
   - **For Linux, Mac, or Windows WSL:**
     ```bash
     ./server
     ```
   - **For Native Windows:**
     ```bash
     .\server.exe
     ```
4. **Open your web browser**:
   - Web App (Customers & Admins): [http://localhost:8080](http://localhost:8080)

## How to use the app
1. Go to the web app (`http://localhost:8080`) and sign up / login as a customer.
2. Add a few items to your cart from the storefront. Click a product to see details and leave reviews.
3. Click "Checkout". This pushes your order to a **Queue**.
4. Click "Logout", and then click "Admin Access" to login as an admin (Default: `admin` / `password123`).
5. On the Admin Dashboard, click "Process Next Order" to process the orders in a First-In-First-Out (FIFO) manner.
6. The processed order gets pushed to the Order History **Stack** (LIFO).

## Third-Party Libraries Included
- `cpp-httplib` (single header): For spinning up the C++ HTTP web server.
- `nlohmann/json` (single header): For easy JSON parsing and generation in C++.

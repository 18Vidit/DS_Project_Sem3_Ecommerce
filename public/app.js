// Global State
let cart = {}; // productId -> quantity
let currentAuthMode = 'login'; // 'login' or 'signup'

// ==========================================
// SPA NAVIGATION & GLOBAL SESSION
// ==========================================

function showView(viewId) {
    document.getElementById('auth-view').style.display = 'none';
    document.getElementById('admin-auth-view').style.display = 'none';
    document.getElementById('storefront-view').style.display = 'none';
    document.getElementById('my-orders-view').style.display = 'none';
    document.getElementById('admin-dashboard-view').style.display = 'none';
    
    document.getElementById('cust-navbar').style.display = 'none';
    document.getElementById('admin-navbar').style.display = 'none';

    if (viewId === 'storefront') {
        document.getElementById('storefront-view').style.display = 'grid';
        document.getElementById('cust-navbar').style.display = 'block';
        fetchProducts();
    } else if (viewId === 'my-orders') {
        document.getElementById('my-orders-view').style.display = 'block';
        document.getElementById('cust-navbar').style.display = 'block';
        fetchMyOrders();
    } else if (viewId === 'auth') {
        document.getElementById('auth-view').style.display = 'block';
    } else if (viewId === 'admin-auth') {
        document.getElementById('admin-auth-view').style.display = 'block';
    } else if (viewId === 'admin-dashboard') {
        document.getElementById('admin-dashboard-view').style.display = 'block';
        document.getElementById('admin-navbar').style.display = 'block';
        loadAdminQueue();
        loadAdminHistory();
    }
}

function checkGlobalSession() {
    if (localStorage.getItem('adminToken')) {
        showView('admin-dashboard');
    } else if (localStorage.getItem('customerToken')) {
        showView('storefront');
    } else {
        showView('auth');
    }
}

// ==========================================
// CUSTOMER AUTHENTICATION
// ==========================================

function toggleAuthMode(mode) {
    currentAuthMode = mode;
    const btn = document.getElementById('auth-submit-btn');
    btn.innerText = mode === 'login' ? 'Login' : 'Sign Up';
    document.getElementById('auth-error').style.display = 'none';
}

async function submitAuth() {
    const user = document.getElementById('cust-username').value;
    const pass = document.getElementById('cust-password').value;
    const errorEl = document.getElementById('auth-error');
    const endpoint = currentAuthMode === 'login' ? '/api/customer/login' : '/api/customer/signup';

    try {
        const res = await fetch(endpoint, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ username: user, password: pass })
        });
        const data = await res.json();
        
        if (res.ok) {
            if (currentAuthMode === 'signup') {
                alert('Signup successful! Please login.');
                toggleAuthMode('login');
            } else {
                localStorage.setItem('customerToken', data.token);
                showView('storefront');
            }
        } else {
            errorEl.innerText = data.error || "Authentication failed.";
            errorEl.style.display = 'block';
        }
    } catch(err) {
        console.error(err);
    }
}

function customerLogout() {
    localStorage.removeItem('customerToken');
    showView('auth');
}

async function custFetch(url, options = {}) {
    const token = localStorage.getItem('customerToken');
    if (!token) throw new Error("No token");
    options.headers = options.headers || {};
    options.headers['Authorization'] = `Bearer ${token}`;
    const response = await fetch(url, options);
    if (response.status === 401) {
        customerLogout();
        throw new Error("Unauthorized");
    }
    return response;
}

// ==========================================
// ADMIN AUTH & LOGIC
// ==========================================

async function loginAdmin() {
    const user = document.getElementById('login-username').value;
    const pass = document.getElementById('login-password').value;
    const errorEl = document.getElementById('login-error');
    
    try {
        const res = await fetch('/api/admin/login', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ username: user, password: pass })
        });
        if (res.ok) {
            const data = await res.json();
            localStorage.setItem('adminToken', data.token);
            errorEl.style.display = 'none';
            showView('admin-dashboard');
        } else {
            errorEl.style.display = 'block';
        }
    } catch(err) {
        console.error(err);
    }
}

function adminLogout() {
    localStorage.removeItem('adminToken');
    showView('auth');
}

async function adminFetch(url, options = {}) {
    const token = localStorage.getItem('adminToken');
    if (!token) throw new Error("No token");
    options.headers = options.headers || {};
    options.headers['Authorization'] = `Bearer ${token}`;
    const response = await fetch(url, options);
    if (response.status === 401) {
        adminLogout();
        throw new Error("Unauthorized");
    }
    return response;
}

async function loadAdminQueue() {
    try {
        const response = await adminFetch('/api/admin/orders');
        const orders = await response.json();
        const adminDiv = document.getElementById('admin-orders');
        if (!adminDiv) return;
        
        if (orders.length === 0) {
            adminDiv.innerHTML = '<p>The queue is empty.</p>';
            return;
        }

        adminDiv.innerHTML = '';
        orders.forEach(o => {
            const div = document.createElement('div');
            div.className = 'order-card';
            let itemsHtml = o.items.map(i => `<li>${i.name} (x${i.quantity})</li>`).join('');
            div.innerHTML = `
                <div class="order-header">
                    <strong>Order #${o.order_id}</strong>
                    <span>Customer: ${o.customer_name}</span>
                </div>
                <p>Total: $${o.total_price.toFixed(2)}</p>
                <ul>${itemsHtml}</ul>
            `;
            adminDiv.appendChild(div);
        });
    } catch (err) {
        console.error(err);
    }
}

async function loadAdminHistory() {
    try {
        const response = await adminFetch('/api/admin/history');
        const orders = await response.json();
        const historyDiv = document.getElementById('admin-history');
        if (!historyDiv) return;
        
        if (orders.length === 0) {
            historyDiv.innerHTML = '<p>No processed orders yet.</p>';
            return;
        }

        historyDiv.innerHTML = '';
        orders.forEach(o => {
            const div = document.createElement('div');
            div.className = 'order-card';
            div.style.backgroundColor = '#f1f5f9';
            let itemsHtml = o.items.map(i => `<li>${i.name} (x${i.quantity})</li>`).join('');
            div.innerHTML = `
                <div class="order-header">
                    <strong>Order #${o.order_id} (Processed)</strong>
                    <span>Customer: ${o.customer_name}</span>
                </div>
                <p>Total: $${o.total_price.toFixed(2)}</p>
                <ul>${itemsHtml}</ul>
            `;
            historyDiv.appendChild(div);
        });
    } catch (err) {
        console.error(err);
    }
}

async function processNextOrder() {
    try {
        const response = await adminFetch('/api/admin/process_order', { method: 'POST' });
        const data = await response.json();
        if (response.ok) {
            alert(`Processed Order #${data.order_id}`);
            loadAdminQueue();
            loadAdminHistory();
        } else {
            alert(data.error || "Queue is empty.");
        }
    } catch(err) {
        console.error(err);
    }
}

// ==========================================
// STOREFRONT & PRODUCTS
// ==========================================

async function fetchProducts(sort = 'default') {
    try {
        const response = await fetch(`/api/products?sort=${sort}`);
        const products = await response.json();
        const list = document.getElementById('product-list');
        list.innerHTML = '';
        products.forEach(p => {
            const div = document.createElement('div');
            div.className = 'card';
            div.innerHTML = `
                <div onclick="openProductModal(${p.id})">
                    <img src="${p.image_url}" alt="${p.name}">
                    <div class="card-content">
                        <h3 class="card-title">${p.name}</h3>
                        <div class="card-footer">
                            <span class="price">$${p.price.toFixed(2)}</span>
                            <button class="btn primary" onclick="event.stopPropagation(); addToCart(${p.id}, '${p.name}', ${p.price})">Add to Cart</button>
                        </div>
                    </div>
                </div>
            `;
            list.appendChild(div);
        });
    } catch (err) {
        console.error(err);
    }
}

async function openProductModal(id) {
    try {
        const res = await fetch(`/api/products/${id}`);
        if (!res.ok) return;
        const p = await res.json();
        
        const reviewsHtml = p.reviews.length > 0 
            ? p.reviews.map(r => `<p>${r}</p>`).join('') 
            : '<p>No reviews yet.</p>';

        const body = document.getElementById('modal-body');
        body.innerHTML = `
            <div style="display: flex; gap: 2rem;">
                <img src="${p.image_url}" style="width: 200px; border-radius: 8px;">
                <div>
                    <h2>${p.name}</h2>
                    <h3 class="price" style="margin: 1rem 0;">$${p.price.toFixed(2)}</h3>
                    <p>${p.description}</p>
                    <button class="btn primary" style="margin-top: 1rem;" onclick="addToCart(${p.id}, '${p.name}', ${p.price})">Add to Cart</button>
                </div>
            </div>
            <h3 style="margin-top: 2rem;">Reviews</h3>
            <div class="review-list" id="review-list">
                ${reviewsHtml}
            </div>
            <div style="margin-top: 1rem; display: flex; gap: 0.5rem;">
                <input type="text" id="review-input" placeholder="Write a review..." style="flex:1;">
                <button class="btn primary" onclick="submitReview(${p.id})">Submit</button>
            </div>
        `;
        document.getElementById('product-modal').style.display = 'block';
    } catch (err) {
        console.error(err);
    }
}

function closeModal() {
    document.getElementById('product-modal').style.display = 'none';
}

async function submitReview(productId) {
    const text = document.getElementById('review-input').value.trim();
    if (!text) return;
    try {
        await custFetch(`/api/products/${productId}/reviews`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ review: text })
        });
        openProductModal(productId);
    } catch (err) {
        console.error(err);
    }
}

// ==========================================
// CART & CHECKOUT
// ==========================================

function addToCart(id, name, price) {
    if (cart[id]) cart[id].quantity += 1;
    else cart[id] = { id, name, price, quantity: 1 };
    updateCartUI();
}

function updateCartUI() {
    const cartItemsDiv = document.getElementById('cart-items');
    const cartSummaryDiv = document.querySelector('.cart-summary');
    const totalSpan = document.getElementById('cart-total');
    
    if (Object.keys(cart).length === 0) {
        cartItemsDiv.innerHTML = '<p class="empty-cart">Your cart is empty.</p>';
        cartSummaryDiv.style.display = 'none';
        return;
    }

    cartItemsDiv.innerHTML = '';
    let total = 0;
    for (let id in cart) {
        let item = cart[id];
        total += item.price * item.quantity;
        cartItemsDiv.innerHTML += `
            <div class="cart-item">
                <div><h4>${item.name}</h4><small>$${item.price.toFixed(2)} x ${item.quantity}</small></div>
                <div><strong>$${(item.price * item.quantity).toFixed(2)}</strong></div>
            </div>`;
    }
    totalSpan.innerText = `$${total.toFixed(2)}`;
    cartSummaryDiv.style.display = 'block';
}

async function checkout() {
    const items = Object.values(cart).map(i => ({ product_id: i.id, quantity: i.quantity }));
    try {
        const response = await custFetch('/api/checkout', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ items })
        });
        
        if (response.ok) {
            alert("Order placed successfully!");
            cart = {};
            updateCartUI();
            showView('my-orders');
        } else {
            alert("Checkout failed.");
        }
    } catch (err) {
        console.error(err);
        alert("Please login to checkout.");
    }
}

// ==========================================
// CUSTOMER ORDER HISTORY
// ==========================================

async function fetchMyOrders() {
    try {
        const response = await custFetch('/api/customer/orders');
        const orders = await response.json();
        const list = document.getElementById('customer-orders-list');
        
        if (orders.length === 0) {
            list.innerHTML = '<p>You have no past orders.</p>';
            return;
        }

        list.innerHTML = '';
        orders.forEach(o => {
            let itemsHtml = o.items.map(i => `<li>${i.name} (x${i.quantity})</li>`).join('');
            list.innerHTML += `
                <div class="order-card">
                    <div class="order-header">
                        <strong>Order #${o.order_id}</strong>
                    </div>
                    <p>Total: $${o.total_price.toFixed(2)}</p>
                    <ul>${itemsHtml}</ul>
                </div>
            `;
        });
    } catch (err) {
        console.error(err);
    }
}

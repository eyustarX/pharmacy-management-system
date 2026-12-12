#include "../include/Pharmacy.h"
#include <cctype>
#include <iomanip>
#include <iostream>

using namespace std;

namespace {

// Manual binary heap (sift-up / sift-down) shared by Max-Heap and Min-Heap.
template <typename T, typename Less>
void pushHeap(vector<T>& h, const T& val, Less higher) {
    h.push_back(val);
    size_t i = h.size() - 1;
    while (i > 0) {
        size_t p = (i - 1) / 2;
        if (!higher(h[i], h[p])) break;
        T tmp = h[i];
        h[i] = h[p];
        h[p] = tmp;
        i = p;
    }
}

template <typename T, typename Less>
T popHeap(vector<T>& h, Less higher) {
    T top = h[0];
    h[0] = h.back();
    h.pop_back();
    size_t i = 0, n = h.size();
    while (true) {
        size_t l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < n && higher(h[l], h[best])) best = l;
        if (r < n && higher(h[r], h[best])) best = r;
        if (best == i) break;
        T tmp = h[i];
        h[i] = h[best];
        h[best] = tmp;
        i = best;
    }
    return top;
}

bool higherOrder(const CustomerOrder& a, const CustomerOrder& b) {
    // Higher priority first; earlier arrivalOrder breaks ties (FIFO).
    return a.priority != b.priority ? a.priority > b.priority : a.arrivalOrder < b.arrivalOrder;
}

bool earlierBatch(const Batch& a, const Batch& b) {
    return a.expiryDate < b.expiryDate;
}

const char* prioLabel(int p) {
    return p == 3 ? "Urgent" : (p == 2 ? "Senior" : "Regular");
}

int findCartIdx(const vector<CartItem>& cart, int medId) {
    for (size_t i = 0; i < cart.size(); ++i) {
        if (cart[i].medicineId == medId) return static_cast<int>(i);
    }
    return -1;
}

void addCartItem(vector<CartItem>& cart, const CartItem& item) {
    int idx = findCartIdx(cart, item.medicineId);
    if (idx >= 0) cart[idx].quantity += item.quantity;
    else cart.push_back(item);
}

void printCart(const PharmacyState& db) {
    cout << "\nCart for " << db.activeCustomer << ":\n";
    if (db.activeCart.empty()) {
        cout << "  (empty)\n";
        return;
    }
    double total = 0.0;
    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        double sub = c.quantity * c.unitPrice;
        total += sub;
        cout << "  [" << c.medicineId << "] " << c.medicineName << " x" << c.quantity
             << " @ $" << fixed << setprecision(2) << c.unitPrice << " = $" << sub << "\n";
    }
    cout << "  Subtotal: $" << fixed << setprecision(2) << total << "\n";
}

int validStock(const Medicine& med, int today) {
    int sum = 0;
    for (size_t i = 0; i < med.batches.size(); ++i) {
        if (med.batches[i].quantity > 0 && med.batches[i].expiryDate >= today) {
            sum += med.batches[i].quantity;
        }
    }
    return sum;
}

void dispenseFEFO(Medicine& med, int qty, int today) {
    vector<Batch> heap;
    for (size_t i = 0; i < med.batches.size(); ++i) {
        pushHeap(heap, med.batches[i], earlierBatch);
    }
    vector<Batch> remaining;
    int need = qty;
    // Greedy FEFO: pop earliest-expiry batches first, keeping expired/unspent stock.
    while (!heap.empty()) {
        Batch b = popHeap(heap, earlierBatch);
        if (need > 0 && b.expiryDate >= today && b.quantity > 0) {
            int take = need < b.quantity ? need : b.quantity;
            b.quantity -= take;
            need -= take;
            cout << "    Batch " << b.batchId << " (exp " << b.expiryDate << "): -" << take << " units\n";
        }
        if (b.quantity > 0) remaining.push_back(b);
    }
    med.batches = remaining;
    recomputeTotalStock(med);
    med.unitsSold += qty;
}

void printChange(double paid, double total) {
    // Convert to integer cents (+0.5 rounding) to avoid floating-point drift.
    long long cents = static_cast<long long>((paid - total) * 100.0 + 0.5);
    cout << "Change Due: $" << fixed << setprecision(2) << (cents / 100.0) << "\n";
    if (cents <= 0) {
        cout << "  Exact payment (no change).\n";
        return;
    }
    const int denoms[] = {10000, 5000, 2000, 1000, 500, 100, 25, 10, 5, 1};
    const char* labels[] = {"$100", "$50", "$20", "$10", "$5", "$1", "$0.25", "$0.10", "$0.05", "$0.01"};
    for (int i = 0; i < 10 && cents > 0; ++i) {
        long long cnt = cents / denoms[i];
        if (cnt > 0) {
            cents %= denoms[i];
            cout << "  " << labels[i] << " x " << cnt << "\n";
        }
    }
}

void addDailySale(vector<DailySale>& ds, int today, double total, int units) {
    for (size_t i = 0; i < ds.size(); ++i) {
        if (ds[i].date == today) {
            ds[i].revenue += total;
            ds[i].unitsSold += units;
            return;
        }
    }
    ds.push_back({today, total, units});
}

int findSubIdx(const vector<GraphAdjNode>& g, int id) {
    for (size_t i = 0; i < g.size(); ++i) {
        if (g[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

bool iequals(const string& a, const string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (tolower(static_cast<unsigned char>(a[i])) != tolower(static_cast<unsigned char>(b[i]))) return false;
    }
    return true;
}

int findCareIdx(const vector<CareNode>& g, const string& q) {
    for (size_t i = 0; i < g.size(); ++i) {
        if (iequals(g[i].label, q)) return static_cast<int>(i);
    }
    bool allDigits = !q.empty();
    for (size_t i = 0; i < q.size(); ++i) {
        if (!isdigit(static_cast<unsigned char>(q[i]))) { allDigits = false; break; }
    }
    if (allDigits) {
        int id = stoi(q);
        for (size_t i = 0; i < g.size(); ++i) {
            if (g[i].medicineId == id) return static_cast<int>(i);
        }
    }
    return -1;
}

void dfsCare(const PharmacyState& db, int idx, int startIdx, vector<bool>& vis, int& found) {
    vis[idx] = true;
    const CareNode& node = db.symptomCareGraph[idx];
    if (idx != startIdx) {
        if (node.medicineId < 0) {
            cout << "  [Related Symptom: " << node.label << "]\n";
        } else {
            int mIdx = findMedicineIndexByIdLinear(db, node.medicineId);
            if (mIdx >= 0) {
                const Medicine& m = db.medicines[mIdx];
                cout << "  - [" << m.id << "] " << m.name << " | $" << fixed << setprecision(2)
                     << m.price << " | Stock: " << m.totalStock << "\n";
            } else {
                cout << "  - " << node.label << "\n";
            }
            ++found;
        }
    }
    for (size_t i = 0; i < node.neighborIndices.size(); ++i) {
        if (!vis[node.neighborIndices[i]]) dfsCare(db, node.neighborIndices[i], startIdx, vis, found);
    }
}

} // namespace

void uc09_customerQueueAndCartUndo(PharmacyState& db) {
    while (true) {
        cout << "\n--- [UC-09] QUEUE & CART UNDO (Active: " << db.activeCustomer
             << " | Queue: " << db.customerQueue.size() << " | Cart: " << db.activeCart.size()
             << " | Undo: " << db.cartUndoStack.size() << ") ---\n"
             << "  1. Add Customer to Queue\n  2. Serve Next Customer (Max-Heap)\n"
             << "  3. View Waiting Queue\n  4. Add Item to Cart\n  5. Remove Item from Cart\n"
             << "  6. Undo Last Cart Edit (LIFO Stack)\n  7. View Active Cart\n  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        if (ch == 1) {
            string name = readLine("Customer name: ");
            if (name.empty()) { cout << "Customer name cannot be empty.\n"; continue; }
            int prio = readInt("Priority (3=Urgent, 2=Senior, 1=Regular): ");
            if (prio < 1 || prio > 3) { cout << "Invalid priority. Use 1, 2, or 3.\n"; continue; }
            pushHeap(db.customerQueue, {name, prio, db.nextArrivalOrder++}, higherOrder);
            cout << "Added " << name << " (" << prioLabel(prio) << ") to queue.\n";
        } else if (ch == 2) {
            if (db.customerQueue.empty()) { cout << "No customers waiting in queue.\n"; continue; }
            CustomerOrder nxt = popHeap(db.customerQueue, higherOrder);
            db.activeCustomer = nxt.customerName;
            db.activeCart.clear();
            db.cartUndoStack.clear();
            cout << "Now serving: " << nxt.customerName << " [" << prioLabel(nxt.priority) << "] (cart reset).\n";
        } else if (ch == 3) {
            if (db.customerQueue.empty()) { cout << "Customer queue is empty.\n"; continue; }
            vector<CustomerOrder> qCopy = db.customerQueue;
            cout << "\nWaiting Customers (Serve Order):\n";
            for (int pos = 1; !qCopy.empty(); ++pos) {
                CustomerOrder c = popHeap(qCopy, higherOrder);
                cout << "  " << pos << ". " << c.customerName << " [" << prioLabel(c.priority) << ", #" << c.arrivalOrder << "]\n";
            }
        } else if (ch == 4) {
            int medId = readInt("Medicine ID to add: ");
            int medIdx = findMedicineIndexByIdLinear(db, medId);
            if (medIdx < 0) { cout << "Medicine ID " << medId << " not found.\n"; continue; }
            int qty = readInt("Quantity: ");
            if (qty <= 0) { cout << "Quantity must be positive.\n"; continue; }
            const Medicine& m = db.medicines[medIdx];
            int cIdx = findCartIdx(db.activeCart, medId);
            int inCart = cIdx >= 0 ? db.activeCart[cIdx].quantity : 0;
            if (inCart + qty > m.totalStock) {
                cout << "Insufficient stock for " << m.name << " (Available: " << m.totalStock << ", In cart: " << inCart << ").\n";
                continue;
            }
            CartItem item{m.id, m.name, qty, m.price};
            addCartItem(db.activeCart, item);
            db.cartUndoStack.push_back({"ADD", item});
            cout << "Added " << qty << " x " << m.name << " to cart.\n";
        } else if (ch == 5) {
            if (db.activeCart.empty()) { cout << "Cart is already empty.\n"; continue; }
            int medId = readInt("Medicine ID to remove from cart: ");
            int cIdx = findCartIdx(db.activeCart, medId);
            if (cIdx < 0) { cout << "Medicine ID " << medId << " is not in the active cart.\n"; continue; }
            CartItem rem = db.activeCart[cIdx];
            db.activeCart.erase(db.activeCart.begin() + cIdx);
            db.cartUndoStack.push_back({"REMOVE", rem});
            cout << "Removed " << rem.medicineName << " (x" << rem.quantity << ") from cart.\n";
        } else if (ch == 6) {
            if (db.cartUndoStack.empty()) { cout << "Nothing to undo.\n"; continue; }
            // Manual LIFO stack undo using back() / pop_back().
            CartAction act = db.cartUndoStack.back();
            db.cartUndoStack.pop_back();
            if (act.actionType == "ADD") {
                int cIdx = findCartIdx(db.activeCart, act.item.medicineId);
                if (cIdx >= 0) {
                    db.activeCart[cIdx].quantity -= act.item.quantity;
                    if (db.activeCart[cIdx].quantity <= 0) db.activeCart.erase(db.activeCart.begin() + cIdx);
                }
                cout << "Undid ADD: -" << act.item.quantity << " x " << act.item.medicineName << ".\n";
            } else {
                addCartItem(db.activeCart, act.item);
                cout << "Undid REMOVE: restored " << act.item.quantity << " x " << act.item.medicineName << ".\n";
            }
        } else if (ch == 7) {
            printCart(db);
        } else {
            cout << "Invalid option.\n";
        }
    }
}

void uc10_recordSaleFEFOAndChange(PharmacyState& db) {
    if (db.activeCart.empty()) {
        cout << "\n[UC-10] Active cart is empty. Add items to check out (0 to finish):\n";
        while (true) {
            int medId = readInt("Medicine ID (0 to finish): ");
            if (medId == 0) break;
            int medIdx = findMedicineIndexByIdLinear(db, medId);
            if (medIdx < 0) { cout << "Medicine ID " << medId << " not found.\n"; continue; }
            int qty = readInt("Quantity: ");
            if (qty <= 0) { cout << "Quantity must be positive.\n"; continue; }
            const Medicine& m = db.medicines[medIdx];
            addCartItem(db.activeCart, {m.id, m.name, qty, m.price});
        }
        if (db.activeCart.empty()) return;
    }

    int today = getTodayDateYYYYMMDD(), totalUnits = 0;
    double total = 0.0;
    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        int mIdx = findMedicineIndexByIdLinear(db, c.medicineId);
        if (mIdx < 0) { cout << "Checkout aborted: Medicine ID " << c.medicineId << " not found.\n"; return; }
        int valid = validStock(db.medicines[mIdx], today);
        if (c.quantity > valid) {
            cout << "Checkout aborted: Insufficient non-expired stock for " << db.medicines[mIdx].name
                 << " (Valid: " << valid << ", Requested: " << c.quantity << ").\n";
            return;
        }
        total += c.quantity * c.unitPrice;
        totalUnits += c.quantity;
    }

    printCart(db);
    cout << "Total Payable: $" << fixed << setprecision(2) << total << "\n";
    double paid = 0.0;
    while (true) {
        paid = readDouble("Cash tendered ($0 to cancel): $");
        if (paid == 0.0) { cout << "Checkout cancelled.\n"; return; }
        if (paid + 1e-9 >= total) break;
        cout << "Insufficient payment. Total is $" << fixed << setprecision(2) << total << ".\n";
    }

    SaleRecord rec{db.nextSaleId++, today, db.activeCustomer, {}, total, false};
    cout << "\nDispensing (FEFO):\n";
    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        int mIdx = findMedicineIndexByIdLinear(db, c.medicineId);
        cout << "  " << c.medicineName << " x" << c.quantity << ":\n";
        dispenseFEFO(db.medicines[mIdx], c.quantity, today);
        rec.items.push_back({c.medicineId, c.medicineName, c.quantity, c.unitPrice, c.quantity * c.unitPrice});
    }
    db.salesHistory.push_back(rec);
    addDailySale(db.dailySales, today, total, totalUnits);

    cout << "\nSale #" << rec.saleId << " recorded for " << rec.customerName << ".\n";
    printChange(paid, total);
    db.activeCart.clear();
    db.cartUndoStack.clear();
    db.activeCustomer = "Walk-in Customer";
}

void uc12_substitutesAndCareExplorer(const PharmacyState& db) {
    while (true) {
        cout << "\n--- [UC-12] SUBSTITUTES & CARE ADVISOR ---\n"
             << "  1. Find Out-of-Stock Substitutes (BFS)\n  2. Companion Care Explorer (DFS)\n  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        if (ch == 1) {
            int medId = readInt("Medicine ID: ");
            int mIdx = findMedicineIndexByIdLinear(db, medId);
            if (mIdx < 0) { cout << "Medicine ID " << medId << " not found.\n"; continue; }
            cout << db.medicines[mIdx].name << " - Current stock: " << db.medicines[mIdx].totalStock << "\n";
            int startIdx = findSubIdx(db.substituteGraph, medId);
            if (startIdx < 0) { cout << "No substitute links found.\n"; continue; }
            vector<bool> vis(db.substituteGraph.size(), false);
            // Manual BFS queue using a vector and advancing head index.
            vector<int> bfsQ{startIdx};
            vis[startIdx] = true;
            int found = 0;
            cout << "Available substitutes (BFS):\n";
            for (size_t head = 0; head < bfsQ.size(); ++head) {
                const GraphAdjNode& node = db.substituteGraph[bfsQ[head]];
                if (node.id != medId) {
                    int altIdx = findMedicineIndexByIdLinear(db, node.id);
                    if (altIdx >= 0 && db.medicines[altIdx].totalStock > 0) {
                        const Medicine& alt = db.medicines[altIdx];
                        cout << "  [" << alt.id << "] " << alt.name << " (" << alt.genericName << ") | $"
                             << fixed << setprecision(2) << alt.price << " | Stock: " << alt.totalStock << "\n";
                        ++found;
                    }
                }
                for (size_t i = 0; i < node.neighborIds.size(); ++i) {
                    int nbIdx = findSubIdx(db.substituteGraph, node.neighborIds[i]);
                    if (nbIdx >= 0 && !vis[nbIdx]) { vis[nbIdx] = true; bfsQ.push_back(nbIdx); }
                }
            }
            if (found == 0) cout << "  No in-stock substitutes found.\n";
        } else if (ch == 2) {
            cout << "Symptoms: ";
            bool first = true;
            for (size_t i = 0; i < db.symptomCareGraph.size(); ++i) {
                if (db.symptomCareGraph[i].medicineId < 0) {
                    if (!first) cout << ", ";
                    cout << db.symptomCareGraph[i].label;
                    first = false;
                }
            }
            string q = readLine("\nEnter symptom, medicine name, or ID: ");
            int startIdx = findCareIdx(db.symptomCareGraph, q);
            if (startIdx < 0) { cout << "No care graph match for \"" << q << "\".\n"; continue; }
            vector<bool> vis(db.symptomCareGraph.size(), false);
            int found = 0;
            cout << "Companion care items for " << db.symptomCareGraph[startIdx].label << " (DFS):\n";
            // Recursive DFS over symptomCareGraph to find companion care items.
            dfsCare(db, startIdx, startIdx, vis, found);
            if (found == 0) cout << "  No companion items found.\n";
        } else {
            cout << "Invalid option.\n";
        }
    }
}

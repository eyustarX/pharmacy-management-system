#include "../include/Pharmacy.h"
#include <cctype>
#include <iomanip>
#include <iostream>

// ============================================================================
// File Owner: eyustarX
// Issues: #1 [UC-09], #7 [UC-10], #3 [UC-12]
// ============================================================================

namespace {

// --- UC-09 Helpers: Manual Max-Heap (Priority Queue) & Cart/Stack ---

bool higherPriority(const CustomerOrder& a, const CustomerOrder& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.arrivalOrder < b.arrivalOrder; // FIFO tie-breaker within same priority
}

const char* priorityLabel(int p) {
    if (p == 3) return "Urgent";
    if (p == 2) return "Senior";
    return "Regular";
}

void pushCustomerHeap(std::vector<CustomerOrder>& heap, const CustomerOrder& order) {
    heap.push_back(order);
    size_t idx = heap.size() - 1;
    while (idx > 0) {
        size_t parent = (idx - 1) / 2;
        if (!higherPriority(heap[idx], heap[parent])) break;
        CustomerOrder tmp = heap[idx];
        heap[idx] = heap[parent];
        heap[parent] = tmp;
        idx = parent;
    }
}

CustomerOrder popCustomerHeap(std::vector<CustomerOrder>& heap) {
    CustomerOrder top = heap[0];
    heap[0] = heap.back();
    heap.pop_back();

    size_t idx = 0;
    size_t n = heap.size();
    while (true) {
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;
        size_t best = idx;
        if (left < n && higherPriority(heap[left], heap[best])) best = left;
        if (right < n && higherPriority(heap[right], heap[best])) best = right;
        if (best == idx) break;
        CustomerOrder tmp = heap[idx];
        heap[idx] = heap[best];
        heap[best] = tmp;
        idx = best;
    }
    return top;
}

int findCartItemIndex(const std::vector<CartItem>& cart, int medId) {
    for (size_t i = 0; i < cart.size(); ++i) {
        if (cart[i].medicineId == medId) return static_cast<int>(i);
    }
    return -1;
}

void addOrMergeCartItem(std::vector<CartItem>& cart, const CartItem& item) {
    int idx = findCartItemIndex(cart, item.medicineId);
    if (idx >= 0) {
        cart[idx].quantity += item.quantity;
    } else {
        cart.push_back(item);
    }
}

void viewQueue(const PharmacyState& db) {
    if (db.customerQueue.empty()) {
        std::cout << "Customer queue is empty.\n";
        return;
    }
    // Pop from a local copy so we display exact serve order without mutating db.
    std::vector<CustomerOrder> copy = db.customerQueue;
    std::cout << "\nWaiting Customers (Serve Order):\n";
    int pos = 1;
    while (!copy.empty()) {
        CustomerOrder c = popCustomerHeap(copy);
        std::cout << "  " << pos++ << ". " << c.customerName
                  << " [" << priorityLabel(c.priority) << ", #" << c.arrivalOrder << "]\n";
    }
}

void viewCart(const PharmacyState& db) {
    std::cout << "\nCart for " << db.activeCustomer << ":\n";
    if (db.activeCart.empty()) {
        std::cout << "  (empty)\n";
        return;
    }
    double total = 0.0;
    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        double sub = c.quantity * c.unitPrice;
        total += sub;
        std::cout << "  [" << c.medicineId << "] " << c.medicineName
                  << " x" << c.quantity << " @ $" << std::fixed << std::setprecision(2)
                  << c.unitPrice << " = $" << sub << "\n";
    }
    std::cout << "  Subtotal: $" << std::fixed << std::setprecision(2) << total << "\n";
}

void enqueueCustomer(PharmacyState& db) {
    std::string name = readLine("Customer name: ");
    if (name.empty()) {
        std::cout << "Customer name cannot be empty.\n";
        return;
    }
    int prio = readInt("Priority (3=Urgent, 2=Senior, 1=Regular): ");
    if (prio < 1 || prio > 3) {
        std::cout << "Invalid priority. Use 1, 2, or 3.\n";
        return;
    }
    CustomerOrder order{name, prio, db.nextArrivalOrder++};
    pushCustomerHeap(db.customerQueue, order);
    std::cout << "Added " << name << " (" << priorityLabel(prio) << ") to queue.\n";
}

void serveNextCustomer(PharmacyState& db) {
    if (db.customerQueue.empty()) {
        std::cout << "No customers waiting in queue.\n";
        return;
    }
    CustomerOrder next = popCustomerHeap(db.customerQueue);
    db.activeCustomer = next.customerName;
    db.activeCart.clear();
    db.cartUndoStack.clear();
    std::cout << "Now serving: " << next.customerName
              << " [" << priorityLabel(next.priority) << "] (cart reset for new customer).\n";
}

void addItemToCart(PharmacyState& db) {
    int medId = readInt("Medicine ID to add: ");
    int medIdx = findMedicineIndexByIdLinear(db, medId);
    if (medIdx < 0) {
        std::cout << "Medicine ID " << medId << " not found.\n";
        return;
    }
    const Medicine& med = db.medicines[medIdx];
    int qty = readInt("Quantity: ");
    if (qty <= 0) {
        std::cout << "Quantity must be positive.\n";
        return;
    }
    int cartIdx = findCartItemIndex(db.activeCart, medId);
    int alreadyInCart = (cartIdx >= 0) ? db.activeCart[cartIdx].quantity : 0;
    if (alreadyInCart + qty > med.totalStock) {
        std::cout << "Insufficient stock for " << med.name
                  << " (Available: " << med.totalStock << ", In cart: " << alreadyInCart << ").\n";
        return;
    }
    CartItem item{med.id, med.name, qty, med.price};
    addOrMergeCartItem(db.activeCart, item);
    db.cartUndoStack.push_back({"ADD", item});
    std::cout << "Added " << qty << " x " << med.name << " to cart.\n";
}

void removeItemFromCart(PharmacyState& db) {
    if (db.activeCart.empty()) {
        std::cout << "Cart is already empty.\n";
        return;
    }
    int medId = readInt("Medicine ID to remove from cart: ");
    int cartIdx = findCartItemIndex(db.activeCart, medId);
    if (cartIdx < 0) {
        std::cout << "Medicine ID " << medId << " is not in the active cart.\n";
        return;
    }
    CartItem removed = db.activeCart[cartIdx];
    db.activeCart.erase(db.activeCart.begin() + cartIdx);
    db.cartUndoStack.push_back({"REMOVE", removed});
    std::cout << "Removed " << removed.medicineName << " (x" << removed.quantity << ") from cart.\n";
}

void undoLastCartEdit(PharmacyState& db) {
    if (db.cartUndoStack.empty()) {
        std::cout << "Nothing to undo.\n";
        return;
    }
    CartAction last = db.cartUndoStack.back();
    db.cartUndoStack.pop_back();

    if (last.actionType == "ADD") {
        int cartIdx = findCartItemIndex(db.activeCart, last.item.medicineId);
        if (cartIdx >= 0) {
            db.activeCart[cartIdx].quantity -= last.item.quantity;
            if (db.activeCart[cartIdx].quantity <= 0) {
                db.activeCart.erase(db.activeCart.begin() + cartIdx);
            }
        }
        std::cout << "Undid ADD: -" << last.item.quantity << " x " << last.item.medicineName << ".\n";
    } else if (last.actionType == "REMOVE") {
        addOrMergeCartItem(db.activeCart, last.item);
        std::cout << "Undid REMOVE: restored " << last.item.quantity << " x " << last.item.medicineName << ".\n";
    }
}

// --- UC-10 Helpers: Batch Min-Heap, Greedy FEFO & Cash Change ---

void pushBatchMinHeap(std::vector<Batch>& heap, const Batch& b) {
    heap.push_back(b);
    size_t idx = heap.size() - 1;
    while (idx > 0) {
        size_t parent = (idx - 1) / 2;
        if (heap[idx].expiryDate >= heap[parent].expiryDate) break;
        Batch tmp = heap[idx];
        heap[idx] = heap[parent];
        heap[parent] = tmp;
        idx = parent;
    }
}

Batch popBatchMinHeap(std::vector<Batch>& heap) {
    Batch top = heap[0];
    heap[0] = heap.back();
    heap.pop_back();

    size_t idx = 0;
    size_t n = heap.size();
    while (true) {
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;
        size_t best = idx;
        if (left < n && heap[left].expiryDate < heap[best].expiryDate) best = left;
        if (right < n && heap[right].expiryDate < heap[best].expiryDate) best = right;
        if (best == idx) break;
        Batch tmp = heap[idx];
        heap[idx] = heap[best];
        heap[best] = tmp;
        idx = best;
    }
    return top;
}

int validStockCount(const Medicine& med, int today) {
    int sum = 0;
    for (size_t i = 0; i < med.batches.size(); ++i) {
        if (med.batches[i].quantity > 0 && med.batches[i].expiryDate >= today) {
            sum += med.batches[i].quantity;
        }
    }
    return sum;
}

void dispenseFEFO(Medicine& med, int qtyNeeded, int today) {
    std::vector<Batch> heap;
    for (size_t i = 0; i < med.batches.size(); ++i) {
        pushBatchMinHeap(heap, med.batches[i]);
    }

    std::vector<Batch> remaining;
    int need = qtyNeeded;
    while (!heap.empty()) {
        Batch b = popBatchMinHeap(heap);
        if (need > 0 && b.expiryDate >= today && b.quantity > 0) {
            int take = (need < b.quantity) ? need : b.quantity;
            b.quantity -= take;
            need -= take;
            std::cout << "    Batch " << b.batchId << " (exp " << b.expiryDate
                      << "): -" << take << " units\n";
        }
        if (b.quantity > 0) remaining.push_back(b);
    }

    med.batches = remaining;
    recomputeTotalStock(med);
    med.unitsSold += qtyNeeded;
}

void printGreedyChange(double cashPaid, double total) {
    long long cents = static_cast<long long>((cashPaid - total) * 100.0 + 0.5);
    std::cout << "Change Due: $" << std::fixed << std::setprecision(2) << (cents / 100.0) << "\n";
    if (cents <= 0) {
        std::cout << "  Exact payment (no change).\n";
        return;
    }
    const int denoms[] = {10000, 5000, 2000, 1000, 500, 100, 25, 10, 5, 1};
    const char* labels[] = {"$100", "$50", "$20", "$10", "$5", "$1", "$0.25", "$0.10", "$0.05", "$0.01"};
    for (int i = 0; i < 10 && cents > 0; ++i) {
        long long count = cents / denoms[i];
        if (count > 0) {
            cents %= denoms[i];
            std::cout << "  " << labels[i] << " x " << count << "\n";
        }
    }
}

void updateDailySales(std::vector<DailySale>& dailySales, int today, double total, int units) {
    for (size_t i = 0; i < dailySales.size(); ++i) {
        if (dailySales[i].date == today) {
            dailySales[i].revenue += total;
            dailySales[i].unitsSold += units;
            return;
        }
    }
    dailySales.push_back({today, total, units});
}

// --- UC-12 Helpers: Substitute Graph (BFS) & Care Graph (DFS) ---

int findSubNodeIndex(const std::vector<GraphAdjNode>& graph, int medId) {
    for (size_t i = 0; i < graph.size(); ++i) {
        if (graph[i].id == medId) return static_cast<int>(i);
    }
    return -1;
}

bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

int findCareNodeIndex(const std::vector<CareNode>& graph, const std::string& query) {
    for (size_t i = 0; i < graph.size(); ++i) {
        if (iequals(graph[i].label, query)) return static_cast<int>(i);
    }
    bool allDigits = !query.empty();
    for (size_t i = 0; i < query.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(query[i]))) {
            allDigits = false;
            break;
        }
    }
    if (allDigits) {
        int medId = std::stoi(query);
        for (size_t i = 0; i < graph.size(); ++i) {
            if (graph[i].medicineId == medId) return static_cast<int>(i);
        }
    }
    return -1;
}

void searchSubstitutesBFS(const PharmacyState& db) {
    int medId = readInt("Medicine ID: ");
    int medIdx = findMedicineIndexByIdLinear(db, medId);
    if (medIdx < 0) {
        std::cout << "Medicine ID " << medId << " not found.\n";
        return;
    }
    const Medicine& req = db.medicines[medIdx];
    std::cout << req.name << " - Current stock: " << req.totalStock << "\n";

    int startIdx = findSubNodeIndex(db.substituteGraph, medId);
    if (startIdx < 0) {
        std::cout << "No substitute links found.\n";
        return;
    }

    std::vector<bool> visited(db.substituteGraph.size(), false);
    std::vector<int> queue;
    size_t head = 0;
    visited[startIdx] = true;
    queue.push_back(startIdx);

    int found = 0;
    std::cout << "Available substitutes (BFS):\n";
    while (head < queue.size()) {
        int cur = queue[head++];
        const GraphAdjNode& node = db.substituteGraph[cur];
        if (node.id != medId) {
            int altIdx = findMedicineIndexByIdLinear(db, node.id);
            if (altIdx >= 0 && db.medicines[altIdx].totalStock > 0) {
                const Medicine& alt = db.medicines[altIdx];
                std::cout << "  [" << alt.id << "] " << alt.name
                          << " (" << alt.genericName << ") | $"
                          << std::fixed << std::setprecision(2) << alt.price
                          << " | Stock: " << alt.totalStock << "\n";
                ++found;
            }
        }
        for (size_t i = 0; i < node.neighborIds.size(); ++i) {
            int nbIdx = findSubNodeIndex(db.substituteGraph, node.neighborIds[i]);
            if (nbIdx >= 0 && !visited[nbIdx]) {
                visited[nbIdx] = true;
                queue.push_back(nbIdx);
            }
        }
    }
    if (found == 0) std::cout << "  No in-stock substitutes found.\n";
}

void dfsCareExplore(const PharmacyState& db, int nodeIdx, int startIdx,
                    std::vector<bool>& visited, int& count) {
    visited[nodeIdx] = true;
    const CareNode& node = db.symptomCareGraph[nodeIdx];
    if (nodeIdx != startIdx) {
        if (node.medicineId < 0) {
            std::cout << "  [Related Symptom: " << node.label << "]\n";
        } else {
            int mIdx = findMedicineIndexByIdLinear(db, node.medicineId);
            if (mIdx >= 0) {
                const Medicine& m = db.medicines[mIdx];
                std::cout << "  - [" << m.id << "] " << m.name << " | $"
                          << std::fixed << std::setprecision(2) << m.price
                          << " | Stock: " << m.totalStock << "\n";
            } else {
                std::cout << "  - " << node.label << "\n";
            }
            ++count;
        }
    }
    for (size_t i = 0; i < node.neighborIndices.size(); ++i) {
        int nb = node.neighborIndices[i];
        if (!visited[nb]) {
            dfsCareExplore(db, nb, startIdx, visited, count);
        }
    }
}

void exploreSymptomCareDFS(const PharmacyState& db) {
    std::cout << "Symptoms: ";
    bool first = true;
    for (size_t i = 0; i < db.symptomCareGraph.size(); ++i) {
        if (db.symptomCareGraph[i].medicineId < 0) {
            if (!first) std::cout << ", ";
            std::cout << db.symptomCareGraph[i].label;
            first = false;
        }
    }
    std::cout << "\n";

    std::string query = readLine("Enter symptom, medicine name, or ID: ");
    int startIdx = findCareNodeIndex(db.symptomCareGraph, query);
    if (startIdx < 0) {
        std::cout << "No care graph match for \"" << query << "\".\n";
        return;
    }

    std::vector<bool> visited(db.symptomCareGraph.size(), false);
    int count = 0;
    std::cout << "Companion care items for " << db.symptomCareGraph[startIdx].label << " (DFS):\n";
    dfsCareExplore(db, startIdx, startIdx, visited, count);
    if (count == 0) std::cout << "  No companion items found.\n";
}

} // namespace

void uc09_customerQueueAndCartUndo(PharmacyState& db) {
    while (true) {
        std::cout << "\n--- [UC-09] QUEUE & CART UNDO (Active: " << db.activeCustomer
                  << " | Queue: " << db.customerQueue.size()
                  << " | Cart: " << db.activeCart.size()
                  << " | Undo: " << db.cartUndoStack.size() << ") ---\n"
                  << "  1. Add Customer to Queue\n"
                  << "  2. Serve Next Customer (Max-Heap)\n"
                  << "  3. View Waiting Queue\n"
                  << "  4. Add Item to Cart\n"
                  << "  5. Remove Item from Cart\n"
                  << "  6. Undo Last Cart Edit (LIFO Stack)\n"
                  << "  7. View Active Cart\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: enqueueCustomer(db); break;
            case 2: serveNextCustomer(db); break;
            case 3: viewQueue(db); break;
            case 4: addItemToCart(db); break;
            case 5: removeItemFromCart(db); break;
            case 6: undoLastCartEdit(db); break;
            case 7: viewCart(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

void uc10_recordSaleFEFOAndChange(PharmacyState& db) {
    if (db.activeCart.empty()) {
        std::cout << "\n[UC-10] Active cart is empty. Add items to check out (0 to finish):\n";
        while (true) {
            int medId = readInt("Medicine ID (0 to finish): ");
            if (medId == 0) break;
            int medIdx = findMedicineIndexByIdLinear(db, medId);
            if (medIdx < 0) {
                std::cout << "Medicine ID " << medId << " not found.\n";
                continue;
            }
            int qty = readInt("Quantity: ");
            if (qty <= 0) {
                std::cout << "Quantity must be positive.\n";
                continue;
            }
            const Medicine& m = db.medicines[medIdx];
            addOrMergeCartItem(db.activeCart, {m.id, m.name, qty, m.price});
        }
        if (db.activeCart.empty()) return;
    }

    int today = getTodayDateYYYYMMDD();
    double total = 0.0;
    int totalUnits = 0;

    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        int medIdx = findMedicineIndexByIdLinear(db, c.medicineId);
        if (medIdx < 0) {
            std::cout << "Checkout aborted: Medicine ID " << c.medicineId << " not found.\n";
            return;
        }
        int valid = validStockCount(db.medicines[medIdx], today);
        if (c.quantity > valid) {
            std::cout << "Checkout aborted: Insufficient non-expired stock for "
                      << db.medicines[medIdx].name << " (Valid: " << valid
                      << ", Requested: " << c.quantity << ").\n";
            return;
        }
        total += c.quantity * c.unitPrice;
        totalUnits += c.quantity;
    }

    viewCart(db);
    std::cout << "Total Payable: $" << std::fixed << std::setprecision(2) << total << "\n";

    double cashPaid = 0.0;
    while (true) {
        cashPaid = readDouble("Cash tendered ($0 to cancel): $");
        if (cashPaid == 0.0) {
            std::cout << "Checkout cancelled.\n";
            return;
        }
        if (cashPaid + 1e-9 >= total) break;
        std::cout << "Insufficient payment. Total is $" << std::fixed << std::setprecision(2) << total << ".\n";
    }

    SaleRecord rec;
    rec.saleId = db.nextSaleId++;
    rec.date = today;
    rec.customerName = db.activeCustomer;
    rec.totalAmount = total;
    rec.refunded = false;

    std::cout << "\nDispensing (FEFO):\n";
    for (size_t i = 0; i < db.activeCart.size(); ++i) {
        const CartItem& c = db.activeCart[i];
        int medIdx = findMedicineIndexByIdLinear(db, c.medicineId);
        std::cout << "  " << c.medicineName << " x" << c.quantity << ":\n";
        dispenseFEFO(db.medicines[medIdx], c.quantity, today);
        rec.items.push_back({c.medicineId, c.medicineName, c.quantity, c.unitPrice, c.quantity * c.unitPrice});
    }

    db.salesHistory.push_back(rec);
    updateDailySales(db.dailySales, today, total, totalUnits);

    std::cout << "\nSale #" << rec.saleId << " recorded for " << rec.customerName << ".\n";
    printGreedyChange(cashPaid, total);

    db.activeCart.clear();
    db.cartUndoStack.clear();
    db.activeCustomer = "Walk-in Customer";
}

void uc12_substitutesAndCareExplorer(const PharmacyState& db) {
    while (true) {
        std::cout << "\n--- [UC-12] SUBSTITUTES & CARE ADVISOR ---\n"
                  << "  1. Find Out-of-Stock Substitutes (BFS)\n"
                  << "  2. Companion Care Explorer (DFS)\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: searchSubstitutesBFS(db); break;
            case 2: exploreSymptomCareDFS(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

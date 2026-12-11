#ifndef PHARMACY_H
#define PHARMACY_H

#include <string>
#include <vector>

// ============================================================================
// DSA PROJECT RULE:
// Use std::vector and std::string only as basic storage containers.
// Implement ALL algorithms & data structures manually in your .cpp file:
//   - Sorting (Bubble, Selection, Insertion, Merge Sort)
//   - Searching (Binary Search, Lower/Upper Bound)
//   - Two Pointers, Sliding Window, Prefix Sum, Greedy
//   - BST, Category Tree (DFS), Graph (BFS / DFS)
//   - Queue, Stack, Priority Queue (Min-Heap / Max-Heap)
// Do NOT use std::sort, std::priority_queue, std::stack, or std::queue.
// ============================================================================

struct Batch {
    std::string batchId;
    int quantity;
    int expiryDate; // YYYYMMDD format, e.g., 20270315
};

struct Medicine {
    int id;
    std::string name;
    std::string genericName;
    std::string category;
    double price;
    int supplierId;
    int totalStock;
    int unitsSold;
    std::vector<Batch> batches;
};

struct Supplier {
    int id;
    std::string name;
    std::string phone;
    std::string email;
    std::vector<int> suppliedMedicineIds;
};

struct SaleItem {
    int medicineId;
    std::string medicineName;
    int quantity;
    double unitPrice;
    double subtotal;
};

struct SaleRecord {
    int saleId;
    int date; // YYYYMMDD
    std::string customerName;
    std::vector<SaleItem> items;
    double totalAmount;
    bool refunded;
};

struct DailySale {
    int date; // YYYYMMDD
    double revenue;
    int unitsSold;
};

struct CustomerOrder {
    std::string customerName;
    int priority;     // 3 = Emergency/Urgent, 2 = Senior, 1 = Regular Walk-In
    int arrivalOrder; // Tie-breaker for FIFO order within same priority
};

struct CartItem {
    int medicineId;
    std::string medicineName;
    int quantity;
    double unitPrice;
};

struct CartAction {
    std::string actionType; // "ADD" or "REMOVE"
    CartItem item;
};

// --- Tree Nodes ---
struct MedBSTNode {
    int medId;
    std::string medName;
    MedBSTNode* left;
    MedBSTNode* right;

    MedBSTNode(int id, const std::string& name)
        : medId(id), medName(name), left(nullptr), right(nullptr) {}
};

struct SupplierBSTNode {
    int supplierId;
    std::string supplierName;
    SupplierBSTNode* left;
    SupplierBSTNode* right;

    SupplierBSTNode(int id, const std::string& name)
        : supplierId(id), supplierName(name), left(nullptr), right(nullptr) {}
};

struct CategoryNode {
    std::string categoryName;
    std::vector<CategoryNode*> children;
    std::vector<int> medicineIds;

    explicit CategoryNode(const std::string& name) : categoryName(name) {}
};

// --- Graph Nodes (Adjacency Lists) ---
struct GraphAdjNode {
    int id; // Medicine ID or Supplier ID
    std::string label;
    std::vector<int> neighborIds;
};

struct CareNode {
    std::string label; // Symptom name or Medicine name
    int medicineId;    // -1 for symptom node, >= 0 for medicine node
    std::vector<int> neighborIndices;
};

struct ReturnRecord {
    int returnId;
    int saleId;
    int date;
    int medicineId;
    int quantity;
    double refundAmount;
};

// --- Shared Central Pharmacy State ---
struct PharmacyState {
    // Master lists (kept loaded from CSV)
    std::vector<Medicine> medicines;
    std::vector<Supplier> suppliers;
    std::vector<SaleRecord> salesHistory;
    std::vector<DailySale> dailySales;

    // Trees
    MedBSTNode* medBSTRoot = nullptr;
    SupplierBSTNode* supBSTRoot = nullptr;
    CategoryNode* categoryRoot = nullptr;

    // Graphs (Adjacency Lists)
    std::vector<GraphAdjNode> substituteGraph; // Med ID <-> Substitute Med IDs
    std::vector<CareNode> symptomCareGraph;    // Symptom <-> Companion Care Meds
    std::vector<GraphAdjNode> supToMedGraph;   // Supplier ID -> Medicine IDs
    std::vector<GraphAdjNode> medToSupGraph;   // Medicine ID -> Supplier IDs

    // Active Counter / Checkout Session
    std::vector<CustomerOrder> customerQueue; // Priority Queue (Max-Heap) storage
    int nextArrivalOrder = 1;
    std::string activeCustomer = "Walk-in Customer";
    std::vector<CartItem> activeCart;
    std::vector<CartAction> cartUndoStack; // Stack (LIFO) storage
    int nextSaleId = 5004;
    std::vector<ReturnRecord> returnHistory;
};

// ============================================================================
// Shared Storage & Utility Functions (implemented in src/storage.cpp)
// ============================================================================
bool loadAllData(PharmacyState& db);
bool saveAllData(const PharmacyState& db);

void loadReturns(PharmacyState& db);
bool saveReturns(const PharmacyState& db);

void cleanupMemory(PharmacyState& db);

void rebuildInitialTrees(PharmacyState& db);
void recomputeTotalStock(Medicine& med);
int getTodayDateYYYYMMDD();
int findMedicineIndexByIdLinear(const PharmacyState& db, int medId);
int findSupplierIndexByIdLinear(const PharmacyState& db, int supId);

int readInt(const std::string& prompt);
double readDouble(const std::string& prompt);
std::string readLine(const std::string& prompt);

void printMedicineHeader();
void printMedicineRow(const Medicine& med);
void printSupplierHeader();
void printSupplierRow(const Supplier& sup);

// ============================================================================
// 18 Use Cases — 1 .cpp file per teammate (3 Use Cases each)
// ============================================================================

// src/medicine_crud.cpp (hannadesalegn7-pixel: Issues #14, #15, #16)
void uc01_addMedicine(PharmacyState& db);
void uc02_updateMedicine(PharmacyState& db);
void uc03_deleteMedicine(PharmacyState& db);

// src/search_browse.cpp (eyobarega-debug: Issues #17, #18, #19)
void uc04_searchAndFilterMedicines(const PharmacyState& db);
void uc05_browseAlphabeticalAndCategory(const PharmacyState& db);
void uc11_budgetComboAndRxCheck(const PharmacyState& db);

// src/stock_expiry.cpp (Lantern-7: Issues #11, #12, #13)
void uc06_manageStockAndMergeShipment(PharmacyState& db);
void uc07_lowStockAlertTopK(const PharmacyState& db);
void uc08_trackExpiryAndClearanceSpike(PharmacyState& db);

// src/checkout_advisor.cpp (eyustarX: Issues #1, #7, #3)
void uc09_customerQueueAndCartUndo(PharmacyState& db);
void uc10_recordSaleFEFOAndChange(PharmacyState& db);
void uc12_substitutesAndCareExplorer(const PharmacyState& db);

// src/suppliers_returns.cpp (ermiyas-alx: Issues #4, #5, #6)
void uc13_manageSuppliers(PharmacyState& db);
void uc14_supplierMedicineLookup(const PharmacyState& db);
void uc17_processReturnAndRefund(PharmacyState& db);

// src/reports_analytics.cpp (Ewenetu-Yemaneberhan: Issues #8, #9, #10)
void uc15_stockSalesReportsAndSortBenchmark(const PharmacyState& db);
void uc16_salesTrendsAndDateRevenue(const PharmacyState& db);
void uc18_budgetRestockPlanner(const PharmacyState& db);

#endif // PHARMACY_H

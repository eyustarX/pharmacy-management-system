#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: ermiyas-alx
// Issues: #4 [UC-13], #5 [UC-14], #6 [UC-17]
// ============================================================================

void uc13_manageSuppliers(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-13] Manage Supplier Records (CRUD & Search) — TODO (ermiyas-alx)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Add, Update, Delete suppliers using db.supBSTRoot (BST) + Insertion Sort.\n";
    std::cout << "  2. Search suppliers via Binary Search / BST Search; list A-Z via BST In-Order.\n";
}

void uc14_supplierMedicineLookup(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-14] Supplier-to-Medicine Network Lookup — TODO (ermiyas-alx)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. BFS / DFS on db.medToSupGraph to find all suppliers for a medicine.\n";
    std::cout << "  2. BFS / DFS on db.supToMedGraph to list all medicines provided by a supplier.\n";
}

void uc17_processReturnAndRefund(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-17] Medicine Return & Refund Processing — TODO (ermiyas-alx)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Inspect recent receipts in LIFO order (Stack over db.salesHistory).\n";
    std::cout << "  2. Locate returned medicine via Binary Search, restore valid stock, update refund & revenue.\n";
}

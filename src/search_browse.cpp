#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: eyobarega-debug
// Issues: #17 [UC-04], #18 [UC-05], #19 [UC-11]
// ============================================================================

void uc04_searchAndFilterMedicines(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-04] Exact Medicine Search & Price-Range Filter — TODO (eyobarega-debug)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Binary Search for exact ID / exact Name lookup.\n";
    std::cout << "  2. Lower Bound (>= minPrice) & Upper Bound (<= maxPrice) on price-sorted list.\n";
}

void uc05_browseAlphabeticalAndCategory(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-05] Alphabetical Catalog & Category Browser — TODO (eyobarega-debug)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. BST In-Order Traversal on db.medBSTRoot to print medicines A-Z.\n";
    std::cout << "  2. Depth-First Search (DFS) on db.categoryRoot to list all medicines in a category.\n";
}

void uc11_budgetComboAndRxCheck(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-11] 2-Item Budget Combo & Prescription Check — TODO (eyobarega-debug)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Two Pointers (left & right on price-sorted list) for best 2-item budget combo.\n";
    std::cout << "  2. Two Pointers matching sorted prescription list vs. sorted inventory.\n";
}

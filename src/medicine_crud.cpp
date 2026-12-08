#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: hannadesalegn7-pixel
// Issues: #14 [UC-01], #15 [UC-02], #16 [UC-03]
// ============================================================================

void uc01_addMedicine(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-01] Add New Medicine Record — TODO (hannadesalegn7-pixel)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Validate no duplicate Medicine ID.\n";
    std::cout << "  2. Insert into db.medBSTRoot (BST Insert ordered by name).\n";
    std::cout << "  3. Append to db.medicines and keep sorted via Insertion Sort.\n";
}

void uc02_updateMedicine(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-02] Update Medicine Record — TODO (hannadesalegn7-pixel)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Locate medicine via Binary Search (by ID/name) or BST Search.\n";
    std::cout << "  2. Edit name, price, category, or supplierId.\n";
    std::cout << "  3. Re-position updated record via Insertion Sort (and update BST if name changed).\n";
}

void uc03_deleteMedicine(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-03] Delete Medicine Record — TODO (hannadesalegn7-pixel)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Locate medicine via Binary Search / BST Search.\n";
    std::cout << "  2. Delete node from db.medBSTRoot (leaf, 1-child, and 2-child inorder-successor).\n";
    std::cout << "  3. Remove medicine cleanly from db.medicines.\n";
}

#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: eyustarX
// Issues: #1 [UC-09], #7 [UC-10], #3 [UC-12]
// ============================================================================

void uc09_customerQueueAndCartUndo(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-09] Urgent Customer Queue & Cart Undo — TODO (eyustarX)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Priority Queue (Max-Heap) on db.customerQueue (priority 3 > 2 > 1, FIFO tie-break).\n";
    std::cout << "  2. LIFO Stack on db.cartUndoStack (push/pop) to undo last item added/removed from db.activeCart.\n";
}

void uc10_recordSaleFEFOAndChange(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-10] Record Sale, FEFO Dispensing & Change — TODO (eyustarX)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Min-Heap Priority Queue on medicine batches ordered by expiryDate.\n";
    std::cout << "  2. Greedy FEFO deduction across earliest valid batches (skipping expired).\n";
    std::cout << "  3. Save SaleRecord to db.salesHistory, update db.dailySales, compute Greedy cash change.\n";
}

void uc12_substitutesAndCareExplorer(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-12] Out-of-Stock Substitutes & Care Explorer — TODO (eyustarX)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Breadth-First Search (BFS) on db.substituteGraph when a medicine has 0 stock.\n";
    std::cout << "  2. Depth-First Search (DFS) on db.symptomCareGraph to list companion-care items.\n";
}

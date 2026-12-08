#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: Lantern-7
// Issues: #11 [UC-06], #12 [UC-07], #13 [UC-08]
// ============================================================================

void uc06_manageStockAndMergeShipment(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-06] Manual Stock Adjust & Supplier Shipment Merge — TODO (Lantern-7)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Locate medicine via Binary Search and adjust batch/stock quantity.\n";
    std::cout << "  2. Merge sorted supplier shipment with sorted db.medicines using Two Pointers.\n";
}

void uc07_lowStockAlertTopK(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-07] Real-Time Low-Stock Reorder Alert (Top-K) — TODO (Lantern-7)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Build/maintain Min-Heap Priority Queue ordered by totalStock.\n";
    std::cout << "  2. Extract Top-K urgent low-stock items (Min-Heap or K passes of Selection Sort).\n";
}

void uc08_trackExpiryAndClearanceSpike(PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-08] Track Expiry Dates, Quarantine & 30-Day Spike — TODO (Lantern-7)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Expiry Min-Heap Priority Queue to flag earliest-expiring batch.\n";
    std::cout << "  2. Binary Search cutoff on today's date (YYYYMMDD) to separate expired batches.\n";
    std::cout << "  3. Variable-Size Sliding Window (30-day span) to find max expiring batch cluster.\n";
}

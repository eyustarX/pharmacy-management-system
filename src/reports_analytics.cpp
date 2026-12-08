#include "../include/Pharmacy.h"
#include <iostream>

// ============================================================================
// File Owner: Ewenetu-Yemaneberhan
// Issues: #8 [UC-15], #9 [UC-16], #10 [UC-18]
// ============================================================================

void uc15_stockSalesReportsAndSortBenchmark(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-15] Basic Stock & Sales Reports + Sort Benchmark — TODO (Ewenetu-Yemaneberhan)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Print summary totals (total medicines, total units, stock value, out-of-stock, revenue).\n";
    std::cout << "  2. Sort reports using Bubble, Selection, Insertion, and recursive Merge Sort.\n";
    std::cout << "  3. Benchmark comparison counts/time and display Top-K sellers via Max-Heap.\n";
}

void uc16_salesTrendsAndDateRevenue(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-16] Sales Trends & Date-Range Revenue — TODO (Ewenetu-Yemaneberhan)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Fixed-Size Sliding Window (k = 7) on db.dailySales for best revenue week.\n";
    std::cout << "  2. Variable-Size Sliding Window for shortest days >= target revenue.\n";
    std::cout << "  3. Prefix Sum array for O(1) total revenue between Day L and Day R.\n";
}

void uc18_budgetRestockPlanner(const PharmacyState& db) {
    (void)db;
    std::cout << "\n[UC-18] Budget-Aware Restock Order Planner — TODO (Ewenetu-Yemaneberhan)\n";
    std::cout << "Algorithms to implement:\n";
    std::cout << "  1. Pull lowest-stock medicines from Min-Heap Priority Queue.\n";
    std::cout << "  2. Greedily allocate reorder quantities within user's restock budget.\n";
    std::cout << "  3. Query db.medToSupGraph (BFS/DFS) to group the purchase list by supplier.\n";
}

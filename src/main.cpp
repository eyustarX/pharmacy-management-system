#include "../include/Pharmacy.h"
#include <iostream>

namespace {

void showQuickPreview(const PharmacyState& db) {
    std::cout << "\n--- CURRENT MEDICINES (" << db.medicines.size() << ") ---\n";
    printMedicineHeader();
    for (size_t i = 0; i < db.medicines.size(); ++i) {
        printMedicineRow(db.medicines[i]);
    }
    std::cout << "\n--- CURRENT SUPPLIERS (" << db.suppliers.size() << ") ---\n";
    printSupplierHeader();
    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        printSupplierRow(db.suppliers[i]);
    }
}

void medicineMenu(PharmacyState& db) {
    while (true) {
        std::cout << "\n--- MEDICINE RECORDS & SEARCH ---\n"
                  << "  1. [UC-01] Add New Medicine\n"
                  << "  2. [UC-02] Update Medicine\n"
                  << "  3. [UC-03] Delete Medicine\n"
                  << "  4. [UC-04] Search by ID/Name & Price Range Filter\n"
                  << "  5. [UC-05] Browse A-Z & Medical Categories\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: uc01_addMedicine(db); break;
            case 2: uc02_updateMedicine(db); break;
            case 3: uc03_deleteMedicine(db); break;
            case 4: uc04_searchAndFilterMedicines(db); break;
            case 5: uc05_browseAlphabeticalAndCategory(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

void stockMenu(PharmacyState& db) {
    while (true) {
        std::cout << "\n--- STOCK & EXPIRY CONTROL ---\n"
                  << "  1. [UC-06] Adjust Stock & Merge Supplier Shipment\n"
                  << "  2. [UC-07] Low-Stock Reorder Alert (Top-K)\n"
                  << "  3. [UC-08] Expiry Tracking, Quarantine & 30-Day Spike\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: uc06_manageStockAndMergeShipment(db); break;
            case 2: uc07_lowStockAlertTopK(db); break;
            case 3: uc08_trackExpiryAndClearanceSpike(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

void checkoutMenu(PharmacyState& db) {
    while (true) {
        std::cout << "\n--- CHECKOUT, ADVISOR & RETURNS ---\n"
                  << "  1. [UC-09] Urgent Customer Queue & Cart Undo\n"
                  << "  2. [UC-10] Checkout, FEFO Dispensing & Cash Change\n"
                  << "  3. [UC-11] 2-Item Budget Combo & Prescription Check\n"
                  << "  4. [UC-12] Out-of-Stock Substitutes & Care Explorer\n"
                  << "  5. [UC-17] Process Return & Refund\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: uc09_customerQueueAndCartUndo(db); break;
            case 2: uc10_recordSaleFEFOAndChange(db); break;
            case 3: uc11_budgetComboAndRxCheck(db); break;
            case 4: uc12_substitutesAndCareExplorer(db); break;
            case 5: uc17_processReturnAndRefund(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

void supplierMenu(PharmacyState& db) {
    while (true) {
        std::cout << "\n--- SUPPLIER MANAGEMENT ---\n"
                  << "  1. [UC-13] Manage Suppliers (Add/Update/Delete/Search)\n"
                  << "  2. [UC-14] Supplier-to-Medicine Network Lookup\n"
                  << "  3. [UC-18] Budget-Aware Restock Order Planner\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: uc13_manageSuppliers(db); break;
            case 2: uc14_supplierMedicineLookup(db); break;
            case 3: uc18_budgetRestockPlanner(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

void reportsMenu(const PharmacyState& db) {
    while (true) {
        std::cout << "\n--- STOCK & SALES REPORTS ---\n"
                  << "  1. [UC-15] Stock/Sales Summary & 4-Sort Benchmark\n"
                  << "  2. [UC-16] Sales Trends (Sliding Window & Prefix Sum)\n"
                  << "  0. Back\n";
        int ch = readInt("Choose: ");
        if (ch == 0) return;
        switch (ch) {
            case 1: uc15_stockSalesReportsAndSortBenchmark(db); break;
            case 2: uc16_salesTrendsAndDateRevenue(db); break;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}

} // namespace

int main() {
    PharmacyState db;
    loadAllData(db);

    std::cout << "==================================================\n"
              << "       PHARMACY MANAGEMENT SYSTEM (C++ DSA)       \n"
              << "==================================================\n"
              << "Loaded: " << db.medicines.size() << " medicines | "
              << db.suppliers.size() << " suppliers | "
              << db.dailySales.size() << " sales days | "
              << db.salesHistory.size() << " receipts\n"
              << "Today's Date: " << getTodayDateYYYYMMDD() << "\n";

    while (true) {
        std::cout << "\n==================== MAIN MENU ===================\n"
                  << "  1. Medicine Records & Search (UC-01..05)\n"
                  << "  2. Stock & Expiry Control    (UC-06..08)\n"
                  << "  3. Checkout, Advisor & Return(UC-09..12, UC-17)\n"
                  << "  4. Suppliers & Restock Plan  (UC-13, 14, 18)\n"
                  << "  5. Reports & Analytics       (UC-15, 16)\n"
                  << "  6. Quick Preview Loaded Data\n"
                  << "  7. Save & Exit\n"
                  << "  0. Exit Without Saving\n";
        int choice = readInt("Select an option: ");

        if (choice == 0) {
            break;
        } else if (choice == 7) {
            if (saveAllData(db)) {
                std::cout << "Data saved to data/*.csv. Goodbye!\n";
            } else {
                std::cout << "[Error] Failed to save some CSV files.\n";
            }
            break;
        }

        switch (choice) {
            case 1: medicineMenu(db); break;
            case 2: stockMenu(db); break;
            case 3: checkoutMenu(db); break;
            case 4: supplierMenu(db); break;
            case 5: reportsMenu(db); break;
            case 6: showQuickPreview(db); break;
            default: std::cout << "Invalid selection.\n"; break;
        }
    }

    cleanupMemory(db);
    return 0;
}

#include "../include/Pharmacy.h"
#include <iostream>
#include <string>
#include <vector>

// ============================================================================
// File Owner: Lantern-7 (Ermiyas Getachew)
// Issues: #11 [UC-06], #12 [UC-07], #13 [UC-08]
// ============================================================================

namespace {

// --- Manual Insertion Sort by Medicine ID (ascending) ---
void insertionSortMedicinesById(std::vector<Medicine>& meds) {
    for (size_t i = 1; i < meds.size(); ++i) {
        Medicine key = meds[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && meds[j].id > key.id) {
            meds[j + 1] = meds[j];
            --j;
        }
        meds[j + 1] = key;
    }
}

// --- Manual Binary Search by Medicine ID ---
int binarySearchMedicineById(const std::vector<Medicine>& meds, int targetId) {
    int left = 0;
    int right = static_cast<int>(meds.size()) - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (meds[mid].id == targetId) {
            return mid;
        } else if (meds[mid].id < targetId) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

// --- Manual Min-Heap Functions for Low-Stock Alerts (UC-07) ---
struct StockNode {
    int medIndex;
    int totalStock;
    int id;
};

bool isHigherPriorityStock(const StockNode& a, const StockNode& b) {
    if (a.totalStock != b.totalStock) return a.totalStock < b.totalStock;
    return a.id < b.id;
}

void siftUpStock(std::vector<StockNode>& heap, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (isHigherPriorityStock(heap[idx], heap[parent])) {
            StockNode tmp = heap[idx];
            heap[idx] = heap[parent];
            heap[parent] = tmp;
            idx = parent;
        } else {
            break;
        }
    }
}

void siftDownStock(std::vector<StockNode>& heap, int idx) {
    int n = static_cast<int>(heap.size());
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int smallest = idx;

        if (left < n && isHigherPriorityStock(heap[left], heap[smallest])) {
            smallest = left;
        }
        if (right < n && isHigherPriorityStock(heap[right], heap[smallest])) {
            smallest = right;
        }
        if (smallest != idx) {
            StockNode tmp = heap[idx];
            heap[idx] = heap[smallest];
            heap[smallest] = tmp;
            idx = smallest;
        } else {
            break;
        }
    }
}

void pushStockHeap(std::vector<StockNode>& heap, const StockNode& node) {
    heap.push_back(node);
    siftUpStock(heap, static_cast<int>(heap.size()) - 1);
}

StockNode popStockHeap(std::vector<StockNode>& heap) {
    StockNode root = heap[0];
    heap[0] = heap.back();
    heap.pop_back();
    if (!heap.empty()) {
        siftDownStock(heap, 0);
    }
    return root;
}

// --- Batch Entry & Expiry Min-Heap Functions (UC-08) ---
struct BatchEntry {
    int medIndex;
    int medId;
    std::string medName;
    std::string batchId;
    int quantity;
    int expiryDate; // YYYYMMDD
};

bool isEarlierExpiry(const BatchEntry& a, const BatchEntry& b) {
    if (a.expiryDate != b.expiryDate) return a.expiryDate < b.expiryDate;
    return a.medId < b.medId;
}

void siftUpExpiry(std::vector<BatchEntry>& heap, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (isEarlierExpiry(heap[idx], heap[parent])) {
            BatchEntry tmp = heap[idx];
            heap[idx] = heap[parent];
            heap[parent] = tmp;
            idx = parent;
        } else {
            break;
        }
    }
}

void pushExpiryHeap(std::vector<BatchEntry>& heap, const BatchEntry& entry) {
    heap.push_back(entry);
    siftUpExpiry(heap, static_cast<int>(heap.size()) - 1);
}

// --- Manual Insertion Sort on Batches by Expiry Date ---
void insertionSortBatchesByExpiry(std::vector<BatchEntry>& list) {
    for (size_t i = 1; i < list.size(); ++i) {
        BatchEntry key = list[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && isEarlierExpiry(key, list[j])) {
            list[j + 1] = list[j];
            --j;
        }
        list[j + 1] = key;
    }
}

// --- Manual Binary Search (Lower Bound) for Expiry Date Cutoff ---
// Returns first index where list[idx].expiryDate >= cutoffDate
int lowerBoundExpiry(const std::vector<BatchEntry>& list, int cutoffDate) {
    int left = 0;
    int right = static_cast<int>(list.size());
    while (left < right) {
        int mid = left + (right - left) / 2;
        if (list[mid].expiryDate < cutoffDate) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
}

// --- Convert YYYYMMDD to absolute day count for accurate 30-day window ---
int dateToDays(int yyyymmdd) {
    int y = yyyymmdd / 10000;
    int m = (yyyymmdd / 100) % 100;
    int d = yyyymmdd % 100;
    if (m <= 2) {
        y -= 1;
        m += 12;
    }
    return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d;
}

void printBatchesForMedicine(const Medicine& med) {
    std::cout << "Medicine: " << med.name << " (ID: " << med.id
              << ", Total Stock: " << med.totalStock << ")\n";
    if (med.batches.empty()) {
        std::cout << "  No batches recorded.\n";
        return;
    }
    for (size_t i = 0; i < med.batches.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] Batch " << med.batches[i].batchId
                  << " | Qty: " << med.batches[i].quantity
                  << " | Expiry: " << med.batches[i].expiryDate << "\n";
    }
}

} // namespace

// ============================================================================
// [UC-06] Manual Stock Adjustment & Supplier Shipment Merge
// ============================================================================
void uc06_manageStockAndMergeShipment(PharmacyState& db) {
    if (db.medicines.empty()) {
        std::cout << "\n[UC-06] Inventory is empty.\n";
        return;
    }

    std::cout << "\n--- [UC-06] STOCK ADJUSTMENT & SHIPMENT MERGE ---\n"
              << "  1. Manual Stock Adjustment (Binary Search by ID)\n"
              << "  2. Merge Sorted Supplier Shipment (Two Pointers)\n"
              << "  0. Back\n";
    int choice = readInt("Choose: ");
    if (choice == 0) return;

    // Ensure db.medicines is sorted by ID before Binary Search / Two Pointers
    insertionSortMedicinesById(db.medicines);

    if (choice == 1) {
        int targetId = readInt("Enter Medicine ID to adjust: ");
        int idx = binarySearchMedicineById(db.medicines, targetId);
        if (idx == -1) {
            std::cout << "Medicine ID " << targetId << " not found.\n";
            return;
        }

        Medicine& med = db.medicines[idx];
        printBatchesForMedicine(med);

        std::cout << "Options: 1 = Adjust existing batch, 2 = Add new batch: ";
        int action = readInt("");
        if (action == 1) {
            if (med.batches.empty()) {
                std::cout << "No existing batches to adjust.\n";
                return;
            }
            int bNum = readInt("Select batch number: ");
            if (bNum < 1 || bNum > static_cast<int>(med.batches.size())) {
                std::cout << "Invalid batch number.\n";
                return;
            }
            int delta = readInt("Enter quantity change (+ to add, - to deduct): ");
            int updated = med.batches[bNum - 1].quantity + delta;
            if (updated < 0) updated = 0;
            med.batches[bNum - 1].quantity = updated;
            recomputeTotalStock(med);
            std::cout << "Updated batch " << med.batches[bNum - 1].batchId
                      << " -> Qty: " << updated
                      << " | New Total Stock: " << med.totalStock << "\n";
        } else if (action == 2) {
            Batch b;
            b.batchId = readLine("Enter Batch ID (e.g., B999): ");
            b.quantity = readInt("Enter Quantity: ");
            if (b.quantity < 0) b.quantity = 0;
            b.expiryDate = readInt("Enter Expiry Date (YYYYMMDD): ");
            med.batches.push_back(b);
            recomputeTotalStock(med);
            std::cout << "Batch added. New Total Stock: " << med.totalStock << "\n";
        } else {
            std::cout << "Invalid option.\n";
        }
    } else if (choice == 2) {
        int count = readInt("How many items are in the sorted supplier shipment? ");
        if (count <= 0) {
            std::cout << "No shipment items entered.\n";
            return;
        }

        std::vector<Medicine> shipment;
        for (int i = 0; i < count; ++i) {
            std::cout << "\nShipment Item #" << (i + 1) << ":\n";
            Medicine item;
            item.id = readInt("  Medicine ID: ");
            item.unitsSold = 0;

            Batch b;
            b.batchId = readLine("  Batch ID: ");
            b.quantity = readInt("  Quantity: ");
            if (b.quantity < 0) b.quantity = 0;
            b.expiryDate = readInt("  Expiry Date (YYYYMMDD): ");
            item.batches.push_back(b);
            item.totalStock = b.quantity;

            // Ask full details only if this ID is not already in catalog
            if (binarySearchMedicineById(db.medicines, item.id) == -1) {
                item.name = readLine("  New Medicine Name: ");
                item.genericName = readLine("  Generic Formula: ");
                item.category = readLine("  Category: ");
                item.price = readDouble("  Unit Price: ");
                item.supplierId = readInt("  Supplier ID: ");
            }
            shipment.push_back(item);
        }

        // Ensure shipment list is sorted by ID before Two-Pointer merge
        insertionSortMedicinesById(shipment);

        // Two-Pointers O(n + m) merge
        std::vector<Medicine> merged;
        size_t i = 0;
        size_t j = 0;
        bool addedNewMedicine = false;

        while (i < db.medicines.size() && j < shipment.size()) {
            if (db.medicines[i].id < shipment[j].id) {
                merged.push_back(db.medicines[i]);
                ++i;
            } else if (shipment[j].id < db.medicines[i].id) {
                merged.push_back(shipment[j]);
                addedNewMedicine = true;
                ++j;
            } else {
                Medicine updated = db.medicines[i];
                for (size_t k = 0; k < shipment[j].batches.size(); ++k) {
                    updated.batches.push_back(shipment[j].batches[k]);
                }
                recomputeTotalStock(updated);
                merged.push_back(updated);
                ++i;
                ++j;
            }
        }
        while (i < db.medicines.size()) {
            merged.push_back(db.medicines[i]);
            ++i;
        }
        while (j < shipment.size()) {
            merged.push_back(shipment[j]);
            addedNewMedicine = true;
            ++j;
        }

        db.medicines = merged;
        if (addedNewMedicine) {
            rebuildInitialTrees(db);
        }

        std::cout << "\nShipment merged successfully using Two Pointers! "
                  << "Catalog size: " << db.medicines.size() << " medicines.\n";
    } else {
        std::cout << "Invalid option.\n";
    }
}

// ============================================================================
// [UC-07] Real-Time Low-Stock Reorder Alert (Top-K)
// ============================================================================
void uc07_lowStockAlertTopK(const PharmacyState& db) {
    if (db.medicines.empty()) {
        std::cout << "\n[UC-07] No medicines in inventory.\n";
        return;
    }

    std::cout << "\n--- [UC-07] REAL-TIME LOW-STOCK REORDER ALERT ---\n";
    int k = readInt("Enter K (number of urgent low-stock items to show): ");
    if (k <= 0) {
        std::cout << "K must be at least 1.\n";
        return;
    }
    int n = static_cast<int>(db.medicines.size());
    if (k > n) k = n;

    // 1. Min-Heap Priority Queue approach: O(n log n) build + O(k log n) extract
    std::vector<StockNode> minHeap;
    for (int i = 0; i < n; ++i) {
        StockNode node;
        node.medIndex = i;
        node.totalStock = db.medicines[i].totalStock;
        node.id = db.medicines[i].id;
        pushStockHeap(minHeap, node);
    }

    const StockNode& mostUrgent = minHeap[0];
    std::cout << "\n[O(1) Min-Heap Peek] Most Urgent Low-Stock Item: "
              << db.medicines[mostUrgent.medIndex].name
              << " (ID: " << mostUrgent.id
              << ", Stock: " << mostUrgent.totalStock << ")\n";

    std::cout << "\nTop-" << k << " Urgent Reorders (via Min-Heap Priority Queue):\n";
    printMedicineHeader();
    for (int i = 0; i < k && !minHeap.empty(); ++i) {
        StockNode top = popStockHeap(minHeap);
        printMedicineRow(db.medicines[top.medIndex]);
    }

    // 2. Selection Sort (Top-K passes) approach: O(k * n)
    std::vector<StockNode> list;
    for (int i = 0; i < n; ++i) {
        StockNode node;
        node.medIndex = i;
        node.totalStock = db.medicines[i].totalStock;
        node.id = db.medicines[i].id;
        list.push_back(node);
    }

    for (int pass = 0; pass < k; ++pass) {
        int minIdx = pass;
        for (int j = pass + 1; j < n; ++j) {
            if (isHigherPriorityStock(list[j], list[minIdx])) {
                minIdx = j;
            }
        }
        if (minIdx != pass) {
            StockNode tmp = list[pass];
            list[pass] = list[minIdx];
            list[minIdx] = tmp;
        }
    }

    std::cout << "\nTop-" << k << " Urgent Reorders (via " << k
              << "-Pass Selection Sort):\n";
    printMedicineHeader();
    for (int i = 0; i < k; ++i) {
        printMedicineRow(db.medicines[list[i].medIndex]);
    }
}

// ============================================================================
// [UC-08] Track Expiry Dates, Quarantine & 30-Day Spike
// ============================================================================
void uc08_trackExpiryAndClearanceSpike(PharmacyState& db) {
    std::vector<BatchEntry> allBatches;
    std::vector<BatchEntry> expiryHeap;

    for (size_t i = 0; i < db.medicines.size(); ++i) {
        const Medicine& med = db.medicines[i];
        for (size_t j = 0; j < med.batches.size(); ++j) {
            if (med.batches[j].quantity <= 0) continue;
            BatchEntry entry;
            entry.medIndex = static_cast<int>(i);
            entry.medId = med.id;
            entry.medName = med.name;
            entry.batchId = med.batches[j].batchId;
            entry.quantity = med.batches[j].quantity;
            entry.expiryDate = med.batches[j].expiryDate;
            allBatches.push_back(entry);
            pushExpiryHeap(expiryHeap, entry);
        }
    }

    if (allBatches.empty()) {
        std::cout << "\n[UC-08] No active batches with stock > 0.\n";
        return;
    }

    std::cout << "\n--- [UC-08] EXPIRY TRACKING, QUARANTINE & 30-DAY SPIKE ---\n";

    // 1. O(1) Min-Heap Peek
    const BatchEntry& earliest = expiryHeap[0];
    std::cout << "[Min-Heap Peek] Earliest-Expiring Batch: "
              << earliest.medName << " | Batch " << earliest.batchId
              << " | Qty: " << earliest.quantity
              << " | Expiry: " << earliest.expiryDate << "\n";

    // 2. Sort by expiryDate + Binary Search Cutoff
    insertionSortBatchesByExpiry(allBatches);

    int today = getTodayDateYYYYMMDD();
    std::cout << "Default Today's Date: " << today << "\n";
    int customDate = readInt("Enter cutoff date YYYYMMDD (or 0 to use today): ");
    int cutoffDate = (customDate > 0) ? customDate : today;

    int cutoffIdx = lowerBoundExpiry(allBatches, cutoffDate);

    std::cout << "\n--- QUARANTINED / EXPIRED BATCHES (Expiry < " << cutoffDate << ") ---\n";
    if (cutoffIdx == 0) {
        std::cout << "  None! All active batches are valid.\n";
    } else {
        int expiredUnits = 0;
        for (int i = 0; i < cutoffIdx; ++i) {
            std::cout << "  - " << allBatches[i].medName
                      << " (ID: " << allBatches[i].medId << ")"
                      << " | Batch " << allBatches[i].batchId
                      << " | Qty: " << allBatches[i].quantity
                      << " | Expired: " << allBatches[i].expiryDate << "\n";
            expiredUnits += allBatches[i].quantity;
        }
        std::cout << "Total Expired: " << cutoffIdx << " batch(es), "
                  << expiredUnits << " unit(s).\n";

        int removeChoice = readInt("Remove/clear expired batches from active stock? (1 = Yes, 0 = No): ");
        if (removeChoice == 1) {
            int removedCount = 0;
            for (size_t i = 0; i < db.medicines.size(); ++i) {
                std::vector<Batch> kept;
                for (size_t j = 0; j < db.medicines[i].batches.size(); ++j) {
                    if (db.medicines[i].batches[j].expiryDate < cutoffDate) {
                        ++removedCount;
                    } else {
                        kept.push_back(db.medicines[i].batches[j]);
                    }
                }
                db.medicines[i].batches = kept;
                recomputeTotalStock(db.medicines[i]);
            }
            std::cout << "Cleared " << removedCount << " expired batch(es) and updated totalStock.\n";
        }
    }

    // 3. Variable-Size Sliding Window (30-Day Clearance Spike) on valid batches
    int n = static_cast<int>(allBatches.size());
    if (cutoffIdx >= n) {
        std::cout << "\nNo upcoming valid batches to analyze for 30-day spike.\n";
        return;
    }

    int left = cutoffIdx;
    int currentUnits = 0;
    int maxUnits = 0;
    int bestLeft = cutoffIdx;
    int bestRight = cutoffIdx;

    for (int right = cutoffIdx; right < n; ++right) {
        currentUnits += allBatches[right].quantity;

        while (left <= right &&
               dateToDays(allBatches[right].expiryDate) - dateToDays(allBatches[left].expiryDate) > 30) {
            currentUnits -= allBatches[left].quantity;
            ++left;
        }

        if (currentUnits > maxUnits) {
            maxUnits = currentUnits;
            bestLeft = left;
            bestRight = right;
        }
    }

    std::cout << "\n--- 30-DAY EXPIRY CLEARANCE SPIKE (Sliding Window) ---\n";
    std::cout << "Peak 30-Day Window: " << allBatches[bestLeft].expiryDate
              << " to " << allBatches[bestRight].expiryDate << "\n"
              << "Batches in Window: " << (bestRight - bestLeft + 1)
              << " | Total Expiring Units: " << maxUnits << "\n";
    for (int i = bestLeft; i <= bestRight; ++i) {
        std::cout << "  * " << allBatches[i].medName
                  << " | Batch " << allBatches[i].batchId
                  << " | Qty: " << allBatches[i].quantity
                  << " | Expiry: " << allBatches[i].expiryDate << "\n";
    }
}
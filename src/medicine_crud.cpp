#include "../include/Pharmacy.h"
#include <iostream>
#include <string>

// ============================================================================
// File Owner: hannadesalegn7-pixel
// Issues: #14 [UC-01], #15 [UC-02], #16 [UC-03]
// ============================================================================

namespace {

// --- Manual BST Helper Functions (Ordered by medName) ---

MedBSTNode* bstInsertMed(MedBSTNode* root, int medId, const std::string& name) {
    if (root == nullptr) {
        return new MedBSTNode(medId, name);
    }
    if (name < root->medName) {
        root->left = bstInsertMed(root->left, medId, name);
    } else {
        root->right = bstInsertMed(root->right, medId, name);
    }
    return root;
}

MedBSTNode* bstSearchByName(MedBSTNode* root, const std::string& name) {
    MedBSTNode* curr = root;
    while (curr != nullptr) {
        if (curr->medName == name) {
            return curr;
        } else if (name < curr->medName) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return nullptr;
}

MedBSTNode* findMinBSTNode(MedBSTNode* node) {
    MedBSTNode* curr = node;
    while (curr != nullptr && curr->left != nullptr) {
        curr = curr->left;
    }
    return curr;
}

MedBSTNode* bstDeleteMed(MedBSTNode* root, const std::string& name, int medId) {
    if (root == nullptr) {
        return nullptr;
    }

    if (name < root->medName) {
        root->left = bstDeleteMed(root->left, name, medId);
    } else if (name > root->medName) {
        root->right = bstDeleteMed(root->right, name, medId);
    } else {
        // Name matches; verify ID in case of duplicate names
        if (root->medId != medId) {
            root->right = bstDeleteMed(root->right, name, medId);
            return root;
        }

        // Case 1: Leaf node (no children)
        if (root->left == nullptr && root->right == nullptr) {
            delete root;
            return nullptr;
        }
        // Case 2: Single child
        if (root->left == nullptr) {
            MedBSTNode* temp = root->right;
            delete root;
            return temp;
        }
        if (root->right == nullptr) {
            MedBSTNode* temp = root->left;
            delete root;
            return temp;
        }
        // Case 3: Two children -> replace with In-Order Successor
        MedBSTNode* successor = findMinBSTNode(root->right);
        root->medId = successor->medId;
        root->medName = successor->medName;
        root->right = bstDeleteMed(root->right, successor->medName, successor->medId);
    }
    return root;
}

// --- Manual Insertion Sort & Binary Search Helpers on db.medicines ---

// Keeps db.medicines sorted alphabetically by name
void insertionSortMedicinesByName(std::vector<Medicine>& meds) {
    int n = static_cast<int>(meds.size());
    for (int i = 1; i < n; ++i) {
        Medicine key = meds[i];
        int j = i - 1;
        while (j >= 0 && meds[j].name > key.name) {
            meds[j + 1] = meds[j];
            --j;
        }
        meds[j + 1] = key;
    }
}

// Binary Search on db.medicines sorted by name
int binarySearchMedicineByName(const std::vector<Medicine>& meds, const std::string& targetName) {
    int left = 0;
    int right = static_cast<int>(meds.size()) - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (meds[mid].name == targetName) {
            return mid;
        } else if (meds[mid].name < targetName) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

// Binary Search by ID on an ID-sorted index map (no std::sort used)
int binarySearchMedicineById(const std::vector<Medicine>& meds, int targetId) {
    int n = static_cast<int>(meds.size());
    if (n == 0) return -1;

    std::vector<int> idx(n);
    for (int i = 0; i < n; ++i) idx[i] = i;

    for (int i = 1; i < n; ++i) {
        int keyIdx = idx[i];
        int j = i - 1;
        while (j >= 0 && meds[idx[j]].id > meds[keyIdx].id) {
            idx[j + 1] = idx[j];
            --j;
        }
        idx[j + 1] = keyIdx;
    }

    int left = 0;
    int right = n - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        int actualIndex = idx[mid];
        if (meds[actualIndex].id == targetId) {
            return actualIndex;
        } else if (meds[actualIndex].id < targetId) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

// Helper to locate a medicine either by ID or Name using Binary Search / BST Search
int locateMedicine(PharmacyState& db) {
    std::cout << "Search by:\n  1. Medicine ID (Binary Search)\n  2. Medicine Name (BST & Binary Search)\n";
    int choice = readInt("Choose option (1 or 2): ");

    if (choice == 1) {
        int id = readInt("Enter Medicine ID: ");
        return binarySearchMedicineById(db.medicines, id);
    } else if (choice == 2) {
        std::string name = readLine("Enter exact Medicine Name: ");
        insertionSortMedicinesByName(db.medicines);
        MedBSTNode* foundNode = bstSearchByName(db.medBSTRoot, name);
        if (foundNode != nullptr) {
            int idx = binarySearchMedicineByName(db.medicines, name);
            if (idx != -1) return idx;
            return findMedicineIndexByIdLinear(db, foundNode->medId);
        }
        return binarySearchMedicineByName(db.medicines, name);
    }
    return -1;
}

} // namespace

// ============================================================================
// UC-01: Add New Medicine Record
// ============================================================================
void uc01_addMedicine(PharmacyState& db) {
    std::cout << "\n=== [UC-01] Add New Medicine Record ===\n";

    int id = readInt("Enter Medicine ID: ");
    if (binarySearchMedicineById(db.medicines, id) != -1) {
        std::cout << "[Error] Medicine with ID " << id << " already exists!\n";
        return;
    }

    std::string name = readLine("Enter Brand Name: ");
    if (name.empty()) {
        std::cout << "[Error] Medicine name cannot be empty.\n";
        return;
    }

    std::string genericName = readLine("Enter Generic Formula: ");
    std::string category = readLine("Enter Category (e.g., Painkillers, Antibiotics, Vitamins): ");
    double price = readDouble("Enter Unit Price: ");
    int supplierId = readInt("Enter Supplier ID: ");

    std::string batchId = readLine("Enter Initial Batch ID (e.g., B101): ");
    int qty = readInt("Enter Initial Batch Quantity: ");
    int expiry = readInt("Enter Expiration Date (YYYYMMDD): ");

    Medicine newMed;
    newMed.id = id;
    newMed.name = name;
    newMed.genericName = genericName;
    newMed.category = category;
    newMed.price = price;
    newMed.supplierId = supplierId;
    newMed.unitsSold = 0;

    if (qty > 0) {
        Batch b;
        b.batchId = batchId.empty() ? "B001" : batchId;
        b.quantity = qty;
        b.expiryDate = expiry;
        newMed.batches.push_back(b);
    }
    recomputeTotalStock(newMed);

    // 1. Insert into Binary Search Tree (ordered by name)
    db.medBSTRoot = bstInsertMed(db.medBSTRoot, newMed.id, newMed.name);

    // 2. Append to vector and position cleanly using Insertion Sort
    db.medicines.push_back(newMed);
    insertionSortMedicinesByName(db.medicines);

    // 3. Keep Category Tree in sync
    rebuildInitialTrees(db);

    std::cout << "\n[Success] Medicine '" << newMed.name << "' added and sorted into inventory!\n";
    printMedicineHeader();
    printMedicineRow(newMed);
}

// ============================================================================
// UC-02: Update Medicine Record
// ============================================================================
void uc02_updateMedicine(PharmacyState& db) {
    std::cout << "\n=== [UC-02] Update Medicine Record ===\n";
    if (db.medicines.empty()) {
        std::cout << "[Info] Inventory is empty.\n";
        return;
    }

    int idx = locateMedicine(db);
    if (idx == -1) {
        std::cout << "[Error] Medicine not found.\n";
        return;
    }

    Medicine& med = db.medicines[idx];
    std::cout << "\nCurrent Record:\n";
    printMedicineHeader();
    printMedicineRow(med);

    std::cout << "\nWhich field do you want to update?\n";
    std::cout << "  1. Brand Name\n";
    std::cout << "  2. Generic Formula\n";
    std::cout << "  3. Category\n";
    std::cout << "  4. Unit Price\n";
    std::cout << "  5. Supplier ID\n";
    int field = readInt("Enter choice (1-5): ");

    std::string oldName = med.name;
    bool nameChanged = false;

    if (field == 1) {
        std::string newName = readLine("Enter New Brand Name: ");
        if (!newName.empty() && newName != oldName) {
            med.name = newName;
            nameChanged = true;
        }
    } else if (field == 2) {
        med.genericName = readLine("Enter New Generic Formula: ");
    } else if (field == 3) {
        med.category = readLine("Enter New Category: ");
    } else if (field == 4) {
        med.price = readDouble("Enter New Unit Price: ");
    } else if (field == 5) {
        med.supplierId = readInt("Enter New Supplier ID: ");
    } else {
        std::cout << "[Error] Invalid choice.\n";
        return;
    }

    // Update BST if name changed
    if (nameChanged) {
        db.medBSTRoot = bstDeleteMed(db.medBSTRoot, oldName, med.id);
        db.medBSTRoot = bstInsertMed(db.medBSTRoot, med.id, med.name);
    }

    // Re-position updated record via Insertion Sort
    insertionSortMedicinesByName(db.medicines);
    rebuildInitialTrees(db);

    std::cout << "\n[Success] Medicine record updated!\n";
    int updatedIdx = binarySearchMedicineById(db.medicines, med.id);
    if (updatedIdx != -1) {
        printMedicineHeader();
        printMedicineRow(db.medicines[updatedIdx]);
    }
}

// ============================================================================
// UC-03: Delete Medicine Record
// ============================================================================
void uc03_deleteMedicine(PharmacyState& db) {
std::cout << "\n=== [UC-03] Delete Medicine Record ===\n";
if (db.medicines.empty()) {
std::cout << "[Info] Inventory is empty.\n";
return;
}
int idx = locateMedicine(db);
if (idx == -1) {
std::cout << "[Error] Medicine not found.\n";
return;
}
Medicine target = db.medicines[idx];
std::cout << "\nMedicine to Delete:\n";
printMedicineHeader();
printMedicineRow(target);
std::string confirm = readLine("\nAre you sure you want to permanently delete this medicine? (y/n): ");
if (confirm != "y" && confirm != "Y") {
std::cout << "[Cancelled] Deletion aborted.\n";
return;
}
// 1. Delete node from Binary Search Tree (handles leaf, 1-child, 2-child successor)
db.medBSTRoot = bstDeleteMed(db.medBSTRoot, target.name, target.id);
// 2. Remove cleanly from db.medicines while preserving sorted order
for (size_t i = static_cast<size_t>(idx); i + 1 < db.medicines.size(); ++i) {
db.medicines[i] = db.medicines[i + 1];
}
db.medicines.pop_back();
// 3. Keep Category Tree in sync
rebuildInitialTrees(db);
std::cout << "\n[Success] Medicine '" << target.name << "' (ID: " << target.id << ") deleted.\n";
}
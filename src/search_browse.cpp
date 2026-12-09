#include "../include/Pharmacy.h"
#include <iostream>
#include <vector>
#include <string>
#include <cctype>

namespace {

// Convert medicine names to lowercase
std::string normalizeName(const std::string& name) {
    std::string result = name;

    for (size_t i = 0; i < result.length(); i++) {
        result[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(result[i]))
        );
    }

    return result;
}

// Merge Sort implementation
template <typename Compare>
void mergeSortHelper(
    std::vector<Medicine>& medicines,
    std::vector<Medicine>& temp,
    size_t left,
    size_t right,
    Compare compare
) {
    if (right - left <= 1) {
        return;
    }

    size_t mid = left + (right - left) / 2;

    mergeSortHelper(medicines, temp, left, mid, compare);
    mergeSortHelper(medicines, temp, mid, right, compare);

    size_t i = left;
    size_t j = mid;
    size_t k = left;

    while (i < mid && j < right) {
        if (compare(medicines[i], medicines[j])) {
            temp[k++] = medicines[i++];
        }
        else {
            temp[k++] = medicines[j++];
        }
    }

    while (i < mid) {
        temp[k++] = medicines[i++];
    }

    while (j < right) {
        temp[k++] = medicines[j++];
    }

    for (size_t x = left; x < right; x++) {
        medicines[x] = temp[x];
    }
}

template <typename Compare>
void mergeSortMedicines(
    std::vector<Medicine>& medicines,
    Compare compare
) {
    if (medicines.size() < 2) {
        return;
    }

    std::vector<Medicine> temp(medicines.size());

    mergeSortHelper(
        medicines, temp, 0, medicines.size(), compare
    );
}

// Binary Search by ID
int binarySearchById(
    const std::vector<Medicine>& medicines,
    int target
) {
    int left = 0;
    int right = static_cast<int>(medicines.size()) - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;

        if (medicines[mid].id == target) {
            return mid;
        }

        if (medicines[mid].id < target) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }

    return -1;
}

// Binary Search by exact medicine name
int binarySearchByName(
    const std::vector<Medicine>& medicines,
    const std::string& target
) {
    int left = 0;
    int right = static_cast<int>(medicines.size()) - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;

        std::string current = normalizeName(medicines[mid].name);

        if (current == target) {
            return mid;
        }

        if (current < target) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }

    return -1;
}

// First medicine whose price is >= target
size_t lowerBoundPrice(
    const std::vector<Medicine>& medicines,
    double target
) {
    size_t left = 0;
    size_t right = medicines.size();

    while (left < right) {
        size_t mid = left + (right - left) / 2;

        if (medicines[mid].price < target) {
            left = mid + 1;
        }
        else {
            right = mid;
        }
    }

    return left;
}

// First medicine whose price is > target
size_t upperBoundPrice(
    const std::vector<Medicine>& medicines,
    double target
) {
    size_t left = 0;
    size_t right = medicines.size();

    while (left < right) {
        size_t mid = left + (right - left) / 2;

        if (medicines[mid].price <= target) {
            left = mid + 1;
        }
        else {
            right = mid;
        }
    }

    return left;
}

}

void uc04_searchAndFilterMedicines(const PharmacyState& db) {

    if (db.medicines.empty()) {
        std::cout << "\nNo medicines available.\n";
        return;
    }

    while (true) {

        std::cout << "\n========== MEDICINE SEARCH ==========\n";
        std::cout << "1. Search Medicine by ID\n";
        std::cout << "2. Search Medicine by Name\n";
        std::cout << "3. Filter Medicine by Price Range\n";
        std::cout << "0. Back\n";

        int choice = readInt("Choose: ");

        if (choice == 0) {
            return;
        }

        // OPTION 1: SEARCH BY ID
        if (choice == 1) {

            std::vector<Medicine> medicines = db.medicines;

            mergeSortMedicines(
                medicines,
                [](const Medicine& a, const Medicine& b) {
                    return a.id < b.id;
                }
            );

            int id = readInt("Enter Medicine ID: ");

            int index = binarySearchById(medicines, id);

            if (index != -1) {
                std::cout << "\nMedicine Found!\n";

                printMedicineHeader();
                printMedicineRow(medicines[index]);
            }
            else {
                std::cout << "\nMedicine not found.\n";
            }
        }

        // OPTION 2: SEARCH BY NAME
        else if (choice == 2) {

            std::vector<Medicine> medicines = db.medicines;

            mergeSortMedicines(
                medicines,
                [](const Medicine& a, const Medicine& b) {
                    return normalizeName(a.name) <
                           normalizeName(b.name);
                }
            );

            std::string name = normalizeName(
                readLine("Enter Medicine Name: ")
            );

            int index = binarySearchByName(medicines, name);

            if (index != -1) {
                std::cout << "\nMedicine Found!\n";

                printMedicineHeader();
                printMedicineRow(medicines[index]);
            }
            else {
                std::cout << "\nMedicine not found.\n";
            }
        }

        // OPTION 3: PRICE RANGE FILTER
        else if (choice == 3) {

            double minPrice = readDouble("Enter Minimum Price: ");
            double maxPrice = readDouble("Enter Maximum Price: ");

            if (minPrice < 0 || maxPrice < 0 ||
                minPrice > maxPrice) {

                std::cout << "\nInvalid price range.\n";
                continue;
            }

            std::vector<Medicine> medicines = db.medicines;

            mergeSortMedicines(
                medicines,
                [](const Medicine& a, const Medicine& b) {
                    return a.price < b.price;
                }
            );

            size_t first = lowerBoundPrice(medicines, minPrice);
            size_t last = upperBoundPrice(medicines, maxPrice);

            if (first == last) {
                std::cout << "\nNo medicines found in this price range.\n";
            }
            else {
                std::cout << "\nMedicines within your price range:\n";

                printMedicineHeader();

                for (size_t i = first; i < last; i++) {
                    printMedicineRow(medicines[i]);
                }

                std::cout << "\nTotal medicines found: "
                          << last - first << "\n";
            }
        }

        else {
            std::cout << "\nInvalid option. Try again.\n";
        }
    }
}

namespace {

// ======================================================
// UC-05: BST IN-ORDER TRAVERSAL
// ======================================================

void printCatalogInOrder(
    const MedBSTNode* node,
    const PharmacyState& db,
    int& count
) {
    if (node == nullptr) {
        return;
    }

    // Visit left subtree
    printCatalogInOrder(node->left, db, count);

    // Visit current medicine
    int index = findMedicineIndexByIdLinear(db, node->medId);

    if (index != -1) {
        printMedicineRow(db.medicines[index]);
        count++;
    }

    // Visit right subtree
    printCatalogInOrder(node->right, db, count);
}


// ======================================================
// UC-05: DISPLAY CATEGORIES USING DFS
// ======================================================

void displayCategoriesDFS(
    const CategoryNode* node,
    std::vector<const CategoryNode*>& categories,
    int depth
) {
    if (node == nullptr) {
        return;
    }

    // Save category for user selection
    categories.push_back(node);

    // Display category with indentation
    std::cout << std::string(depth * 2, ' ')
              << categories.size() << ". "
              << node->categoryName << "\n";

    // Visit all child categories
    for (size_t i = 0; i < node->children.size(); i++) {

        displayCategoriesDFS(
            node->children[i],
            categories,
            depth + 1
        );
    }
}


// ======================================================
// UC-05: PRINT MEDICINES UNDER A CATEGORY USING DFS
// ======================================================

void printMedicinesUnderCategoryDFS(
    const CategoryNode* node,
    const PharmacyState& db,
    int& count
) {
    if (node == nullptr) {
        return;
    }

    // Print medicines directly belonging to this category
    for (size_t i = 0; i < node->medicineIds.size(); i++) {

        int index = findMedicineIndexByIdLinear(
            db,
            node->medicineIds[i]
        );

        if (index != -1) {

            printMedicineRow(db.medicines[index]);

            count++;
        }
    }

    // Visit child categories recursively
    for (size_t i = 0; i < node->children.size(); i++) {

        printMedicinesUnderCategoryDFS(
            node->children[i],
            db,
            count
        );
    }
}

}

void uc05_browseAlphabeticalAndCategory(const PharmacyState& db) {

    if (db.medicines.empty()) {

        std::cout << "\nNo medicines available.\n";

        return;
    }

    while (true) {

        std::cout << "\n========================================\n";
        std::cout << "       ALPHABETICAL & CATEGORY BROWSER\n";
        std::cout << "========================================\n";

        std::cout << "1. Display Alphabetical Catalog (A-Z)\n";
        std::cout << "2. Browse Medical Categories\n";
        std::cout << "0. Back\n";

        int choice = readInt("Choose: ");

        if (choice == 0) {
            return;
        }

        // =====================================
        // OPTION 1: ALPHABETICAL CATALOG
        // =====================================

        if (choice == 1) {

            if (db.medBSTRoot == nullptr) {

                std::cout << "\nMedicine BST is empty.\n";

                continue;
            }

            std::cout << "\n========== MEDICINE CATALOG (A-Z) ==========\n";

            printMedicineHeader();

            int count = 0;

            // BST In-Order Traversal
            printCatalogInOrder(
                db.medBSTRoot,
                db,
                count
            );

            std::cout << "\nTotal medicines: " << count << "\n";
        }

        // =====================================
        // OPTION 2: CATEGORY BROWSER
        // =====================================

        else if (choice == 2) {

            if (db.categoryRoot == nullptr) {

                std::cout << "\nCategory tree is empty.\n";

                continue;
            }

            std::vector<const CategoryNode*> categories;

            std::cout << "\n========== MEDICAL CATEGORIES ==========\n";

            // Display all categories using DFS
            displayCategoriesDFS(
                db.categoryRoot,
                categories,
                0
            );

            int categoryChoice = readInt(
                "\nSelect a category (0 to cancel): "
            );

            if (categoryChoice == 0) {
                continue;
            }

            if (categoryChoice < 1 ||
                categoryChoice > static_cast<int>(categories.size())) {

                std::cout << "\nInvalid category selection.\n";

                continue;
            }

            // Get selected category
            const CategoryNode* selectedCategory =
                categories[categoryChoice - 1];

            std::cout << "\n========== "
                      << selectedCategory->categoryName
                      << " ==========\n";

            printMedicineHeader();

            int count = 0;

            // Display all medicines under selected category
            // using DFS
            printMedicinesUnderCategoryDFS(
                selectedCategory,
                db,
                count
            );

            if (count == 0) {

                std::cout << "\nNo medicines found in this category.\n";

            }
            else {

                std::cout << "\nTotal medicines found: "
                          << count << "\n";

            }
        }

        else {

            std::cout << "\nInvalid option. Try again.\n";

        }
    }
}

namespace {

// Normalize medicine names for case-insensitive matching
std::string uc11NormalizeName(const std::string& name) {

    size_t start = 0;
    size_t end = name.length();

    while (start < end &&
           std::isspace(static_cast<unsigned char>(name[start]))) {
        start++;
    }

    while (end > start &&
           std::isspace(static_cast<unsigned char>(name[end - 1]))) {
        end--;
    }

    std::string result = name.substr(start, end - start);

    for (size_t i = 0; i < result.length(); i++) {
        result[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(result[i]))
        );
    }

    return result;
}


// Calculate usable stock, excluding expired batches
int uc11AvailableStock(const Medicine& med, int today) {

    int available = 0;

    for (size_t i = 0; i < med.batches.size(); i++) {

        if (med.batches[i].quantity > 0 &&
            med.batches[i].expiryDate >= today) {

            available += med.batches[i].quantity;
        }
    }

    return available;
}


// Identify eligible categories for the project demonstration
bool uc11IsOTCCandidate(const Medicine& med) {

    return med.category == "Painkillers" ||
           med.category == "Cold & Flu" ||
           med.category == "Digestive" ||
           med.category == "Vitamins";
}


// Convert prices into cents to avoid floating-point comparison issues
long long uc11ToCents(double price) {

    return static_cast<long long>(price * 100.0 + 0.5);
}


// Generic Merge Sort used to prepare the two sorted lists
template <typename T, typename Compare>
void uc11MergeSortRange(
    std::vector<T>& data,
    std::vector<T>& temp,
    size_t left,
    size_t right,
    Compare compare
) {

    if (right - left <= 1) {
        return;
    }

    size_t mid = left + (right - left) / 2;

    uc11MergeSortRange(data, temp, left, mid, compare);
    uc11MergeSortRange(data, temp, mid, right, compare);

    size_t i = left;
    size_t j = mid;
    size_t k = left;

    while (i < mid && j < right) {

        if (compare(data[i], data[j])) {
            temp[k++] = data[i++];
        }
        else {
            temp[k++] = data[j++];
        }
    }

    while (i < mid) {
        temp[k++] = data[i++];
    }

    while (j < right) {
        temp[k++] = data[j++];
    }

    for (size_t x = left; x < right; x++) {
        data[x] = temp[x];
    }
}


template <typename T, typename Compare>
void uc11MergeSort(
    std::vector<T>& data,
    Compare compare
) {

    if (data.size() < 2) {
        return;
    }

    std::vector<T> temp(data.size());

    uc11MergeSortRange(
        data, temp, 0, data.size(), compare
    );
}

}

void uc11_budgetComboAndRxCheck(const PharmacyState& db) {

    if (db.medicines.empty()) {
        std::cout << "\nNo medicines available.\n";
        return;
    }

    while (true) {

        std::cout << "\n========================================\n";
        std::cout << "       BUDGET COMBO & PRESCRIPTION\n";
        std::cout << "========================================\n";

        std::cout << "1. Find Best 2-Item Budget Combo\n";
        std::cout << "2. Check Prescription Stock\n";
        std::cout << "0. Back\n";

        int choice = readInt("Choose: ");

        if (choice == 0) {
            return;
        }


        // =====================================================
        // OPTION 1: TWO ITEM BUDGET COMBO
        // =====================================================

        if (choice == 1) {

            double budget = readDouble("Enter Customer Budget: ");

            if (budget < 0) {
                std::cout << "\nInvalid budget.\n";
                continue;
            }

            int today = getTodayDateYYYYMMDD();

            std::vector<Medicine> candidates;

            // Select eligible medicines with usable stock
            for (size_t i = 0; i < db.medicines.size(); i++) {

                const Medicine& med = db.medicines[i];

                if (uc11IsOTCCandidate(med) &&
                    uc11AvailableStock(med, today) > 0) {

                    candidates.push_back(med);
                }
            }

            if (candidates.size() < 2) {

                std::cout << "\nNot enough eligible medicines in stock.\n";
                continue;
            }

            // Sort medicines by price using Merge Sort
            uc11MergeSort(
                candidates,
                [](const Medicine& a, const Medicine& b) {

                    if (a.price != b.price) {
                        return a.price < b.price;
                    }

                    return a.id < b.id;
                }
            );

            long long budgetCents = uc11ToCents(budget);

            size_t left = 0;
            size_t right = candidates.size() - 1;

            bool found = false;

            long long bestTotal = -1;

            size_t bestLeft = 0;
            size_t bestRight = 0;

            // TWO POINTERS ALGORITHM
            while (left < right) {

                long long total =
                    uc11ToCents(candidates[left].price) +
                    uc11ToCents(candidates[right].price);

                if (total <= budgetCents) {

                    if (total > bestTotal) {

                        bestTotal = total;

                        bestLeft = left;
                        bestRight = right;

                        found = true;
                    }

                    // Try a more expensive combination
                    left++;
                }
                else {

                    // Combination exceeds budget
                    right--;
                }
            }

            if (!found) {

                std::cout << "\nNo two-item combination fits your budget.\n";

            }
            else {

                std::cout << "\n========== BEST BUDGET COMBO ==========\n";

                std::cout << "Medicine 1: "
                          << candidates[bestLeft].name
                          << " - $"
                          << candidates[bestLeft].price
                          << "\n";

                std::cout << "Medicine 2: "
                          << candidates[bestRight].name
                          << " - $"
                          << candidates[bestRight].price
                          << "\n";

                std::cout << "---------------------------------------\n";

                std::cout << "Total Price: $"
                          << bestTotal / 100.0
                          << "\n";

                std::cout << "Customer Budget: $"
                          << budget
                          << "\n";

                std::cout << "Remaining Budget: $"
                          << (budgetCents - bestTotal) / 100.0
                          << "\n";

            }
        }


        // =====================================================
        // OPTION 2: PRESCRIPTION STOCK CHECK
        // =====================================================

        else if (choice == 2) {

            int count = readInt(
                "How many medicines are in the prescription? "
            );

            if (count <= 0) {

                std::cout << "\nInvalid prescription size.\n";
                continue;
            }

            std::vector<std::string> prescription;

            // Read prescription medicine names
            for (int i = 0; i < count; i++) {

                std::string name = uc11NormalizeName(
                    readLine(
                        "Enter medicine " +
                        std::to_string(i + 1) + ": "
                    )
                );

                if (!name.empty()) {
                    prescription.push_back(name);
                }
                else {
                    std::cout << "Empty name skipped.\n";
                }
            }

            if (prescription.empty()) {

                std::cout << "\nNo valid prescription items entered.\n";
                continue;
            }

            // Sort prescription names alphabetically
            uc11MergeSort(
                prescription,
                [](const std::string& a, const std::string& b) {
                    return a < b;
                }
            );

            // Remove duplicate requested names
            std::vector<std::string> uniquePrescription;

            for (size_t i = 0; i < prescription.size(); i++) {

                if (uniquePrescription.empty() ||
                    uniquePrescription.back() != prescription[i]) {

                    uniquePrescription.push_back(prescription[i]);
                }
            }

            // Copy and sort pharmacy inventory by medicine name
            std::vector<Medicine> inventory = db.medicines;

            uc11MergeSort(
                inventory,
                [](const Medicine& a, const Medicine& b) {

                    std::string nameA =
                        uc11NormalizeName(a.name);

                    std::string nameB =
                        uc11NormalizeName(b.name);

                    if (nameA != nameB) {
                        return nameA < nameB;
                    }

                    return a.id < b.id;
                }
            );

            std::vector<std::string> available;
            std::vector<std::string> outOfStock;
            std::vector<std::string> missing;

            size_t i = 0;
            size_t j = 0;

            int today = getTodayDateYYYYMMDD();

            // TWO POINTERS: MATCH PRESCRIPTION WITH INVENTORY
            while (i < uniquePrescription.size()) {

                std::string requested = uniquePrescription[i];

                // Move inventory pointer until names match
                while (j < inventory.size() &&
                       uc11NormalizeName(inventory[j].name) < requested) {

                    j++;
                }

                // Medicine found in inventory
                if (j < inventory.size() &&
                    uc11NormalizeName(inventory[j].name) == requested) {

                    int stock = uc11AvailableStock(
                        inventory[j], today
                    );

                    if (stock > 0) {

                        available.push_back(
                            inventory[j].name +
                            " (Stock: " +
                            std::to_string(stock) + ")"
                        );

                    }
                    else {

                        outOfStock.push_back(
                            inventory[j].name
                        );

                    }

                    j++;
                }

                // Medicine does not exist in inventory
                else {

                    missing.push_back(requested);

                }

                i++;
            }

            // Display available medicines
            std::cout << "\n========== PRESCRIPTION RESULTS ==========\n";

            std::cout << "\nAVAILABLE MEDICINES:\n";

            if (available.empty()) {

                std::cout << "None\n";

            }
            else {

                for (size_t k = 0; k < available.size(); k++) {

                    std::cout << "- " << available[k] << "\n";

                }
            }

            // Display out-of-stock medicines
            std::cout << "\nOUT OF STOCK:\n";

            if (outOfStock.empty()) {

                std::cout << "None\n";

            }
            else {

                for (size_t k = 0; k < outOfStock.size(); k++) {

                    std::cout << "- " << outOfStock[k] << "\n";

                }
            }

            // Display missing medicines
            std::cout << "\nMISSING FROM INVENTORY:\n";

            if (missing.empty()) {

                std::cout << "None\n";

            }
            else {

                for (size_t k = 0; k < missing.size(); k++) {

                    std::cout << "- " << missing[k] << "\n";

                }
            }

            std::cout << "\nPrescription items checked: "
                      << uniquePrescription.size() << "\n";
        }


        else {

            std::cout << "\nInvalid option. Try again.\n";

        }
    }
}
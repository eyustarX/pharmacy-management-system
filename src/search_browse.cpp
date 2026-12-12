#include "../include/Pharmacy.h"
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
namespace {
string toLowerCase(string text) {
    int start = 0;
    int end = text.length();

    while (start < end && (text[start] == ' ' || text[start] == '\t')) {
        start++;
    }
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) {
        end--;
    }
    string result = text.substr(start, end - start);
    int len = result.length();
    for (int i = 0; i < len; i++) {
        result[i] = tolower((unsigned char)result[i]);
    }
    return result;
}

//sort medicines by ID
void sortById(vector<Medicine>& meds) {
    int n = meds.size();
    for (int i = 1; i < n; i++) {
        Medicine key = meds[i];
        int j = i - 1;

        while (j >= 0 && meds[j].id > key.id) {
            meds[j + 1] = meds[j];
            j--;
        }
        meds[j + 1] = key;
    }
}

//sort medicines alphabetically by name
void sortByName(vector<Medicine>& meds) {
    int n = meds.size();
    for (int i = 1; i < n; i++) {
        Medicine key = meds[i];
        string keyName = toLowerCase(key.name);
        int j = i - 1;

        while (j >= 0 && toLowerCase(meds[j].name) > keyName) {
            meds[j + 1] = meds[j];
            j--;
        }
        meds[j + 1] = key;
    }
}

//sort medicines by price
void sortByPrice(vector<Medicine>& meds) {
    int n = meds.size();
    for (int i = 1; i < n; i++) {
        Medicine key = meds[i];
        int j = i - 1;
        while (j >= 0 && meds[j].price > key.price) {
            meds[j + 1] = meds[j];
            j--;
        }
        meds[j + 1] = key;
    }
}

//sort strings alphabetically
void sortStrings(vector<string>& items) {
    int n = items.size();
    for (int i = 1; i < n; i++) {
        string key = items[i];
        int j = i - 1;

        while (j >= 0 && items[j] > key) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
}
// Binary Search by medicine ID
int binarySearchById(const vector<Medicine>& meds, int targetId) {
    int left = 0;
    int n = meds.size();
    int right = n - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;

        if (meds[mid].id == targetId) {
            return mid;
        }
        if (meds[mid].id < targetId) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

// Binary Search by medicine name
int binarySearchByName(const vector<Medicine>& meds, const string& targetName) {
    int left = 0;
    int n = meds.size();
    int right = n - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        string midName = toLowerCase(meds[mid].name);

        if (midName == targetName) {
            return mid;
        }
        if (midName < targetName) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}
// Finds the first price greater than or equal to minPrice
int lowerBoundPrice(const vector<Medicine>& meds, double minPrice) {
    int left = 0;
    int right = meds.size();

    while (left < right) {
        int mid = left + (right - left) / 2;

        if (meds[mid].price < minPrice) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
}

// Finds the first price greater than maxPrice
int upperBoundPrice(const vector<Medicine>& meds, double maxPrice) {
    int left = 0;
    int right = meds.size();

    while (left < right) {
        int mid = left + (right - left) / 2;

        if (meds[mid].price <= maxPrice) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
}

// Visits Left, Node, then Right to display medicines alphabetically
void printCatalogInOrder(const MedBSTNode* node, const PharmacyState& db, int& count) {
    if (node == nullptr) {
        return;
    }
    // Visit left subtree
    printCatalogInOrder(node->left, db, count);

    // Visit current node
    int index = findMedicineIndexByIdLinear(db, node->medId);
    if (index != -1) {
        printMedicineRow(db.medicines[index]);
        count++;
    }

    // Visit right subtree
    printCatalogInOrder(node->right, db, count);
}

// Visits each category and its subcategories recursively, displaying indentation
void displayCategoriesDFS(const CategoryNode* node, vector<const CategoryNode*>& categories, int depth) {
    if (node == nullptr) {
        return;
    }

    // Save category pointer so user can select it by number
    categories.push_back(node);

    cout << string(depth * 2, ' ')
         << categories.size() << ". "
         << node->categoryName << "\n";

    // Recurse into all child categories
    int childCount = node->children.size();
    for (int i = 0; i < childCount; i++) {
        displayCategoriesDFS(node->children[i], categories, depth + 1);
    }
}

// DFS traversal to print all medicines in a category and its subcategories
void printMedicinesUnderCategoryDFS(const CategoryNode* node, const PharmacyState& db, int& count) {
    if (node == nullptr) {
        return;
    }

    // Print medicines directly inside this category
    int medCount = node->medicineIds.size();
    for (int i = 0; i < medCount; i++) {
        int index = findMedicineIndexByIdLinear(db, node->medicineIds[i]);
        if (index != -1) {
            printMedicineRow(db.medicines[index]);
            count++;
        }
    }

    // Recurse into child categories
    int childCount = node->children.size();
    for (int i = 0; i < childCount; i++) {
        printMedicinesUnderCategoryDFS(node->children[i], db, count);
    }
}
// Sum usable stock from non-expired batches
int getAvailableStock(const Medicine& med, int today) {
    int available = 0;
    int batchCount = med.batches.size();

    for (int i = 0; i < batchCount; i++) {
        if (med.batches[i].quantity > 0 && med.batches[i].expiryDate >= today) {
            available += med.batches[i].quantity;
        }
    }
    return available;
}

// Check if medicine belongs to eligible over the counter categories
bool isOTCCandidate(const Medicine& med) {
    return med.category == "Painkillers" ||
           med.category == "Cold & Flu" ||
           med.category == "Digestive" ||
           med.category == "Vitamins";
}

// Convert dollar price to cents to avoid floating point rounding errors
long long toCents(double price) {
    return (long long)(price * 100.0 + 0.5);
}

// Print a titled list of medicine status results
void printStatusList(const string& title, const vector<string>& items) {
    cout << "\n" << title << ":\n";
    if (items.empty()) {
        cout << "None\n";
        return;
    }

    int count = items.size();
    for (int i = 0; i < count; i++) {
        cout << "- " << items[i] << "\n";
    }
}

} // namespace

void uc04_searchAndFilterMedicines(const PharmacyState& db) {
    if (db.medicines.empty()) {
        cout << "\nNo medicines available.\n";
        return;
    }

    while (true) {
        cout << "\nMEDICINE SEARCH\n";
        cout << "1. Search Medicine by ID\n";
        cout << "2. Search Medicine by Name\n";
        cout << "3. Filter Medicine by Price Range\n";
        cout << "0. Back\n";

        int choice = readInt("Choose: ");
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            vector<Medicine> meds = db.medicines;
            sortById(meds);

            int targetId = readInt("Enter Medicine ID: ");
            int index = binarySearchById(meds, targetId);

            if (index != -1) {
                cout << "\nMedicine Found!\n";
                printMedicineHeader();
                printMedicineRow(meds[index]);
            } else {
                cout << "\nMedicine not found.\n";
            }
        }
        else if (choice == 2) {
            vector<Medicine> meds = db.medicines;
            sortByName(meds);

            string targetName = toLowerCase(readLine("Enter Medicine Name: "));
            int index = binarySearchByName(meds, targetName);

            if (index != -1) {
                cout << "\nMedicine Found!\n";
                printMedicineHeader();
                printMedicineRow(meds[index]);
            } else {
                cout << "\nMedicine not found.\n";
            }
        }
        else if (choice == 3) {
            double minPrice = readDouble("Enter Minimum Price: ");
            double maxPrice = readDouble("Enter Maximum Price: ");

            if (minPrice < 0 || maxPrice < 0 || minPrice > maxPrice) {
                cout << "\nInvalid price range.\n";
                continue;
            }

            vector<Medicine> meds = db.medicines;
            sortByPrice(meds);

            int first = lowerBoundPrice(meds, minPrice);
            int last = upperBoundPrice(meds, maxPrice);

            if (first == last) {
                cout << "\nNo medicines found in this price range.\n";
            } else {
                cout << "\nMedicines within your price range:\n";
                printMedicineHeader();

                for (int i = first; i < last; i++) {
                    printMedicineRow(meds[i]);
                }

                cout << "\nTotal medicines found: " << (last - first) << "\n";
            }
        } else {
            cout << "\nInvalid option. Try again.\n";
        }
    }
}

void uc05_browseAlphabeticalAndCategory(const PharmacyState& db) {
    if (db.medicines.empty()) {
        cout << "\nNo medicines available.\n";
        return;
    }

    while (true) {
        cout << "       ALPHABETICAL & CATEGORY BROWSER\n";
        cout << "1. Display Alphabetical Catalog (A-Z)\n";
        cout << "2. Browse Medical Categories\n";
        cout << "0. Back\n";

        int choice = readInt("Choose: ");
        if (choice == 0) {
            return;
        }

        // Option 1: Alphabetical Catalog using BST In-Order Traversal
        if (choice == 1) {
            if (db.medBSTRoot == nullptr) {
                cout << "\nMedicine BST is empty.\n";
                continue;
            }

            cout << "\n MEDICINE CATALOG (A-Z)\n";
            printMedicineHeader();

            int count = 0;
            printCatalogInOrder(db.medBSTRoot, db, count);

            cout << "\nTotal medicines: " << count << "\n";
        }
        // Option 2: Category Browser using DFS
        else if (choice == 2) {
            if (db.categoryRoot == nullptr) {
                cout << "\nCategory tree is empty.\n";
                continue;
            }

            vector<const CategoryNode*> categories;
            cout << "\n MEDICAL CATEGORIES\n";
            displayCategoriesDFS(db.categoryRoot, categories, 0);

            int categoryChoice = readInt("\nSelect a category (0 to cancel): ");
            if (categoryChoice == 0) {
                continue;
            }

            int totalCategories = categories.size();
            if (categoryChoice < 1 || categoryChoice > totalCategories) {
                cout << "\nInvalid category selection.\n";
                continue;
            }

            const CategoryNode* selected = categories[categoryChoice - 1];
            cout << selected->categoryName << "\n";
            printMedicineHeader();

            int count = 0;
            printMedicinesUnderCategoryDFS(selected, db, count);

            if (count == 0) {
                cout << "\nNo medicines found in this category.\n";
            } else {
                cout << "\nTotal medicines found: " << count << "\n";
            }
        } else {
            cout << "\nInvalid option. Try again.\n";
        }
    }
}
void uc11_budgetComboAndRxCheck(const PharmacyState& db) {
    if (db.medicines.empty()) {
        cout << "\nNo medicines available.\n";
        return;
    }

    while (true) {
        cout << "       BUDGET COMBO & PRESCRIPTION\n";
        cout << "1. Find Best 2-Item Budget Combo\n";
        cout << "2. Check Prescription Stock\n";
        cout << "0. Back\n";

        int choice = readInt("Choose: ");
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            double budget = readDouble("Enter Customer Budget: ");
            if (budget < 0) {
                cout << "\nInvalid budget.\n";
                continue;
            }

            int today = getTodayDateYYYYMMDD();
            vector<Medicine> candidates;
            // Collect eligible OTC medicines that have usable stock
            int totalMeds = db.medicines.size();
            for (int i = 0; i < totalMeds; i++) {
                const Medicine& med = db.medicines[i];
                if (isOTCCandidate(med) && getAvailableStock(med, today) > 0) {
                    candidates.push_back(med);
                }
            }

            if (candidates.size() < 2) {
                cout << "\nNot enough eligible medicines in stock.\n";
                continue;
            }
            // Sort candidates by price before running Two Pointers
            sortByPrice(candidates);

            long long budgetCents = toCents(budget);
            int left = 0;
            int n = candidates.size();
            int right = n - 1;

            bool found = false;
            long long bestTotal = -1;
            int bestLeft = 0;
            int bestRight = 0;

            // Two Pointers from both ends of the sorted price list
            while (left < right) {
                long long total = toCents(candidates[left].price) +
                                  toCents(candidates[right].price);

                if (total <= budgetCents) {
                    if (total > bestTotal) {
                        bestTotal = total;
                        bestLeft = left;
                        bestRight = right;
                        found = true;
                    }
                    left++;
                } else {
                    right--;
                }
            }

            if (!found) {
                cout << "\nNo two-item combination fits your budget.\n";
            } else {
                cout << "\n BEST BUDGET COMBO\n";
                cout << "Medicine 1: " << candidates[bestLeft].name
                     << " - $" << candidates[bestLeft].price << "\n";
                cout << "Medicine 2: " << candidates[bestRight].name
                     << " - $" << candidates[bestRight].price << "\n";
                cout << "Total Price: $" << bestTotal / 100.0 << "\n";
                cout << "Customer Budget: $" << budget << "\n";
                cout << "Remaining Budget: $" << (budgetCents - bestTotal) / 100.0 << "\n";
            }
        }
        else if (choice == 2) {
            int count = readInt("How many medicines are in the prescription? ");
            if (count <= 0) {
                cout << "\nInvalid prescription size.\n";
                continue;
            }
            vector<string> prescription;
            for (int i = 0; i < count; i++) {
                string name = toLowerCase(readLine("Enter medicine " + to_string(i + 1) + ": "));
                if (!name.empty()) {
                    prescription.push_back(name);
                } else {
                    cout << "Empty name skipped.\n";
                }
            }

            if (prescription.empty()) {
                cout << "\nNo valid prescription items entered.\n";
                continue;
            }

            // Sort prescription names and remove duplicates
            sortStrings(prescription);
            vector<string> uniquePrescription;
            int rxRawCount = prescription.size();
            for (int i = 0; i < rxRawCount; i++) {
                if (uniquePrescription.empty() || uniquePrescription.back() != prescription[i]) {
                    uniquePrescription.push_back(prescription[i]);
                }
            }

            // Copy and sort inventory alphabetically by medicine name
            vector<Medicine> inventory = db.medicines;
            sortByName(inventory);

            vector<string> available;
            vector<string> outOfStock;
            vector<string> missing;

            int i = 0;
            int j = 0;
            int rxCount = uniquePrescription.size();
            int invCount = inventory.size();
            int today = getTodayDateYYYYMMDD();

            // scan sorted prescription and sorted inventory together
            while (i < rxCount) {
                string requested = uniquePrescription[i];

                // Move inventory pointer forward while inventory name is smaller
                while (j < invCount && toLowerCase(inventory[j].name) < requested) {
                    j++;
                }

                if (j < invCount && toLowerCase(inventory[j].name) == requested) {
                    int stock = getAvailableStock(inventory[j], today);
                    if (stock > 0) {
                        available.push_back(inventory[j].name + " (Stock: " + to_string(stock) + ")");
                    } else {
                        outOfStock.push_back(inventory[j].name);
                    }
                    j++;
                } else {
                    missing.push_back(requested);
                }

                i++;
            }

            cout << "\n PRESCRIPTION RESULTS\n";
            printStatusList("AVAILABLE MEDICINES", available);
            printStatusList("OUT OF STOCK", outOfStock);
            printStatusList("MISSING FROM INVENTORY", missing);
            cout << "\nPrescription items checked: " << rxCount << "\n";
        } else {
            cout << "\nInvalid option. Try again.\n";
        }
    }
}

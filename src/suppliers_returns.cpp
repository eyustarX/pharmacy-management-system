#include "../include/Pharmacy.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cmath>

using namespace std;

namespace {

// ============================================================
// Small general helpers
// ============================================================

string sr_trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' ||
                                s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' ||
                           s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

string sr_lower(const string& s) {
    string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    return out;
}

bool sr_askYesNo(const string& prompt) {
    string answer = sr_trim(readLine(prompt + " (y/n): "));
    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

double sr_round2(double value) {
    return std::floor(value * 100.0 + 0.5) / 100.0;
}

// Simple YYYYMMDD validity check (day range 1-31 is enough for this project).
bool sr_validDate(int d) {
    if (d < 19000101 || d > 99991231) return false;
    int month = (d / 100) % 100;
    int day = d % 100;
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

// ============================================================
// UC-13: Supplier BST (ordered by supplier name, ties by id)
// ============================================================

// Case-insensitive name comparison; ties are broken by id so every
// (name, id) pair has exactly one position in the tree.
int sr_compareKey(const string& nameA, int idA, const string& nameB, int idB) {
    string a = sr_lower(nameA);
    string b = sr_lower(nameB);
    if (a < b) return -1;
    if (a > b) return 1;
    if (idA < idB) return -1;
    if (idA > idB) return 1;
    return 0;
}

SupplierBSTNode* sr_bstNewNode(int id, const string& name) {
    return new SupplierBSTNode(id, name);
}

// BST INSERTION
SupplierBSTNode* sr_bstInsert(SupplierBSTNode* root, int id, const string& name) {
    if (root == nullptr) {
        return sr_bstNewNode(id, name);
    }
    int cmp = sr_compareKey(name, id, root->supplierName, root->supplierId);
    if (cmp < 0) {
        root->left = sr_bstInsert(root->left, id, name);
    } else if (cmp > 0) {
        root->right = sr_bstInsert(root->right, id, name);
    }
    // cmp == 0: same (name, id) already present, nothing to do.
    return root;
}

SupplierBSTNode* sr_bstMin(SupplierBSTNode* node) {
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

// BST DELETION: leaf, one child, two children, and root all handled.
// The caller must assign the returned pointer back (this is what makes
// root deletion work).
SupplierBSTNode* sr_bstDelete(SupplierBSTNode* root, const string& name, int id,
                              bool& removed) {
    if (root == nullptr) {
        return nullptr;
    }
    int cmp = sr_compareKey(name, id, root->supplierName, root->supplierId);
    if (cmp < 0) {
        root->left = sr_bstDelete(root->left, name, id, removed);
    } else if (cmp > 0) {
        root->right = sr_bstDelete(root->right, name, id, removed);
    } else {
        removed = true;
        if (root->left == nullptr) {            // leaf or only right child
            SupplierBSTNode* child = root->right;
            delete root;
            return child;
        }
        if (root->right == nullptr) {           // only left child
            SupplierBSTNode* child = root->left;
            delete root;
            return child;
        }
        // Two children: copy the in-order successor here, then delete it.
        SupplierBSTNode* successor = sr_bstMin(root->right);
        int succId = successor->supplierId;
        string succName = successor->supplierName;   // copy before deleting
        root->supplierId = succId;
        root->supplierName = succName;
        bool dummy = false;
        root->right = sr_bstDelete(root->right, succName, succId, dummy);
    }
    return root;
}

void sr_bstFree(SupplierBSTNode* node) {
    if (node == nullptr) return;
    sr_bstFree(node->left);
    sr_bstFree(node->right);
    delete node;
}

// Rebuild the tree from db.suppliers using this file's ordering rule.
void sr_rebuildBST(PharmacyState& db) {
    sr_bstFree(db.supBSTRoot);
    db.supBSTRoot = nullptr;
    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        db.supBSTRoot = sr_bstInsert(db.supBSTRoot, db.suppliers[i].id,
                                     db.suppliers[i].name);
    }
}

// BST SEARCH BY NAME (exact, case-insensitive). Collects all matching ids.
void sr_bstSearchName(SupplierBSTNode* node, const string& lowerName,
                      vector<int>& foundIds) {
    if (node == nullptr) return;
    string current = sr_lower(node->supplierName);
    if (lowerName < current) {
        sr_bstSearchName(node->left, lowerName, foundIds);
    } else if (lowerName > current) {
        sr_bstSearchName(node->right, lowerName, foundIds);
    } else {
        foundIds.push_back(node->supplierId);
        // Equal names may sit on either side (ties are ordered by id).
        sr_bstSearchName(node->left, lowerName, foundIds);
        sr_bstSearchName(node->right, lowerName, foundIds);
    }
}

// IN-ORDER TRAVERSAL: left, node, right gives A-Z order.
void sr_bstInorder(SupplierBSTNode* node, vector<int>& ids) {
    if (node == nullptr) return;
    sr_bstInorder(node->left, ids);
    ids.push_back(node->supplierId);
    sr_bstInorder(node->right, ids);
}

// ============================================================
// UC-13: Insertion sort + binary search (supplier id)
// ============================================================

// INSERTION SORT on a temporary vector of indices into db.suppliers.
// The main vector is never reordered.
void sr_insertionSortSupplierIndicesById(const vector<Supplier>& suppliers,
                                         vector<int>& indices) {
    for (size_t i = 1; i < indices.size(); ++i) {
        int key = indices[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && suppliers[indices[j]].id > suppliers[key].id) {
            indices[j + 1] = indices[j];
            --j;
        }
        indices[j + 1] = key;
    }
}

// BINARY SEARCH on the sorted index vector. Returns index into db.suppliers or -1.
int sr_binarySearchSupplierById(const vector<Supplier>& suppliers,
                                const vector<int>& sortedIndices, int id) {
    int low = 0;
    int high = static_cast<int>(sortedIndices.size()) - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        int midId = suppliers[sortedIndices[mid]].id;
        if (midId == id) {
            return sortedIndices[mid];
        } else if (midId < id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

// ============================================================
// UC-13: Graph helpers + menu actions
// ============================================================

int sr_graphIndex(const vector<GraphAdjNode>& graph, int id) {
    for (size_t i = 0; i < graph.size(); ++i) {
        if (graph[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

// Returns a list of human-readable reasons why a supplier cannot be deleted.
// An empty list means deletion is safe.
vector<string> sr_supplierBlockers(const PharmacyState& db, int supplierId) {
    vector<string> reasons;

    int medCount = 0;
    for (size_t i = 0; i < db.medicines.size(); ++i) {
        if (db.medicines[i].supplierId == supplierId) ++medCount;
    }
    if (medCount > 0) {
        reasons.push_back(to_string(medCount) +
                          " medicine record(s) list this supplier as their supplier.");
    }

    int sIdx = findSupplierIndexByIdLinear(db, supplierId);
    if (sIdx >= 0 && !db.suppliers[sIdx].suppliedMedicineIds.empty()) {
        reasons.push_back("The supplier's supplied-medicine list is not empty (" +
                          to_string(db.suppliers[sIdx].suppliedMedicineIds.size()) +
                          " entries).");
    }

    int gIdx = sr_graphIndex(db.supToMedGraph, supplierId);
    if (gIdx >= 0 && !db.supToMedGraph[gIdx].neighborIds.empty()) {
        reasons.push_back("The supplier-to-medicine graph has " +
                          to_string(db.supToMedGraph[gIdx].neighborIds.size()) +
                          " link(s) for this supplier.");
    }

    int reverseLinks = 0;
    for (size_t i = 0; i < db.medToSupGraph.size(); ++i) {
        const vector<int>& nb = db.medToSupGraph[i].neighborIds;
        for (size_t j = 0; j < nb.size(); ++j) {
            if (nb[j] == supplierId) ++reverseLinks;
        }
    }
    if (reverseLinks > 0) {
        reasons.push_back("The medicine-to-supplier graph has " +
                          to_string(reverseLinks) + " link(s) to this supplier.");
    }
    return reasons;
}

void sr_addSupplier(PharmacyState& db) {
    cout << "\n--- ADD SUPPLIER ---\n";
    int id = readInt("Supplier ID: ");
    if (id <= 0) {
        cout << "Error: supplier ID must be a positive number.\n";
        return;
    }
    if (findSupplierIndexByIdLinear(db, id) >= 0) {
        cout << "Error: a supplier with ID " << id << " already exists.\n";
        return;
    }
    string name = sr_trim(readLine("Supplier name: "));
    if (name.empty()) {
        cout << "Error: supplier name must not be empty.\n";
        return;
    }
    string phone = sr_trim(readLine("Phone: "));
    string email = sr_trim(readLine("Email: "));

    Supplier s;
    s.id = id;
    s.name = name;
    s.phone = phone;
    s.email = email;
    db.suppliers.push_back(s);

    db.supBSTRoot = sr_bstInsert(db.supBSTRoot, id, name);

    // Give the new supplier an (empty) graph node so graph and records agree.
    if (sr_graphIndex(db.supToMedGraph, id) < 0) {
        GraphAdjNode node;
        node.id = id;
        node.label = name;
        db.supToMedGraph.push_back(node);
    }
    cout << "Supplier added successfully.\n";
}

void sr_updateSupplier(PharmacyState& db) {
    cout << "\n--- UPDATE SUPPLIER ---\n";
    int id = readInt("Supplier ID to update: ");
    int idx = findSupplierIndexByIdLinear(db, id);
    if (idx < 0) {
        cout << "Error: supplier not found.\n";
        return;
    }
    Supplier& s = db.suppliers[idx];
    cout << "Current record:\n";
    printSupplierHeader();
    printSupplierRow(s);
    cout << "Press Enter to keep the current value.\n";

    string newName = sr_trim(readLine("New name [" + s.name + "]: "));
    string newPhone = sr_trim(readLine("New phone [" + s.phone + "]: "));
    string newEmail = sr_trim(readLine("New email [" + s.email + "]: "));

    if (!newName.empty() && newName != s.name) {
        // Remove the old BST entry, then insert the new name.
        bool removed = false;
        db.supBSTRoot = sr_bstDelete(db.supBSTRoot, s.name, s.id, removed);
        s.name = newName;
        if (!removed) {
            sr_rebuildBST(db);           // safety net: tree and vector disagreed
        } else {
            db.supBSTRoot = sr_bstInsert(db.supBSTRoot, s.id, s.name);
        }
        int gIdx = sr_graphIndex(db.supToMedGraph, s.id);
        if (gIdx >= 0) {
            db.supToMedGraph[gIdx].label = s.name;   // keep graph label in sync
        }
    }
    if (!newPhone.empty()) s.phone = newPhone;
    if (!newEmail.empty()) s.email = newEmail;

    cout << "Supplier updated. Medicine relationships were not changed.\n";
}

void sr_deleteSupplier(PharmacyState& db) {
    cout << "\n--- DELETE SUPPLIER ---\n";
    int id = readInt("Supplier ID to delete: ");
    int idx = findSupplierIndexByIdLinear(db, id);
    if (idx < 0) {
        cout << "Error: supplier not found.\n";
        return;
    }

    vector<string> reasons = sr_supplierBlockers(db, id);
    if (!reasons.empty()) {
        cout << "Cannot delete supplier " << id << " (" << db.suppliers[idx].name
             << ") because it is still referenced:\n";
        for (size_t i = 0; i < reasons.size(); ++i) {
            cout << "  - " << reasons[i] << "\n";
        }
        cout << "Reassign or remove those medicine relationships first.\n";
        return;
    }

    printSupplierHeader();
    printSupplierRow(db.suppliers[idx]);
    if (!sr_askYesNo("Delete this supplier?")) {
        cout << "Deletion cancelled.\n";
        return;
    }

    string name = db.suppliers[idx].name;
    bool removed = false;
    db.supBSTRoot = sr_bstDelete(db.supBSTRoot, name, id, removed);

    db.suppliers.erase(db.suppliers.begin() + idx);

    // Remove the now-empty graph node for this supplier.
    int gIdx = sr_graphIndex(db.supToMedGraph, id);
    if (gIdx >= 0) {
        db.supToMedGraph.erase(db.supToMedGraph.begin() + gIdx);
    }

    if (!removed) {
        sr_rebuildBST(db);               // safety net
    }
    cout << "Supplier deleted.\n";
}

void sr_searchSupplierById(const PharmacyState& db) {
    cout << "\n--- SEARCH SUPPLIER BY ID ---\n";
    int id = readInt("Supplier ID: ");

    // Temporary index list, sorted by id; the real vector is untouched.
    vector<int> indices;
    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        indices.push_back(static_cast<int>(i));
    }
    sr_insertionSortSupplierIndicesById(db.suppliers, indices);
    int found = sr_binarySearchSupplierById(db.suppliers, indices, id);

    if (found < 0) {
        cout << "No supplier with ID " << id << " was found.\n";
        return;
    }
    printSupplierHeader();
    printSupplierRow(db.suppliers[found]);
}

void sr_searchSupplierByName(const PharmacyState& db) {
    cout << "\n--- SEARCH SUPPLIER BY NAME ---\n";
    string name = sr_trim(readLine("Supplier name (exact, case-insensitive): "));
    if (name.empty()) {
        cout << "Name must not be empty.\n";
        return;
    }
    vector<int> ids;
    sr_bstSearchName(db.supBSTRoot, sr_lower(name), ids);
    if (ids.empty()) {
        cout << "No supplier named \"" << name << "\" was found.\n";
        return;
    }
    printSupplierHeader();
    for (size_t i = 0; i < ids.size(); ++i) {
        int idx = findSupplierIndexByIdLinear(db, ids[i]);
        if (idx >= 0) printSupplierRow(db.suppliers[idx]);
    }
}

void sr_displaySuppliersAZ(const PharmacyState& db) {
    cout << "\n--- SUPPLIERS (A-Z) ---\n";
    vector<int> ids;
    sr_bstInorder(db.supBSTRoot, ids);
    if (ids.empty()) {
        cout << "No suppliers on record.\n";
        return;
    }
    printSupplierHeader();
    for (size_t i = 0; i < ids.size(); ++i) {
        int idx = findSupplierIndexByIdLinear(db, ids[i]);
        if (idx >= 0) printSupplierRow(db.suppliers[idx]);
    }
}

// ============================================================
// UC-14: BFS / DFS over the two supplier-medicine graphs
// ============================================================

// side 0 = supplier (uses supToMedGraph), side 1 = medicine (uses medToSupGraph).
// IDs from the two sides can overlap numerically, so every node carries its side.
struct NetNode {
    int side;
    int id;
    int depth;
};

bool sr_isSeen(const vector<int>& seen, int id) {
    for (size_t i = 0; i < seen.size(); ++i) {
        if (seen[i] == id) return true;
    }
    return false;
}

// BFS with a manually managed queue (vector + front index).
vector<NetNode> sr_bfsNetwork(const PharmacyState& db, int startSide, int startId,
                              int maxDepth) {
    vector<NetNode> queue;
    vector<int> seenSup;
    vector<int> seenMed;

    NetNode start;
    start.side = startSide;
    start.id = startId;
    start.depth = 0;
    queue.push_back(start);
    if (startSide == 0) seenSup.push_back(startId); else seenMed.push_back(startId);

    size_t front = 0;
    while (front < queue.size()) {
        NetNode current = queue[front];
        ++front;
        if (current.depth >= maxDepth) continue;

        const vector<GraphAdjNode>& graph =
            (current.side == 0) ? db.supToMedGraph : db.medToSupGraph;
        int gIdx = sr_graphIndex(graph, current.id);
        if (gIdx < 0) continue;                       // missing graph node: skip safely

        int nextSide = 1 - current.side;
        vector<int>& seen = (nextSide == 0) ? seenSup : seenMed;
        const vector<int>& neighbors = graph[gIdx].neighborIds;
        for (size_t i = 0; i < neighbors.size(); ++i) {
            if (!sr_isSeen(seen, neighbors[i])) {
                seen.push_back(neighbors[i]);
                NetNode next;
                next.side = nextSide;
                next.id = neighbors[i];
                next.depth = current.depth + 1;
                queue.push_back(next);
            }
        }
    }
    return queue;
}

// DFS (recursive).
void sr_dfsVisit(const PharmacyState& db, const NetNode& current, int maxDepth,
                 vector<int>& seenSup, vector<int>& seenMed, vector<NetNode>& order) {
    order.push_back(current);
    if (current.depth >= maxDepth) return;

    const vector<GraphAdjNode>& graph =
        (current.side == 0) ? db.supToMedGraph : db.medToSupGraph;
    int gIdx = sr_graphIndex(graph, current.id);
    if (gIdx < 0) return;

    int nextSide = 1 - current.side;
    vector<int>& seen = (nextSide == 0) ? seenSup : seenMed;
    const vector<int>& neighbors = graph[gIdx].neighborIds;
    for (size_t i = 0; i < neighbors.size(); ++i) {
        if (!sr_isSeen(seen, neighbors[i])) {
            seen.push_back(neighbors[i]);
            NetNode next;
            next.side = nextSide;
            next.id = neighbors[i];
            next.depth = current.depth + 1;
            sr_dfsVisit(db, next, maxDepth, seenSup, seenMed, order);
        }
    }
}

vector<NetNode> sr_dfsNetwork(const PharmacyState& db, int startSide, int startId,
                              int maxDepth) {
    vector<NetNode> order;
    vector<int> seenSup;
    vector<int> seenMed;
    NetNode start;
    start.side = startSide;
    start.id = startId;
    start.depth = 0;
    if (startSide == 0) seenSup.push_back(startId); else seenMed.push_back(startId);
    sr_dfsVisit(db, start, maxDepth, seenSup, seenMed, order);
    return order;
}

vector<NetNode> sr_runTraversal(const PharmacyState& db, int side, int startId) {
    cout << "Traversal method: 1. BFS   2. DFS\n";
    int choice = readInt("Choose (1-2): ");
    // maxDepth 1 = direct relationships only (what the use case asks for).
    if (choice == 2) {
        cout << "(Using DFS)\n";
        return sr_dfsNetwork(db, side, startId, 1);
    }
    cout << "(Using BFS)\n";
    return sr_bfsNetwork(db, side, startId, 1);
}

void sr_printTraversalOrder(const vector<NetNode>& nodes) {
    cout << "Traversal order: ";
    for (size_t i = 0; i < nodes.size(); ++i) {
        cout << (nodes[i].side == 0 ? "S" : "M") << nodes[i].id;
        if (i + 1 < nodes.size()) cout << " -> ";
    }
    cout << "\n";
}

void sr_lookupSuppliersForMedicine(const PharmacyState& db) {
    cout << "\n--- FIND SUPPLIERS FOR A MEDICINE ---\n";
    int medId = readInt("Medicine ID: ");
    int mIdx = findMedicineIndexByIdLinear(db, medId);
    if (mIdx < 0) {
        cout << "No medicine with ID " << medId << " exists.\n";
        return;
    }
    cout << "Medicine: " << db.medicines[mIdx].name << "\n";

    vector<NetNode> nodes = sr_runTraversal(db, 1, medId);
    sr_printTraversalOrder(nodes);

    int count = 0;
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].depth == 1 && nodes[i].side == 0) ++count;
    }
    if (count == 0) {
        cout << "No suppliers are linked to this medicine.\n";
        return;
    }
    cout << "Suppliers (" << count << "):\n";
    printSupplierHeader();
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].depth != 1 || nodes[i].side != 0) continue;
        int sIdx = findSupplierIndexByIdLinear(db, nodes[i].id);
        if (sIdx >= 0) {
            printSupplierRow(db.suppliers[sIdx]);
        } else {
            cout << "(Supplier ID " << nodes[i].id
                 << " is in the graph but has no supplier record)\n";
        }
    }
}

void sr_lookupMedicinesFromSupplier(const PharmacyState& db) {
    cout << "\n--- FIND MEDICINES FROM A SUPPLIER ---\n";
    int supId = readInt("Supplier ID: ");
    int sIdx = findSupplierIndexByIdLinear(db, supId);
    if (sIdx < 0) {
        cout << "No supplier with ID " << supId << " exists.\n";
        return;
    }
    cout << "Supplier: " << db.suppliers[sIdx].name << "\n";

    vector<NetNode> nodes = sr_runTraversal(db, 0, supId);
    sr_printTraversalOrder(nodes);

    int count = 0;
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].depth == 1 && nodes[i].side == 1) ++count;
    }
    if (count == 0) {
        cout << "This supplier has no linked medicines.\n";
        return;
    }
    cout << "Medicines (" << count << "):\n";
    cout << left << setw(8) << "ID" << setw(28) << "Name" << setw(16) << "Category"
         << right << setw(10) << "Price" << "\n";
    cout << string(62, '-') << "\n";
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].depth != 1 || nodes[i].side != 1) continue;
        int mIdx = findMedicineIndexByIdLinear(db, nodes[i].id);
        if (mIdx >= 0) {
            const Medicine& m = db.medicines[mIdx];
            cout << left << setw(8) << m.id << setw(28) << m.name.substr(0, 27)
                 << setw(16) << m.category.substr(0, 15) << right << setw(10)
                 << fixed << setprecision(2) << m.price << "\n";
        } else {
            cout << "(Medicine ID " << nodes[i].id
                 << " is in the graph but has no medicine record)\n";
        }
    }
}

// ============================================================
// UC-17: Manual stack, sorting, binary search, return helpers
// ============================================================

// Manual LIFO stack of indices into db.salesHistory.
struct SrIndexStack {
    vector<int> data;
    void push(int value) { data.push_back(value); }
    int pop() {
        int value = data.back();
        data.pop_back();
        return value;
    }
    bool empty() const { return data.empty(); }
};

bool sr_saleIsOlder(const SaleRecord& a, const SaleRecord& b) {
    if (a.date != b.date) return a.date < b.date;
    return a.saleId < b.saleId;
}

// Insertion sort of sale indices (oldest first) so recency does not depend
// on the file order. The salesHistory vector itself is never reordered.
void sr_sortSaleIndicesOldestFirst(const vector<SaleRecord>& sales,
                                   vector<int>& indices) {
    for (size_t i = 1; i < indices.size(); ++i) {
        int key = indices[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && sr_saleIsOlder(sales[key], sales[indices[j]])) {
            indices[j + 1] = indices[j];
            --j;
        }
        indices[j + 1] = key;
    }
}

// Insertion sort of item indices by medicine id (temporary; receipt untouched).
void sr_sortItemIndicesByMedicineId(const vector<SaleItem>& items,
                                    vector<int>& indices) {
    for (size_t i = 1; i < indices.size(); ++i) {
        int key = indices[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && items[indices[j]].medicineId > items[key].medicineId) {
            indices[j + 1] = indices[j];
            --j;
        }
        indices[j + 1] = key;
    }
}

// Binary search over the sorted item indices. Returns index into items, or -1.
int sr_binarySearchItem(const vector<SaleItem>& items,
                        const vector<int>& sortedIndices, int medicineId) {
    int low = 0;
    int high = static_cast<int>(sortedIndices.size()) - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        int midId = items[sortedIndices[mid]].medicineId;
        if (midId == medicineId) {
            return sortedIndices[mid];
        } else if (midId < medicineId) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

int sr_findSaleIndex(const PharmacyState& db, int saleId) {
    for (size_t i = 0; i < db.salesHistory.size(); ++i) {
        if (db.salesHistory[i].saleId == saleId) return static_cast<int>(i);
    }
    return -1;
}

// Total units of this medicine already returned for this sale.
int sr_returnedQuantity(const PharmacyState& db, int saleId, int medicineId) {
    int total = 0;
    for (size_t i = 0; i < db.returnHistory.size(); ++i) {
        if (db.returnHistory[i].saleId == saleId &&
            db.returnHistory[i].medicineId == medicineId) {
            total += db.returnHistory[i].quantity;
        }
    }
    return total;
}

bool sr_saleFullyReturned(const PharmacyState& db, const SaleRecord& sale) {
    for (size_t i = 0; i < sale.items.size(); ++i) {
        int returned = sr_returnedQuantity(db, sale.saleId, sale.items[i].medicineId);
        if (returned < sale.items[i].quantity) return false;
    }
    return true;
}

bool sr_saleHasAnyReturn(const PharmacyState& db, int saleId) {
    for (size_t i = 0; i < db.returnHistory.size(); ++i) {
        if (db.returnHistory[i].saleId == saleId) return true;
    }
    return false;
}

string sr_saleStatus(const PharmacyState& db, const SaleRecord& sale) {
    if (sale.refunded) return "Refunded";
    if (sr_saleHasAnyReturn(db, sale.saleId)) return "Partially returned";
    return "Normal";
}

int sr_nextReturnId(const PharmacyState& db) {
    int maxId = 0;
    for (size_t i = 0; i < db.returnHistory.size(); ++i) {
        if (db.returnHistory[i].returnId > maxId) maxId = db.returnHistory[i].returnId;
    }
    return maxId + 1;
}

// Shows the newest receipts first by popping a manual stack.
void sr_showRecentReceipts(const PharmacyState& db, int maxToShow) {
    if (db.salesHistory.empty()) {
        cout << "There are no receipts in the sales history.\n";
        return;
    }
    vector<int> order;
    for (size_t i = 0; i < db.salesHistory.size(); ++i) {
        order.push_back(static_cast<int>(i));
    }
    sr_sortSaleIndicesOldestFirst(db.salesHistory, order);

    SrIndexStack stack;
    for (size_t i = 0; i < order.size(); ++i) {
        stack.push(order[i]);               // newest ends up on top
    }

    cout << "\nRecent receipts (newest first):\n";
    cout << left << setw(8) << "Sale" << setw(10) << "Date" << setw(22) << "Customer"
         << right << setw(10) << "Total" << "  " << left << "Status" << "\n";
    cout << string(66, '-') << "\n";
    int shown = 0;
    while (!stack.empty() && shown < maxToShow) {
        const SaleRecord& s = db.salesHistory[stack.pop()];
        cout << left << setw(8) << s.saleId << setw(10) << s.date << setw(22)
             << s.customerName.substr(0, 21) << right << setw(10) << fixed
             << setprecision(2) << s.totalAmount << "  " << left
             << sr_saleStatus(db, s) << "\n";
        ++shown;
    }
}

void sr_printReceiptDetails(const PharmacyState& db, const SaleRecord& sale) {
    cout << "\nReceipt " << sale.saleId << " | Date " << sale.date << " | Customer: "
         << sale.customerName << " | Status: " << sr_saleStatus(db, sale) << "\n";
    cout << left << setw(8) << "MedID" << setw(26) << "Medicine" << right
         << setw(10) << "UnitPrice" << setw(8) << "Bought" << setw(10) << "Returned"
         << setw(11) << "Remaining" << "\n";
    cout << string(73, '-') << "\n";
    for (size_t i = 0; i < sale.items.size(); ++i) {
        const SaleItem& it = sale.items[i];
        int returned = sr_returnedQuantity(db, sale.saleId, it.medicineId);
        int remaining = it.quantity - returned;
        if (remaining < 0) remaining = 0;
        cout << left << setw(8) << it.medicineId << setw(26)
             << it.medicineName.substr(0, 25) << right << setw(10) << fixed
             << setprecision(2) << it.unitPrice << setw(8) << it.quantity
             << setw(10) << returned << setw(11) << remaining << "\n";
    }
    cout << "Receipt total: " << fixed << setprecision(2) << sale.totalAmount << "\n";
}

void sr_showReturnLog(const PharmacyState& db) {
    cout << "\n--- RETURN LOG ---\n";
    if (db.returnHistory.empty()) {
        cout << "No returns have been recorded.\n";
        return;
    }
    cout << left << setw(9) << "ReturnID" << setw(8) << "Sale" << setw(10) << "Date"
         << setw(8) << "MedID" << setw(6) << "Qty" << right << setw(10) << "Refund"
         << "\n";
    cout << string(51, '-') << "\n";
    for (size_t i = 0; i < db.returnHistory.size(); ++i) {
        const ReturnRecord& r = db.returnHistory[i];
        cout << left << setw(9) << r.returnId << setw(8) << r.saleId << setw(10)
             << r.date << setw(8) << r.medicineId << setw(6) << r.quantity << right
             << setw(10) << fixed << setprecision(2) << r.refundAmount << "\n";
    }
}

void sr_processReturn(PharmacyState& db) {
    cout << "\n--- PROCESS RETURN & REFUND ---\n";
    if (db.salesHistory.empty()) {
        cout << "There are no receipts, so nothing can be returned.\n";
        return;
    }

    sr_showRecentReceipts(db, 10);
    int saleId = readInt("\nEnter the Sale ID of the receipt: ");
    int saleIdx = sr_findSaleIndex(db, saleId);
    if (saleIdx < 0) {
        cout << "Error: receipt " << saleId << " does not exist.\n";
        return;
    }
    SaleRecord& sale = db.salesHistory[saleIdx];
    sr_printReceiptDetails(db, sale);

    if (sale.refunded) {
        cout << "This receipt has already been fully refunded.\n";
        return;
    }
    if (sr_saleFullyReturned(db, sale)) {
        cout << "Every item on this receipt has already been returned.\n";
        sale.refunded = true;
        return;
    }

    // Binary search on a sorted copy of the item indices.
    int medId = readInt("Enter the Medicine ID to return: ");
    vector<int> sortedItems;
    for (size_t i = 0; i < sale.items.size(); ++i) {
        sortedItems.push_back(static_cast<int>(i));
    }
    sr_sortItemIndicesByMedicineId(sale.items, sortedItems);
    int itemIdx = sr_binarySearchItem(sale.items, sortedItems, medId);
    if (itemIdx < 0) {
        cout << "Error: medicine " << medId << " is not on this receipt.\n";
        return;
    }
    const SaleItem& item = sale.items[itemIdx];

    int alreadyReturned = sr_returnedQuantity(db, sale.saleId, item.medicineId);
    int remaining = item.quantity - alreadyReturned;
    if (remaining <= 0) {
        cout << "Error: all purchased units of " << item.medicineName
             << " have already been returned.\n";
        return;
    }
    cout << item.medicineName << ": bought " << item.quantity << ", already returned "
         << alreadyReturned << ", returnable now " << remaining << ".\n";

    int qty = readInt("Quantity to return: ");
    if (qty <= 0) {
        cout << "Error: quantity must be positive.\n";
        return;
    }
    if (qty > remaining) {
        cout << "Error: only " << remaining << " unit(s) can still be returned.\n";
        return;
    }

    if (!sr_askYesNo("Is the medicine UNOPENED, sealed, and eligible for return?")) {
        cout << "Return rejected: only unopened medicine can be returned.\n";
        return;
    }

    int medIdx = findMedicineIndexByIdLinear(db, item.medicineId);
    if (medIdx < 0) {
        cout << "Error: the medicine record no longer exists, so the stock "
                "cannot be restored. Return cancelled.\n";
        return;
    }

    int returnDate = readInt("Return date (YYYYMMDD): ");
    if (!sr_validDate(returnDate) || returnDate < sale.date) {
        cout << "Error: invalid return date (must be a valid date on or after "
             << sale.date << ").\n";
        return;
    }

    // The sale record does not store the batch/expiry of the sold units, so
    // the expiry is read from the physical package instead of being invented.
    int expiry = readInt("Expiry date printed on the package (YYYYMMDD): ");
    if (!sr_validDate(expiry)) {
        cout << "Error: invalid expiry date.\n";
        return;
    }
    if (expiry <= returnDate) {
        cout << "Error: expired medicine cannot be returned to stock or refunded.\n";
        return;
    }

    // Refund uses the ORIGINAL unit price from the receipt.
    double refund = sr_round2(static_cast<double>(qty) * item.unitPrice);

    cout << "\nReturn summary:\n"
         << "  Receipt : " << sale.saleId << "\n"
         << "  Medicine: " << item.medicineName << " (ID " << item.medicineId << ")\n"
         << "  Quantity: " << qty << "\n"
         << "  Unit price on receipt: " << fixed << setprecision(2)
         << item.unitPrice << "\n"
         << "  Refund amount: " << refund << "\n";
    if (!sr_askYesNo("Confirm and process this return?")) {
        cout << "Return cancelled.\n";
        return;
    }

    // 1. Record the return.
    ReturnRecord rec;
    rec.returnId = sr_nextReturnId(db);
    rec.saleId = sale.saleId;
    rec.date = returnDate;
    rec.medicineId = item.medicineId;
    rec.quantity = qty;
    rec.refundAmount = refund;
    db.returnHistory.push_back(rec);

    // 2. Restore stock in a new, clearly identifiable batch (no other batch touched).
    Medicine& med = db.medicines[medIdx];
    Batch returnBatch;
    returnBatch.batchId = "RET-" + to_string(rec.returnId);
    returnBatch.quantity = qty;
    returnBatch.expiryDate = expiry;
    med.batches.push_back(returnBatch);
    recomputeTotalStock(med);
    med.unitsSold -= qty;
    if (med.unitsSold < 0) med.unitsSold = 0;

    // 3. Update the daily sales summary of the ORIGINAL sale date.
    bool dailyFound = false;
    for (size_t i = 0; i < db.dailySales.size(); ++i) {
        if (db.dailySales[i].date == sale.date) {
            db.dailySales[i].revenue -= refund;
            if (db.dailySales[i].revenue < 0.0) db.dailySales[i].revenue = 0.0;
            db.dailySales[i].unitsSold -= qty;
            if (db.dailySales[i].unitsSold < 0) db.dailySales[i].unitsSold = 0;
            dailyFound = true;
            break;
        }
    }

    // 4. Receipt status: fully refunded only when every item is fully returned.
    if (sr_saleFullyReturned(db, sale)) {
        sale.refunded = true;
    }

    cout << "\nReturn processed. Refund due to customer: " << fixed << setprecision(2)
         << refund << "\n";
    cout << "Stock restored as batch " << returnBatch.batchId << " (qty " << qty
         << ", expiry " << expiry << "). New total stock: " << med.totalStock << "\n";
    if (!dailyFound) {
        cout << "Note: no daily summary exists for " << sale.date
             << ", so no daily totals were changed.\n";
    }
    cout << (sale.refunded ? "The receipt is now fully refunded.\n"
                           : "The receipt is partially returned; remaining items "
                             "can still be returned later.\n");
}

}  // namespace

// ============================================================
// Public use-case functions
// ============================================================

void uc13_manageSuppliers(PharmacyState& db) {
    // Make the BST match db.suppliers exactly, using this file's ordering rule.
    sr_rebuildBST(db);

    while (true) {
        cout << "\n--- MANAGE SUPPLIERS ---\n"
             << "1. Add Supplier\n"
             << "2. Update Supplier\n"
             << "3. Delete Supplier\n"
             << "4. Search Supplier by ID\n"
             << "5. Search Supplier by Name\n"
             << "6. Display Suppliers A-Z\n"
             << "0. Back\n";
        int choice = readInt("Choose an option: ");
        switch (choice) {
            case 1: sr_addSupplier(db); break;
            case 2: sr_updateSupplier(db); break;
            case 3: sr_deleteSupplier(db); break;
            case 4: sr_searchSupplierById(db); break;
            case 5: sr_searchSupplierByName(db); break;
            case 6: sr_displaySuppliersAZ(db); break;
            case 0: return;
            default: cout << "Invalid option. Try again.\n";
        }
    }
}

void uc14_supplierMedicineLookup(const PharmacyState& db) {
    while (true) {
        cout << "\n--- SUPPLIER-MEDICINE NETWORK ---\n"
             << "1. Find Suppliers for a Medicine\n"
             << "2. Find Medicines from a Supplier\n"
             << "0. Back\n";
        int choice = readInt("Choose an option: ");
        switch (choice) {
            case 1: sr_lookupSuppliersForMedicine(db); break;
            case 2: sr_lookupMedicinesFromSupplier(db); break;
            case 0: return;
            default: cout << "Invalid option. Try again.\n";
        }
    }
}

void uc17_processReturnAndRefund(PharmacyState& db) {
    while (true) {
        cout << "\n--- RETURNS & REFUNDS ---\n"
             << "1. View Recent Receipts\n"
             << "2. Process a Return\n"
             << "3. View Return Log\n"
             << "0. Back\n";
        int choice = readInt("Choose an option: ");
        switch (choice) {
            case 1: sr_showRecentReceipts(db, 10); break;
            case 2: sr_processReturn(db); break;
            case 3: sr_showReturnLog(db); break;
            case 0: return;
            default: cout << "Invalid option. Try again.\n";
        }
    }
}
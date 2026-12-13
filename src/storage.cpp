#include "../include/Pharmacy.h"

#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {

std::string trimCR(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) {
        s.pop_back();
    }
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t')) {
        ++start;
    }
    return s.substr(start);
}

std::vector<std::string> split(const std::string& line, char delim) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, delim)) {
        parts.push_back(trimCR(item));
    }
    if (!line.empty() && line.back() == delim) {
        parts.push_back("");
    }
    return parts;
}

MedBSTNode* insertMedBSTInternal(MedBSTNode* node, int medId, const std::string& name) {
    if (!node) return new MedBSTNode(medId, name);
    if (name < node->medName) {
        node->left = insertMedBSTInternal(node->left, medId, name);
    } else {
        node->right = insertMedBSTInternal(node->right, medId, name);
    }
    return node;
}

SupplierBSTNode* insertSupBSTInternal(SupplierBSTNode* node, int supId, const std::string& name) {
    if (!node) return new SupplierBSTNode(supId, name);
    if (name < node->supplierName) {
        node->left = insertSupBSTInternal(node->left, supId, name);
    } else {
        node->right = insertSupBSTInternal(node->right, supId, name);
    }
    return node;
}

void freeMedBST(MedBSTNode* node) {
    if (!node) return;
    freeMedBST(node->left);
    freeMedBST(node->right);
    delete node;
}

void freeSupBST(SupplierBSTNode* node) {
    if (!node) return;
    freeSupBST(node->left);
    freeSupBST(node->right);
    delete node;
}

void freeCategoryTree(CategoryNode* node) {
    if (!node) return;
    for (size_t i = 0; i < node->children.size(); ++i) {
        freeCategoryTree(node->children[i]);
    }
    delete node;
}

int ensureAdjNode(std::vector<GraphAdjNode>& graph, int id, const std::string& label) {
    for (size_t i = 0; i < graph.size(); ++i) {
        if (graph[i].id == id) return static_cast<int>(i);
    }
    GraphAdjNode node;
    node.id = id;
    node.label = label;
    graph.push_back(node);
    return static_cast<int>(graph.size() - 1);
}

void addUniqueNeighbor(std::vector<int>& vec, int val) {
    for (size_t i = 0; i < vec.size(); ++i) {
        if (vec[i] == val) return;
    }
    vec.push_back(val);
}

int ensureCareNode(std::vector<CareNode>& graph, const std::string& label, int medId) {
    for (size_t i = 0; i < graph.size(); ++i) {
        if (graph[i].label == label && graph[i].medicineId == medId) {
            return static_cast<int>(i);
        }
    }
    CareNode node;
    node.label = label;
    node.medicineId = medId;
    graph.push_back(node);
    return static_cast<int>(graph.size() - 1);
}

void addGraphSeedNodes(PharmacyState& db) {
    db.substituteGraph.clear();
    db.symptomCareGraph.clear();
    db.supToMedGraph.clear();
    db.medToSupGraph.clear();

    for (size_t i = 0; i < db.medicines.size(); ++i) {
        ensureAdjNode(db.substituteGraph, db.medicines[i].id, db.medicines[i].name);
        ensureAdjNode(db.medToSupGraph, db.medicines[i].id, db.medicines[i].name);
    }
    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        ensureAdjNode(db.supToMedGraph, db.suppliers[i].id, db.suppliers[i].name);
    }
}

} // namespace

void recomputeTotalStock(Medicine& med) {
    int sum = 0;
    for (size_t i = 0; i < med.batches.size(); ++i) {
        if (med.batches[i].quantity > 0) {
            sum += med.batches[i].quantity;
        }
    }
    med.totalStock = sum;
}

int getTodayDateYYYYMMDD() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (!lt) return 20261208;
    int year = lt->tm_year + 1900;
    int month = lt->tm_mon + 1;
    int day = lt->tm_mday;
    return year * 10000 + month * 100 + day;
}

int findMedicineIndexByIdLinear(const PharmacyState& db, int medId) {
    for (size_t i = 0; i < db.medicines.size(); ++i) {
        if (db.medicines[i].id == medId) return static_cast<int>(i);
    }
    return -1;
}

int findSupplierIndexByIdLinear(const PharmacyState& db, int supId) {
    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        if (db.suppliers[i].id == supId) return static_cast<int>(i);
    }
    return -1;
}

void rebuildInitialTrees(PharmacyState& db) {
    freeMedBST(db.medBSTRoot);
    freeSupBST(db.supBSTRoot);
    freeCategoryTree(db.categoryRoot);
    db.medBSTRoot = nullptr;
    db.supBSTRoot = nullptr;
    db.categoryRoot = new CategoryNode("All Medicines");

    for (size_t i = 0; i < db.medicines.size(); ++i) {
        const Medicine& m = db.medicines[i];
        db.medBSTRoot = insertMedBSTInternal(db.medBSTRoot, m.id, m.name);

        CategoryNode* catNode = nullptr;
        for (size_t c = 0; c < db.categoryRoot->children.size(); ++c) {
            if (db.categoryRoot->children[c]->categoryName == m.category) {
                catNode = db.categoryRoot->children[c];
                break;
            }
        }
        if (!catNode) {
            catNode = new CategoryNode(m.category);
            db.categoryRoot->children.push_back(catNode);
        }
        catNode->medicineIds.push_back(m.id);
    }

    for (size_t i = 0; i < db.suppliers.size(); ++i) {
        db.supBSTRoot = insertSupBSTInternal(db.supBSTRoot, db.suppliers[i].id, db.suppliers[i].name);
    }
}

// If your storage.cpp already has a data-folder constant, use it here
// instead of the hard-coded path.
static const std::string RETURNS_FILE_PATH = "data/returns.csv";

void loadReturns(PharmacyState& db) {
    db.returnHistory.clear();
    std::ifstream in(RETURNS_FILE_PATH.c_str());
    if (!in.is_open()) {
        return;                      // missing file is fine: no returns yet
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.empty()) continue;
        if (line.compare(0, 8, "returnId") == 0) continue;   // header row

        std::stringstream ss(line);
        std::string f[6];
        int count = 0;
        while (count < 6 && std::getline(ss, f[count], ',')) {
            ++count;
        }
        if (count < 6) continue;     // malformed row: skip

        try {
            ReturnRecord r;
            r.returnId = std::stoi(f[0]);
            r.saleId = std::stoi(f[1]);
            r.date = std::stoi(f[2]);
            r.medicineId = std::stoi(f[3]);
            r.quantity = std::stoi(f[4]);
            r.refundAmount = std::stod(f[5]);
            db.returnHistory.push_back(r);
        } catch (...) {
            // skip unreadable row
        }
    }
}

bool saveReturns(const PharmacyState& db) {
    std::ofstream out(RETURNS_FILE_PATH.c_str());
    if (!out.is_open()) {
        std::cout << "Warning: could not write " << RETURNS_FILE_PATH << "\n";
        return false;
    }
    out << "returnId,saleId,date,medicineId,quantity,refundAmount\n";
    for (size_t i = 0; i < db.returnHistory.size(); ++i) {
        const ReturnRecord& r = db.returnHistory[i];
        out << r.returnId << "," << r.saleId << "," << r.date << ","
            << r.medicineId << "," << r.quantity << "," << std::fixed
            << std::setprecision(2) << r.refundAmount << "\n";
    }
    return true;
}


bool loadAllData(PharmacyState& db) {
    db.medicines.clear();
    db.suppliers.clear();
    db.salesHistory.clear();
    db.dailySales.clear();

    // 1. Load Suppliers
    {
        std::ifstream fin("data/suppliers.csv");
        if (!fin.is_open()) {
            std::cerr << "[Warning] Could not open data/suppliers.csv\n";
        } else {
            std::string line;
            std::getline(fin, line); // skip header
            while (std::getline(fin, line)) {
                line = trimCR(line);
                if (line.empty()) continue;
                auto cols = split(line, ',');
                if (cols.size() < 4) continue;
                Supplier s;
                s.id = std::stoi(cols[0]);
                s.name = cols[1];
                s.phone = cols[2];
                s.email = cols[3];
                db.suppliers.push_back(s);
            }
        }
    }

    // 2. Load Medicines
    {
        std::ifstream fin("data/medicines.csv");
        if (!fin.is_open()) {
            std::cerr << "[Warning] Could not open data/medicines.csv\n";
        } else {
            std::string line;
            std::getline(fin, line); // skip header
            while (std::getline(fin, line)) {
                line = trimCR(line);
                if (line.empty()) continue;
                auto cols = split(line, ',');
                if (cols.size() < 7) continue;
                Medicine m;
                m.id = std::stoi(cols[0]);
                m.name = cols[1];
                m.genericName = cols[2];
                m.category = cols[3];
                m.price = std::stod(cols[4]);
                m.supplierId = std::stoi(cols[5]);
                m.unitsSold = std::stoi(cols[6]);
                if (cols.size() >= 8 && !cols[7].empty()) {
                    auto batchTokens = split(cols[7], ';');
                    for (size_t i = 0; i < batchTokens.size(); ++i) {
                        if (batchTokens[i].empty()) continue;
                        auto bParts = split(batchTokens[i], ':');
                        if (bParts.size() == 3) {
                            Batch b;
                            b.batchId = bParts[0];
                            b.quantity = std::stoi(bParts[1]);
                            b.expiryDate = std::stoi(bParts[2]);
                            m.batches.push_back(b);
                        }
                    }
                }
                recomputeTotalStock(m);
                db.medicines.push_back(m);
            }
        }
    }

    // 3. Load Sales & Daily Logs
    {
        std::ifstream fin("data/sales.csv");
        if (!fin.is_open()) {
            std::cerr << "[Warning] Could not open data/sales.csv\n";
        } else {
            std::string line;
            std::getline(fin, line); // skip header
            int maxSaleId = 5000;
            while (std::getline(fin, line)) {
                line = trimCR(line);
                if (line.empty()) continue;
                auto cols = split(line, ',');
                if (cols.empty()) continue;
                if (cols[0] == "DAILY" && cols.size() >= 4) {
                    DailySale ds;
                    ds.date = std::stoi(cols[1]);
                    ds.revenue = std::stod(cols[2]);
                    ds.unitsSold = std::stoi(cols[3]);
                    db.dailySales.push_back(ds);
                } else if (cols[0] == "SALE" && cols.size() >= 7) {
                    SaleRecord sr;
                    sr.saleId = std::stoi(cols[1]);
                    if (sr.saleId > maxSaleId) maxSaleId = sr.saleId;
                    sr.date = std::stoi(cols[2]);
                    sr.customerName = cols[3];
                    sr.totalAmount = std::stod(cols[4]);
                    sr.refunded = (std::stoi(cols[5]) != 0);
                    auto itemTokens = split(cols[6], ';');
                    for (size_t i = 0; i < itemTokens.size(); ++i) {
                        if (itemTokens[i].empty()) continue;
                        auto ip = split(itemTokens[i], ':');
                        if (ip.size() == 3) {
                            SaleItem si;
                            si.medicineId = std::stoi(ip[0]);
                            si.quantity = std::stoi(ip[1]);
                            si.unitPrice = std::stod(ip[2]);
                            si.subtotal = si.quantity * si.unitPrice;
                            int idx = findMedicineIndexByIdLinear(db, si.medicineId);
                            si.medicineName = (idx >= 0) ? db.medicines[idx].name : ("Med#" + ip[0]);
                            sr.items.push_back(si);
                        }
                    }
                    db.salesHistory.push_back(sr);
                }
            }
            db.nextSaleId = maxSaleId + 1;
        }
    }

    // 4. Load Graphs (Substitutes, Symptom Care, Supplier-Medicine Links)
    addGraphSeedNodes(db);
    {
        std::ifstream fin("data/graphs.csv");
        if (!fin.is_open()) {
            std::cerr << "[Warning] Could not open data/graphs.csv\n";
        } else {
            std::string line;
            std::getline(fin, line); // skip header
            while (std::getline(fin, line)) {
                line = trimCR(line);
                if (line.empty()) continue;
                auto cols = split(line, ',');
                if (cols.size() < 3) continue;

                if (cols[0] == "SUB") {
                    int a = std::stoi(cols[1]);
                    int b = std::stoi(cols[2]);
                    int idxA = ensureAdjNode(db.substituteGraph, a, "Med#" + cols[1]);
                    int idxB = ensureAdjNode(db.substituteGraph, b, "Med#" + cols[2]);
                    addUniqueNeighbor(db.substituteGraph[idxA].neighborIds, b);
                    addUniqueNeighbor(db.substituteGraph[idxB].neighborIds, a);
                } else if (cols[0] == "CARE" && cols.size() >= 4) {
                    int medId = std::stoi(cols[3]);
                    int symIdx = ensureCareNode(db.symptomCareGraph, cols[1], -1);
                    int medIdx = ensureCareNode(db.symptomCareGraph, cols[2], medId);
                    addUniqueNeighbor(db.symptomCareGraph[symIdx].neighborIndices, medIdx);
                    addUniqueNeighbor(db.symptomCareGraph[medIdx].neighborIndices, symIdx);
                } else if (cols[0] == "SUP") {
                    int supId = std::stoi(cols[1]);
                    int medId = std::stoi(cols[2]);
                    int sGraphIdx = ensureAdjNode(db.supToMedGraph, supId, "Sup#" + cols[1]);
                    int mGraphIdx = ensureAdjNode(db.medToSupGraph, medId, "Med#" + cols[2]);
                    addUniqueNeighbor(db.supToMedGraph[sGraphIdx].neighborIds, medId);
                    addUniqueNeighbor(db.medToSupGraph[mGraphIdx].neighborIds, supId);

                    int supIdx = findSupplierIndexByIdLinear(db, supId);
                    if (supIdx >= 0) {
                        addUniqueNeighbor(db.suppliers[supIdx].suppliedMedicineIds, medId);
                    }
                }
            }
        }
    }

    loadReturns(db);
    rebuildInitialTrees(db);
    return true;
}

bool saveAllData(const PharmacyState& db) {
    // 1. Save Suppliers
    {
        std::ofstream fout("data/suppliers.csv");
        if (!fout.is_open()) return false;
        fout << "id,name,phone,email\n";
        for (size_t i = 0; i < db.suppliers.size(); ++i) {
            const Supplier& s = db.suppliers[i];
            fout << s.id << "," << s.name << "," << s.phone << "," << s.email << "\n";
        }
    }

    // 2. Save Medicines
    {
        std::ofstream fout("data/medicines.csv");
        if (!fout.is_open()) return false;
        fout << "id,name,genericName,category,price,supplierId,unitsSold,batches\n";
        for (size_t i = 0; i < db.medicines.size(); ++i) {
            const Medicine& m = db.medicines[i];
            fout << m.id << "," << m.name << "," << m.genericName << ","
                 << m.category << "," << std::fixed << std::setprecision(2) << m.price << ","
                 << m.supplierId << "," << m.unitsSold << ",";
            for (size_t b = 0; b < m.batches.size(); ++b) {
                if (b > 0) fout << ";";
                fout << m.batches[b].batchId << ":" << m.batches[b].quantity << ":" << m.batches[b].expiryDate;
            }
            fout << "\n";
        }
    }

    // 3. Save Sales & Daily Logs
    {
        std::ofstream fout("data/sales.csv");
        if (!fout.is_open()) return false;
        fout << "type,date_or_saleId,col3,col4,col5,col6\n";
        for (size_t i = 0; i < db.dailySales.size(); ++i) {
            const DailySale& ds = db.dailySales[i];
            fout << "DAILY," << ds.date << "," << std::fixed << std::setprecision(2) << ds.revenue
                 << "," << ds.unitsSold << ",,\n";
        }
        for (size_t i = 0; i < db.salesHistory.size(); ++i) {
            const SaleRecord& sr = db.salesHistory[i];
            fout << "SALE," << sr.saleId << "," << sr.date << "," << sr.customerName << ","
                 << std::fixed << std::setprecision(2) << sr.totalAmount << ","
                 << (sr.refunded ? 1 : 0) << ",";
            for (size_t j = 0; j < sr.items.size(); ++j) {
                if (j > 0) fout << ";";
                fout << sr.items[j].medicineId << ":" << sr.items[j].quantity << ":"
                     << std::fixed << std::setprecision(2) << sr.items[j].unitPrice;
            }
            fout << "\n";
        }
    }

    if (!saveReturns(db)) {
        return false;
    }

    return true;
}

void cleanupMemory(PharmacyState& db) {
    freeMedBST(db.medBSTRoot);
    freeSupBST(db.supBSTRoot);
    freeCategoryTree(db.categoryRoot);
    db.medBSTRoot = nullptr;
    db.supBSTRoot = nullptr;
    db.categoryRoot = nullptr;
}

int readInt(const std::string& prompt) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << "Invalid integer. Please try again.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

double readDouble(const std::string& prompt) {
    double val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << "Invalid number. Please try again.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

std::string readLine(const std::string& prompt) {
    std::string line;
    std::cout << prompt;
    std::getline(std::cin, line);
    return trimCR(line);
}

void printMedicineHeader() {
    std::cout << std::left
              << std::setw(6) << "ID"
              << std::setw(25) << "Name"
              << std::setw(14) << "Category"
              << std::setw(9) << "Price"
              << std::setw(8) << "Stock"
              << std::setw(8) << "Sold"
              << "SupID\n";
    std::cout << std::string(76, '-') << "\n";
}

void printMedicineRow(const Medicine& med) {
    std::cout << std::left
              << std::setw(6) << med.id
              << std::setw(25) << med.name.substr(0, 24)
              << std::setw(14) << med.category.substr(0, 13)
              << "$" << std::setw(8) << std::fixed << std::setprecision(2) << med.price
              << std::setw(8) << med.totalStock
              << std::setw(8) << med.unitsSold
              << med.supplierId << "\n";
}

void printSupplierHeader() {
    std::cout << std::left
              << std::setw(6) << "ID"
              << std::setw(28) << "Company Name"
              << std::setw(18) << "Phone"
              << "Email\n";
    std::cout << std::string(76, '-') << "\n";
}

void printSupplierRow(const Supplier& sup) {
    std::cout << std::left
              << std::setw(6) << sup.id
              << std::setw(28) << sup.name.substr(0, 27)
              << std::setw(18) << sup.phone
              << sup.email << "\n";
}

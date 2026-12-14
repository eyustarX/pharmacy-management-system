#include "../include/Pharmacy.h"
#include <iostream>
#include <iomanip>
#include <chrono>

// ============================================================================
// File Owner: Ewenetu-Yemaneberhan
// Issues: #8 [UC-15], #9 [UC-16], #10 [UC-18]
// ============================================================================


bool comesBefore(const Medicine& a, const Medicine& b, int sortOption, bool ascending) {

    switch (sortOption) {
        case 1:
            return ascending ? a.name < b.name : a.name > b.name;

        case 2:
            return ascending ? a.price < b.price : a.price > b.price;

        case 3:
            return ascending ? a.totalStock < b.totalStock
                             : a.totalStock > b.totalStock;

        case 4:
            return ascending ? a.unitsSold < b.unitsSold
                             : a.unitsSold > b.unitsSold;

        default:
            return false;
    }
}


void clearInputError() {
    std::cin.clear();
    std::cin.ignore(10000, '\n');
}


void bubbleSort(std::vector<Medicine>& medicines, int sortOption, bool ascending, long long& comparisons) {
    int n = static_cast<int>(medicines.size());

    for (int i = 0; i < n - 1; i++) {

        for (int j = 0; j < n - i - 1; j++) {

            comparisons++;

            if (comesBefore(medicines[j + 1], medicines[j], sortOption, ascending)) {
                Medicine temp = medicines[j];
                medicines[j] = medicines[j + 1];
                medicines[j + 1] = temp;
            }
        }
    }
}


void selectionSort(std::vector<Medicine>& medicines, int sortOption, bool ascending, long long& comparisons) {
    int n = static_cast<int>(medicines.size());

    for (int i = 0; i < n - 1; i++) {

        int selectedIndex = i;

        // Find the best element in the remaining unsorted portion
        for (int j = i + 1; j < n; j++) {

            comparisons++;

            if (comesBefore( medicines[j], medicines[selectedIndex], sortOption, ascending)) {
                selectedIndex = j;
            }
        }

        // Place the selected element in its correct position
        if (selectedIndex != i) {
            Medicine temp = medicines[i];
            medicines[i] = medicines[selectedIndex];
            medicines[selectedIndex] = temp;
        }
    }
}


void insertionSort(std::vector<Medicine>& medicines, int sortOption, bool ascending, long long& comparisons) {
    int n = static_cast<int>(medicines.size());

    for (int i = 1; i < n; i++) {

        Medicine key = medicines[i];
        int j = i - 1;

        // Move elements that should come after key one position forward
        while (j >= 0) {

            comparisons++;

            if (comesBefore(key, medicines[j], sortOption, ascending)) {

                medicines[j + 1] = medicines[j];
                j--;

            } else {
                break;
            }
        }

        // Insert key into its correct position
        medicines[j + 1] = key;
    }
}


void merge(std::vector<Medicine>& medicines, int left, int mid, int right, int sortOption, bool ascending, long long& comparisons) {
    int leftSize = mid - left + 1;
    int rightSize = right - mid;

    std::vector<Medicine> leftPart(leftSize);
    std::vector<Medicine> rightPart(rightSize);

    // Copy the two portions into temporary vectors
    for (int i = 0; i < leftSize; i++) {
        leftPart[i] = medicines[left + i];
    }

    for (int j = 0; j < rightSize; j++) {
        rightPart[j] = medicines[mid + 1 + j];
    }

    int i = 0;
    int j = 0;
    int k = left;

    // Compare and merge elements in sorted order
    while (i < leftSize && j < rightSize) {

        comparisons++;

        if (comesBefore(
                leftPart[i],
                rightPart[j],
                sortOption,
                ascending
            )) {

            medicines[k] = leftPart[i];
            i++;

        } else {

            medicines[k] = rightPart[j];
            j++;
        }

        k++;
    }

    // Copy any remaining elements from the left portion
    while (i < leftSize) {
        medicines[k] = leftPart[i];
        i++;
        k++;
    }

    // Copy any remaining elements from the right portion
    while (j < rightSize) {
        medicines[k] = rightPart[j];
        j++;
        k++;
    }
}


void mergeSort(std::vector<Medicine>& medicines, int left, int right, int sortOption, bool ascending, long long& comparisons) {
    if (left >= right) {
        return;
    }

    int mid = left + (right - left) / 2;

    // Divide the left half
    mergeSort(
        medicines, left, mid,
        sortOption, ascending, comparisons
    );

    // Divide the right half
    mergeSort(
        medicines, mid + 1, right,
        sortOption, ascending, comparisons
    );

    // Merge the two sorted halves
    merge(
        medicines, left, mid, right,
        sortOption, ascending, comparisons
    );
}


void runSortingAlgorithm(std::vector<Medicine>& medicines, int algorithm, int sortOption, bool ascending, long long& comparisons) {
    switch (algorithm) {
        case 1:
            bubbleSort(medicines, sortOption, ascending, comparisons);
            break;

        case 2:
            selectionSort(medicines, sortOption, ascending, comparisons);
            break;

        case 3:
            insertionSort(medicines, sortOption, ascending, comparisons);
            break;

        case 4:
            if (!medicines.empty()) {
                mergeSort(medicines, 0, static_cast<int>(medicines.size()) - 1, sortOption, ascending, comparisons);
            }
            break;
    }
}


void insertIntoMaxHeap(std::vector<int>& heap, int medicineIndex, const std::vector<Medicine>& medicines) {
    heap.push_back(medicineIndex);

    int current = static_cast<int>(heap.size()) - 1;

    while (current > 0) {
        int parent = (current - 1) / 2;

        if (medicines[heap[current]].unitsSold >
            medicines[heap[parent]].unitsSold) {

            int temp = heap[current];
            heap[current] = heap[parent];
            heap[parent] = temp;

            current = parent;
        } else {
            break;
        }
    }
}


int extractMaxFromHeap(std::vector<int>& heap, const std::vector<Medicine>& medicines) {
    int maxIndex = heap[0];

    heap[0] = heap.back();
    heap.pop_back();

    int current = 0;
    int size = static_cast<int>(heap.size());

    while (true) {
        int leftChild = 2 * current + 1;
        int rightChild = 2 * current + 2;
        int largest = current;

        if (leftChild < size &&
            medicines[heap[leftChild]].unitsSold >
            medicines[heap[largest]].unitsSold) {
            largest = leftChild;
        }

        if (rightChild < size &&
            medicines[heap[rightChild]].unitsSold >
            medicines[heap[largest]].unitsSold) {
            largest = rightChild;
        }

        if (largest == current) {
            break;
        }

        int temp = heap[current];
        heap[current] = heap[largest];
        heap[largest] = temp;

        current = largest;
    }

    return maxIndex;
}


void displayTopKBestSellers(const PharmacyState& db) {
    int k;

    std::cout << "\nEnter the number of top-selling medicines (K): ";

    if (!(std::cin >> k)) {
        std::cout << "Invalid input. Please enter a number.\n";
        clearInputError();
        return;
    }

    if (k <= 0) {
        std::cout << "K must be greater than zero.\n";
        return;
    }

    if (db.medicines.empty()) {
        std::cout << "\nNo medicines available.\n";
        return;
    }

    std::vector<int> maxHeap;

    for (int i = 0; i < static_cast<int>(db.medicines.size()); i++) {
        insertIntoMaxHeap(maxHeap, i, db.medicines);
    }

    int resultCount = k;
    if (resultCount > static_cast<int>(db.medicines.size())) {
        resultCount = static_cast<int>(db.medicines.size());
    }

    std::cout << "\n========== TOP " << resultCount
              << " BEST-SELLING MEDICINES ==========\n";

    std::cout << std::left
              << std::setw(8) << "Rank"
              << std::setw(30) << "Medicine"
              << "Units Sold\n";

    for (int i = 0; i < resultCount; i++) {
        int medicineIndex = extractMaxFromHeap(maxHeap, db.medicines);

        const Medicine& med = db.medicines[medicineIndex];

        std::cout << std::left
                  << std::setw(8) << (i + 1)
                  << std::setw(30) << med.name
                  << med.unitsSold << "\n";
    }

    std::cout << "===========================================\n";
}


void uc15_stockSalesReportsAndSortBenchmark(const PharmacyState& db) {

    // 1. Initialize summary variables
    int totalMedicines = static_cast<int>(db.medicines.size());
    int totalShelfUnits = 0;
    double totalInventoryValue = 0.0;
    int outOfStockCount = 0;
    int totalUnitsSold = 0;
    double totalRevenue = 0.0;

    // 2. Calculate inventory-related statistics
    for (const Medicine& med : db.medicines) {

        totalShelfUnits += med.totalStock;

        totalInventoryValue += med.totalStock * med.price;

        if (med.totalStock == 0) {
            outOfStockCount++;
        }

        totalUnitsSold += med.unitsSold;
    }

    // 3. Calculate total revenue from daily sales summaries
    for (const DailySale& sale : db.dailySales) {
        totalRevenue += sale.revenue;
    }

    // 4. Display the report
    std::cout << "\n========== STOCK & SALES SUMMARY ==========\n";

    std::cout << "Total distinct medicines: " << totalMedicines << "\n";
    std::cout << "Total shelf units: " << totalShelfUnits << "\n";

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Total inventory value: " << totalInventoryValue << "\n";
    std::cout << "Out-of-stock medicines: " << outOfStockCount << "\n";
    std::cout << "Total units sold: " << totalUnitsSold << "\n";
    std::cout << "Total revenue: " << totalRevenue << "\n";

    std::cout << "===========================================\n";

    std::cout << "\n========== TOP-K BEST SELLERS ==========\n";
    displayTopKBestSellers(db);

    int sortOption;
    int direction;
    int algorithm;

    std::cout << "\n========== MEDICINE SORTING ==========\n";
    std::cout << "Sort by:\n";
    std::cout << "1. Name\n";
    std::cout << "2. Price\n";
    std::cout << "3. Stock\n";
    std::cout << "4. Units Sold\n";
    std::cout << "Choose criterion: ";

    if (!(std::cin >> sortOption)) {
    std::cout << "Invalid input. Please enter a number.\n";
    clearInputError();
    return;
    }

    if (sortOption < 1 || sortOption > 4) {
        std::cout << "Invalid sorting criterion.\n";
        return;
    }

    std::cout << "\nOrder:\n";
    std::cout << "1. Ascending\n";
    std::cout << "2. Descending\n";
    std::cout << "Choose order: ";

    if (!(std::cin >> direction)) {
    std::cout << "Invalid input. Please enter a number.\n";
    clearInputError();
    return;
    }

    if (direction < 1 || direction > 2) {
        std::cout << "Invalid sorting order.\n";
        return;
    }

    bool ascending = (direction == 1);

    std::cout << "\nAlgorithm:\n";
    std::cout << "1. Bubble Sort\n";
    std::cout << "2. Selection Sort\n";
    std::cout << "3. Insertion Sort\n";
    std::cout << "4. Merge Sort\n";
    std::cout << "5. Benchmark All Algorithms\n";
    std::cout << "Choose option: ";

    if (!(std::cin >> algorithm)) {
    std::cout << "Invalid input. Please enter a number.\n";
    clearInputError();
    return;
    }

    if (algorithm < 1 || algorithm > 5) {
        std::cout << "Invalid algorithm choice.\n";
        return;
    }

    if (algorithm <= 4) {
    std::vector<Medicine> sortedMedicines = db.medicines;
    long long comparisons = 0;

    auto start = std::chrono::high_resolution_clock::now();

    runSortingAlgorithm(
        sortedMedicines,
        algorithm,
        sortOption,
        ascending,
        comparisons
    );

    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::micro> elapsed = end - start;

    const char* algorithmNames[] = {
        "Bubble Sort",
        "Selection Sort",
        "Insertion Sort",
        "Merge Sort"
    };

    std::cout << "\n========== SORTING RESULT ==========\n";
    std::cout << "Algorithm: " << algorithmNames[algorithm - 1] << "\n";
    std::cout << "Comparisons: " << comparisons << "\n";
    std::cout << "Execution time: " << elapsed.count() << " microseconds\n";

    std::cout << "\nSorted Medicines:\n";

    for (const Medicine& med : sortedMedicines) {
        std::cout << med.id << " | "
                  << med.name << " | "
                  << med.price << " | "
                  << med.totalStock << " | "
                  << med.unitsSold << "\n";
    }

    std::cout << "====================================\n";
    }

    else {
    const char* algorithmNames[] = {"Bubble Sort", "Selection Sort", "Insertion Sort", "Merge Sort"};

    std::cout << "\n========== SORT BENCHMARK ==========\n";
    std::cout << std::left
              << std::setw(20) << "Algorithm"
              << std::setw(20) << "Comparisons"
              << "Time (microseconds)\n";

    for (int i = 1; i <= 4; i++) {
        std::vector<Medicine> benchmarkData = db.medicines;
        long long comparisons = 0;

        auto start = std::chrono::high_resolution_clock::now();

        runSortingAlgorithm(
            benchmarkData,
            i,
            sortOption,
            ascending,
            comparisons
        );

        auto end = std::chrono::high_resolution_clock::now();

        std::chrono::duration<double, std::micro> elapsed = end - start;

        std::cout << std::left
                  << std::setw(20) << algorithmNames[i - 1]
                  << std::setw(20) << comparisons
                  << elapsed.count() << "\n";
    }

    std::cout << "====================================\n";
}

}


bool isValidDate(int date) {
    int year = date / 10000;
    int month = (date / 100) % 100;
    int day = date % 100;

    if (year < 1 || month < 1 || month > 12) {
        return false;
    }

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    // Check whether the year is a leap year.
    bool leapYear =
        (year % 400 == 0) ||
        (year % 4 == 0 && year % 100 != 0);

    if (leapYear) {
        daysInMonth[1] = 29;
    }

    return day >= 1 && day <= daysInMonth[month - 1];
}


void uc16_salesTrendsAndDateRevenue(const PharmacyState& db) {

    if (db.dailySales.empty()) {
        std::cout << "\nNo daily sales records available.\n";
        return;
    }

    double totalRevenue = 0.0;
    int totalUnitsSold = 0;

    int highestRevenueDate = db.dailySales[0].date;
    double highestRevenue = db.dailySales[0].revenue;

    std::cout << "\n========== DAILY SALES TRENDS ==========\n";
    std::cout << std::left
              << std::setw(12) << "Date"
              << std::setw(18) << "Revenue"
              << "Units Sold\n";

    for (const DailySale& sale : db.dailySales) {

        totalRevenue += sale.revenue;
        totalUnitsSold += sale.unitsSold;

        if (sale.revenue > highestRevenue) {
            highestRevenue = sale.revenue;
            highestRevenueDate = sale.date;
        }

        std::cout << std::left
                  << std::setw(12) << sale.date
                  << std::setw(18) << std::fixed
                  << std::setprecision(2) << sale.revenue
                  << sale.unitsSold << "\n";
    }

    double averageRevenue =
        totalRevenue / db.dailySales.size();

    std::cout << "\n========== SALES TREND SUMMARY ==========\n";
    std::cout << "Number of recorded days: "
              << db.dailySales.size() << "\n";
    std::cout << "Total revenue: "
              << totalRevenue << "\n";
    std::cout << "Total units sold: "
              << totalUnitsSold << "\n";
    std::cout << "Average daily revenue: "
              << averageRevenue << "\n";
    std::cout << "Highest revenue: "
              << highestRevenue << "\n";
    std::cout << "Date of highest revenue: "
              << highestRevenueDate << "\n";
    std::cout << "=========================================\n";

    int startDate, endDate;

    std::cout << "\n========== DATE-RANGE REVENUE ==========\n";

    std::cout << "Enter start date (YYYYMMDD): ";

    if (!(std::cin >> startDate)) {
        std::cout << "Invalid input. Please enter numeric dates.\n";
        clearInputError();
        return;
    }

    std::cout << "Enter end date (YYYYMMDD): ";

    if (!(std::cin >> endDate)) {
        std::cout << "Invalid input. Please enter numeric dates.\n";
        clearInputError();
        return;
    }

    if (!isValidDate(startDate) || !isValidDate(endDate)) {
        std::cout << "Invalid date. Please enter valid calendar dates.\n";
        return;
    }

    if (startDate > endDate) {
        std::cout << "Invalid range: start date must not be after end date.\n";
        return;
    }

    double rangeRevenue = 0.0;
    int rangeUnitsSold = 0;
    int recordedDays = 0;

    for (const DailySale& sale : db.dailySales) {

        if (sale.date >= startDate && sale.date <= endDate) {
            rangeRevenue += sale.revenue;
            rangeUnitsSold += sale.unitsSold;
            recordedDays++;
        }
    }

    std::cout << "\n========== DATE-RANGE RESULTS ==========\n";

    if (recordedDays == 0) {
        std::cout << "No sales records found within this date range.\n";
    } else {
        std::cout << "Start date: " << startDate << "\n";
        std::cout << "End date: " << endDate << "\n";
        std::cout << "Recorded days: " << recordedDays << "\n";
        std::cout << "Total revenue: "
                << rangeRevenue << "\n";
        std::cout << "Total units sold: "
                << rangeUnitsSold << "\n";
    }

    std::cout << "========================================\n";

    double targetRevenue;

    std::cout << "\n========== REVENUE TARGET SEARCH ==========\n";
    std::cout << "Enter target revenue: ";

    if (!(std::cin >> targetRevenue)) {
        std::cout << "Invalid input. Please enter a numeric revenue target.\n";
        clearInputError();
        return;
    }

    if (targetRevenue <= 0) {
        std::cout << "Target revenue must be greater than zero.\n";
        return;
    }

    int left = 0;
    double windowRevenue = 0.0;

    int bestStart = -1;
    int bestEnd = -1;
    int bestLength = static_cast<int>(db.dailySales.size()) + 1;
    double bestRevenue = 0.0;

    for (int right = 0; right < static_cast<int>(db.dailySales.size()); right++) {

        windowRevenue += db.dailySales[right].revenue;

        while (windowRevenue >= targetRevenue && left <= right) {

            int currentLength = right - left + 1;

            if (currentLength < bestLength) {
                bestLength = currentLength;
                bestStart = left;
                bestEnd = right;
                bestRevenue = windowRevenue;
            }

            windowRevenue -= db.dailySales[left].revenue;
            left++;
        }
    }

    if (bestStart == -1) {
        std::cout << "No consecutive period reached the target revenue.\n";
    } else {
        std::cout << "\nShortest qualifying period:\n";
        std::cout << "Start date: "
                << db.dailySales[bestStart].date << "\n";
        std::cout << "End date: "
                << db.dailySales[bestEnd].date << "\n";
        std::cout << "Number of days: "
                << bestLength << "\n";
        std::cout << "Revenue: "
                << bestRevenue << "\n";
    }

    std::cout << "===========================================\n";
}


int calculateUsableStock(const Medicine& med, int todayDate) {
    int usableStock = 0;

    for (const Batch& batch : med.batches) {
        if (batch.quantity > 0 && batch.expiryDate >= todayDate) {
            usableStock += batch.quantity;
        }
    }

    return usableStock;
}


struct RestockCandidate {
    int medicineIndex;
    int usableStock;
};


struct RestockOrder {
    int medicineIndex;
    int orderedQuantity;
    double unitCost;
    double totalCost;
};


struct SupplierGraphNode {
    int id;
    bool isSupplier;
};


struct SupplierOrderGroup {
    int supplierId;
    std::vector<RestockOrder> orders;
    double totalCost;
};


bool hasHigherPriority(const RestockCandidate& a, const RestockCandidate& b) {
    if (a.usableStock != b.usableStock) {
        return a.usableStock < b.usableStock;
    }

    return a.medicineIndex < b.medicineIndex;
}


void insertMinHeap(std::vector<RestockCandidate>& heap, const RestockCandidate& candidate) {

    heap.push_back(candidate);

    int current = static_cast<int>(heap.size()) - 1;

    while (current > 0) {

        int parent = (current - 1) / 2;

        if (hasHigherPriority(heap[current], heap[parent])) {
            RestockCandidate temp = heap[current];
            heap[current] = heap[parent];
            heap[parent] = temp;

            current = parent;
        }
        else {
            break;
        }
    }
}


RestockCandidate extractMinHeap(std::vector<RestockCandidate>& heap) {

    RestockCandidate minimum = heap[0];

    heap[0] = heap.back();
    heap.pop_back();

    int current = 0;
    int size = static_cast<int>(heap.size());

    while (true) {

        int leftChild = 2 * current + 1;
        int rightChild = 2 * current + 2;
        int smallest = current;

        if (leftChild < size &&
            hasHigherPriority(heap[leftChild], heap[smallest])) {
            smallest = leftChild;
        }

        if (rightChild < size &&
            hasHigherPriority(heap[rightChild], heap[smallest])) {
            smallest = rightChild;
        }

        if (smallest != current) {
            RestockCandidate temp = heap[current];
            heap[current] = heap[smallest];
            heap[smallest] = temp;
            
            current = smallest;
        }
        else {
            break;
        }
    }

    return minimum;
}


void buildRestockHeap(const PharmacyState& db, std::vector<RestockCandidate>& heap, int todayDate) {

    for (int i = 0; i < static_cast<int>(db.medicines.size()); i++) {

        int usableStock = calculateUsableStock(db.medicines[i], todayDate);

        if (usableStock <= 10) {

            RestockCandidate candidate;
            candidate.medicineIndex = i;
            candidate.usableStock = usableStock;

            insertMinHeap(heap, candidate);
        }
    }
}


int findSupplierGraphIndex(const PharmacyState& db, int supplierId) {

    for (int i = 0; i < static_cast<int>(db.supToMedGraph.size()); i++) {

        if (db.supToMedGraph[i].id == supplierId) {
            return i;
        }
    }

    return -1;
}


int findMedicineSupplierGraphIndex(const PharmacyState& db, int medicineId) {

    for (int i = 0; i < static_cast<int>(db.medToSupGraph.size()); i++) {

        if (db.medToSupGraph[i].id == medicineId) {
            return i;
        }
    }

    return -1;
}


std::string getSupplierName(const PharmacyState& db, int supplierId) {

    for (const Supplier& supplier : db.suppliers) {

        if (supplier.id == supplierId) {
            return supplier.name;
        }
    }

    return "Unknown Supplier";
}


std::vector<int> getConnectedMedicinesBFS(const PharmacyState& db, int startingSupplierId) {

    std::vector<int> connectedMedicines;
    std::vector<int> visitedSuppliers;
    std::vector<int> visitedMedicines;
    std::vector<SupplierGraphNode> queue;

    queue.push_back({startingSupplierId, true});
    visitedSuppliers.push_back(startingSupplierId);

    int front = 0;

    while (front < static_cast<int>(queue.size())) {

        SupplierGraphNode current = queue[front];
        front++;

        if (current.isSupplier) {

            int graphIndex = findSupplierGraphIndex(db, current.id);

            if (graphIndex == -1) {
                continue;
            }

            const GraphAdjNode& node = db.supToMedGraph[graphIndex];

            for (int medicineId : node.neighborIds) {

                bool alreadyVisited = false;

                for (int id : visitedMedicines) {
                    if (id == medicineId) {
                        alreadyVisited = true;
                        break;
                    }
                }

                if (!alreadyVisited) {
                    visitedMedicines.push_back(medicineId);
                    connectedMedicines.push_back(medicineId);
                    queue.push_back({medicineId, false});
                }
            }
        }
        else {

            int graphIndex =
                findMedicineSupplierGraphIndex(db, current.id);

            if (graphIndex == -1) {
                continue;
            }

            const GraphAdjNode& node = db.medToSupGraph[graphIndex];

            for (int supplierId : node.neighborIds) {

                bool alreadyVisited = false;

                for (int id : visitedSuppliers) {
                    if (id == supplierId) {
                        alreadyVisited = true;
                        break;
                    }
                }

                if (!alreadyVisited) {
                    visitedSuppliers.push_back(supplierId);
                    queue.push_back({supplierId, true});
                }
            }
        }
    }

    return connectedMedicines;
}


bool isPreferredSupplierConnected(const PharmacyState& db, const Medicine& med) {

    // Check Medicine -> Supplier relationship
    int medicineGraphIndex =
        findMedicineSupplierGraphIndex(db, med.id);

    if (medicineGraphIndex == -1) {
        return false;
    }

    bool medicineToSupplier = false;

    const GraphAdjNode& medicineNode =
        db.medToSupGraph[medicineGraphIndex];

    for (int supplierId : medicineNode.neighborIds) {

        if (supplierId == med.supplierId) {
            medicineToSupplier = true;
            break;
        }
    }

    if (!medicineToSupplier) {
        return false;
    }

    // Check Supplier -> Medicine relationship
    int supplierGraphIndex =
        findSupplierGraphIndex(db, med.supplierId);

    if (supplierGraphIndex == -1) {
        return false;
    }

    bool supplierToMedicine = false;

    const GraphAdjNode& supplierNode =
        db.supToMedGraph[supplierGraphIndex];

    for (int medicineId : supplierNode.neighborIds) {

        if (medicineId == med.id) {
            supplierToMedicine = true;
            break;
        }
    }

    return supplierToMedicine;
}


void displaySupplierOrderGroups(const PharmacyState& db, const std::vector<SupplierOrderGroup>& groups) {

    std::cout << "\n========== SUPPLIER ORDER GROUPS ==========\n";

    if (groups.empty()) {
        std::cout << "No supplier orders available.\n";
        return;
    }

    for (const SupplierOrderGroup& group : groups) {

        std::cout << "\nSupplier: "
                  << getSupplierName(db, group.supplierId)
                  << " (ID: " << group.supplierId << ")\n";

        std::cout << std::left
                  << std::setw(8) << "ID"
                  << std::setw(25) << "Medicine"
                  << std::setw(12) << "Quantity"
                  << std::setw(15) << "Unit Cost"
                  << "Total Cost\n";

        for (const RestockOrder& order : group.orders) {

            const Medicine& med =
                db.medicines[order.medicineIndex];

            std::cout << std::left
                      << std::setw(8) << med.id
                      << std::setw(25) << med.name
                      << std::setw(12) << order.orderedQuantity
                      << std::setw(15) << std::fixed
                      << std::setprecision(2) << order.unitCost
                      << order.totalCost << "\n";
        }

        std::cout << "Supplier order total: "
                  << std::fixed << std::setprecision(2)
                  << group.totalCost << "\n";
    }

    std::cout << "===========================================\n";
}


bool supplierExists(const PharmacyState& db, int supplierId) {
    for (const Supplier& supplier : db.suppliers) {
        if (supplier.id == supplierId) {
            return true;
        }
    }

    return false;
}


std::vector<SupplierOrderGroup> buildValidatedSupplierGroups(const PharmacyState& db, const std::vector<RestockOrder>& proposedOrders) {

    std::vector<SupplierOrderGroup> validGroups;

    for (const RestockOrder& order : proposedOrders) {

        const Medicine& med = db.medicines[order.medicineIndex];

        if (med.supplierId <= 0) {
            std::cout << "\nWARNING: " << med.name
                      << " has no preferred supplier assigned.\n";
            continue;
        }

        if (!supplierExists(db, med.supplierId)) {
            std::cout << "\nWARNING: Preferred supplier ID "
                    << med.supplierId << " for " << med.name
                    << " does not exist in the supplier records.\n";
            continue;
        }

        std::vector<int> connectedMedicines = getConnectedMedicinesBFS(db, med.supplierId);

        bool medicineConnected = false;

        for (int medicineId : connectedMedicines) {

            if (medicineId == med.id) {
                medicineConnected = true;
                break;
            }
        }

        if (!medicineConnected || !isPreferredSupplierConnected(db, med)) {
        std::cout << "\nWARNING: Preferred supplier "
                << med.supplierId << " for " << med.name
                << " is not directly connected in the supplier graph.\n";
        continue;
        }

        int groupIndex = -1;

        for (int i = 0; i < static_cast<int>(validGroups.size()); i++) {

            if (validGroups[i].supplierId == med.supplierId) {
                groupIndex = i;
                break;
            }
        }

        if (groupIndex == -1) {

            SupplierOrderGroup newGroup;
            newGroup.supplierId = med.supplierId;
            newGroup.totalCost = 0.0;

            validGroups.push_back(newGroup);

            groupIndex = static_cast<int>(validGroups.size()) - 1;
        }

        validGroups[groupIndex].orders.push_back(order);
        validGroups[groupIndex].totalCost += order.totalCost;
    }

    return validGroups;
}


void displayMedicineSuppliers(const PharmacyState& db, const Medicine& med) {

    int preferredSupplierId = med.supplierId;

    int graphIndex = findMedicineSupplierGraphIndex(db, med.id);

    std::cout << "\nPreferred Supplier: ";

    if (preferredSupplierId > 0) {
        std::cout << getSupplierName(db, preferredSupplierId)
                  << " (ID: " << preferredSupplierId << ")";
    }
    else {
        std::cout << "Not assigned";
    }

    if (graphIndex == -1) {
        std::cout << "\nSupplier graph relationship: Missing\n";
        return;
    }

    const GraphAdjNode& node = db.medToSupGraph[graphIndex];

    std::cout << "\nAlternative Suppliers: ";

    bool foundAlternative = false;

    for (int supplierId : node.neighborIds) {

        if (supplierId == preferredSupplierId) {
            continue;
        }

        if (foundAlternative) {
            std::cout << ", ";
        }

        std::cout << getSupplierName(db, supplierId)
                  << " (ID: " << supplierId << ")";

        foundAlternative = true;
    }

    if (!foundAlternative) {
        std::cout << "None";
    }

    std::cout << "\n";
}


void uc18_budgetRestockPlanner(const PharmacyState& db) {

    int todayDate = getTodayDateYYYYMMDD();

    std::vector<RestockCandidate> heap;

    buildRestockHeap(db, heap, todayDate);

    if (heap.empty()) {
    std::cout << "\nNo medicines require restocking.\n";
    return;
    }

    double budget;

    std::cout << "\nEnter available restocking budget: ";
    while (!(std::cin >> budget) || budget < 0) {

        std::cout << "Invalid budget. Enter a non-negative number: ";

        clearInputError();
    }

    double remainingBudget = budget;
    double totalEstimatedCost = 0.0;

    int totalUnitsOrdered = 0;
    int fullyFulfilled = 0;
    int partiallyFulfilled = 0;
    int unfulfilled = 0;
    std::vector<RestockOrder> proposedOrders;

    std::cout << "\n========== RESTOCK ALLOCATION ==========\n";

    std::cout << std::left
            << std::setw(8) << "ID"
            << std::setw(25) << "Medicine"
            << std::setw(12) << "Usable"
            << std::setw(12) << "Required"
            << std::setw(12) << "Ordered"
            << std::setw(15) << "Unit Cost"
            << std::setw(15) << "Total Cost"
            << "Status\n";

    while (!heap.empty()) {

        RestockCandidate candidate = extractMinHeap(heap);

        const Medicine& med = db.medicines[candidate.medicineIndex];

        if (!isPreferredSupplierConnected(db, med) || !supplierExists(db, med.supplierId)) {

        std::cout << "\nWARNING: Invalid preferred supplier relationship for "
                << med.name << ". Skipping allocation.\n";

        unfulfilled++;
        continue;
        }

        int reorderQuantity = 20 - candidate.usableStock;

        double unitCost = med.price;
        if (unitCost <= 0) {
            std::cout << "\nWARNING: Invalid unit cost for "
                    << med.name << ". Skipping allocation.\n";

            unfulfilled++;
            continue;
        }
        double fullCost = reorderQuantity * unitCost;

        int orderedQuantity = 0;

        if (remainingBudget >= fullCost) {

            orderedQuantity = reorderQuantity;
            fullyFulfilled++;

        }
        else if (remainingBudget >= unitCost) {

            orderedQuantity = static_cast<int>((remainingBudget + 0.000001) / unitCost);

            if (orderedQuantity > reorderQuantity) {
                orderedQuantity = reorderQuantity;
            }

            while (orderedQuantity > 0 &&
                     orderedQuantity * unitCost > remainingBudget) {
                 orderedQuantity--;
            }

            if (orderedQuantity > 0) {
                partiallyFulfilled++;
            }
            else {
                unfulfilled++;
            }

        }
        else {
            unfulfilled++;
        }

        double orderCost = orderedQuantity * unitCost;

        if (orderedQuantity > 0) {

        RestockOrder order;

        order.medicineIndex = candidate.medicineIndex;
        order.orderedQuantity = orderedQuantity;
        order.unitCost = unitCost;
        order.totalCost = orderCost;

        proposedOrders.push_back(order);
        }

        remainingBudget -= orderCost;
        totalEstimatedCost += orderCost;
        totalUnitsOrdered += orderedQuantity;

        std::string status;

        if (orderedQuantity == reorderQuantity) {
            status = "Full";
        }
        else if (orderedQuantity > 0) {
            status = "Partial";
        }
        else {
            status = "Unfulfilled";
        }

        std::cout << std::left
                << std::setw(8) << med.id
                << std::setw(25) << med.name
                << std::setw(12) << candidate.usableStock
                << std::setw(12) << reorderQuantity
                << std::setw(12) << orderedQuantity
                << std::setw(15) << std::fixed << std::setprecision(2)
                << unitCost
                << std::setw(15) << orderCost
                << status << "\n";

                if (orderedQuantity > 0) {
                    displayMedicineSuppliers(db, med);
                    std::cout << "\n";
                }
    }

    std::vector<SupplierOrderGroup> supplierGroups = buildValidatedSupplierGroups(db, proposedOrders);
    displaySupplierOrderGroups(db, supplierGroups);

   std::cout << "\n========== ALLOCATION SUMMARY ==========\n";

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Available budget: " << budget << "\n";
    std::cout << "Total estimated expenditure: " << totalEstimatedCost << "\n";
    std::cout << "Remaining budget: " << remainingBudget << "\n";

    std::cout << "Total units ordered: " << totalUnitsOrdered << "\n";
    std::cout << "Fully fulfilled medicines: " << fullyFulfilled << "\n";
    std::cout << "Partially fulfilled medicines: " << partiallyFulfilled << "\n";
    std::cout << "Unfulfilled medicines: " << unfulfilled << "\n";

    std::cout << "========================================\n"; 
}

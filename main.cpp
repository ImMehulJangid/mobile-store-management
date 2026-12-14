#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cstdio>
using namespace std;

const int MAX_PHONES = 100;
const char PHONE_FILE[] = "phones.txt";
const char SERVICE_FILE[] = "service.txt";

bool inputEnded = false;   // set to true when the user closes input (Ctrl+D / Ctrl+Z)

// ---------------------------------------------------------
// Small helpers
// ---------------------------------------------------------

// Copy a string safely (always null-terminated)
void safeCopy(char dest[], const char src[], int size) {
    strncpy(dest, src, size - 1);
    dest[size - 1] = '\0';
}

// Replace '|' (our file separator) so it cannot corrupt the files
void sanitize(char text[]) {
    for (int i = 0; text[i] != '\0'; i++)
        if (text[i] == '|')
            text[i] = '/';
}

// Read one full line. Handles too-long input and end of input.
bool readLine(const char prompt[], char buf[], int size) {
    cout << prompt;
    cin.getline(buf, size);

    if (cin.eof() && strlen(buf) == 0) {
        inputEnded = true;
        return false;
    }

    if (cin.fail()) {               // line was longer than the buffer
        cin.clear();
        cin.ignore(10000, '\n');
    }
    return true;
}

// Read a non-empty text field
bool readText(const char prompt[], char buf[], int size) {
    while (true) {
        if (!readLine(prompt, buf, size))
            return false;

        sanitize(buf);

        if (strlen(buf) > 0)
            return true;

        cout << "This field cannot be empty.\n";
    }
}

// Read an integer from a whole line (false if invalid or input ended)
bool readInt(const char prompt[], int &value) {
    char buf[50];

    if (!readLine(prompt, buf, sizeof(buf)))
        return false;

    char *end;
    long x = strtol(buf, &end, 10);

    if (end == buf)
        return false;

    while (*end == ' ' || *end == '\t')
        end++;

    if (*end != '\0')
        return false;

    value = (int)x;
    return true;
}

// Split a line at '|' into fields (modifies the line)
int splitFields(char *line, char *fields[], int maxFields) {
    int n = 0;
    fields[n++] = line;

    for (char *p = line; *p != '\0' && n < maxFields; p++) {
        if (*p == '|') {
            *p = '\0';
            fields[n++] = p + 1;
        }
    }
    return n;
}

// Remove trailing \r or \n (files made on Windows)
void trimLineEnd(char *line) {
    int len = strlen(line);
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n'))
        line[--len] = '\0';
}

// A valid IMEI is exactly 15 digits
bool validIMEI(const char imei[]) {
    if (strlen(imei) != 15)
        return false;

    for (int i = 0; i < 15; i++)
        if (imei[i] < '0' || imei[i] > '9')
            return false;

    return true;
}

// ---------------------------------------------------------
// Date handling
// ---------------------------------------------------------
struct Date {
    int day, month, year;
};

bool isLeapYear(int year) {
    return (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0));
}

int daysInMonth(int month, int year) {
    int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && isLeapYear(year))
        return 29;

    return days[month];
}

bool validDate(Date d) {
    if (d.year < 1 || d.month < 1 || d.month > 12)
        return false;

    return d.day >= 1 && d.day <= daysInMonth(d.month, d.year);
}

Date addMonths(Date d, int months) {
    int total = d.year * 12 + (d.month - 1) + months;

    Date expiry;
    expiry.year = total / 12;
    expiry.month = total % 12 + 1;
    expiry.day = d.day;

    int lastDay = daysInMonth(expiry.month, expiry.year);
    if (expiry.day > lastDay)
        expiry.day = lastDay;

    return expiry;
}

int dateValue(Date d) {
    return d.year * 10000 + d.month * 100 + d.day;
}

// Is d between start and end (both days included)?
bool dateBetween(Date d, Date start, Date end) {
    int check = dateValue(d);
    return check >= dateValue(start) && check <= dateValue(end);
}

void displayDate(Date d) {
    cout << d.day << "/" << d.month << "/" << d.year;
}

// Input a valid date (DD MM YYYY)
bool inputDate(Date &d) {
    char buf[100];

    while (true) {
        if (!readLine("Enter date (DD MM YYYY): ", buf, sizeof(buf)))
            return false;

        char extra[2];
        int n = sscanf(buf, "%d %d %d %1s", &d.day, &d.month, &d.year, extra);

        if (n == 3 && validDate(d))
            return true;

        cout << "Invalid date! Try again.\n";
    }
}

// ---------------------------------------------------------
// Phone class
// ---------------------------------------------------------
class Phone {
private:
    char imei[20];
    char model[50];
    char owner[50];
    Date purchaseDate;

    const int warrantyMonths;

public:
    Phone(const char i[], const char m[], const char o[], Date d, int w)
        : warrantyMonths(w) {

        safeCopy(imei, i, sizeof(imei));
        safeCopy(model, m, sizeof(model));
        safeCopy(owner, o, sizeof(owner));
        purchaseDate = d;
    }

    const char *getIMEI() const { return imei; }

    Date getPurchaseDate() const { return purchaseDate; }

    Date getExpiryDate() const {
        return addMonths(purchaseDate, warrantyMonths);
    }

    bool isUnderWarranty(Date checkDate) const {
        return dateBetween(checkDate, purchaseDate, getExpiryDate());
    }

    void displayDetails() const {
        cout << "\nIMEI: " << imei;
        cout << "\nModel: " << model;
        cout << "\nOwner: " << owner;

        cout << "\nPurchase Date: ";
        displayDate(purchaseDate);

        cout << "\nWarranty: " << warrantyMonths << " months";

        cout << "\nWarranty Expiry: ";
        displayDate(getExpiryDate());

        cout << endl;
    }

    // Save phone in phones.txt
    bool saveToFile() const {
        ofstream file(PHONE_FILE, ios::app);

        if (!file)
            return false;

        file << imei << "|" << model << "|" << owner << "|"
             << purchaseDate.day << "|" << purchaseDate.month << "|"
             << purchaseDate.year << "|" << warrantyMonths << "\n";

        return true;
    }
};

// ---------------------------------------------------------
// ServiceRequest class
// ---------------------------------------------------------
class ServiceRequest {
private:
    int requestID;
    char imei[20];
    Date requestDate;
    char issue[200];
    bool warrantyStatus;

    static int totalRequests;
    static int nextID;

public:
    ServiceRequest(const char i[], Date d, const char problem[], bool status) {
        requestID = nextID;
        safeCopy(imei, i, sizeof(imei));
        requestDate = d;
        safeCopy(issue, problem, sizeof(issue));
        warrantyStatus = status;
    }

    static int getTotalRequests() { return totalRequests; }

    // Read service.txt once at startup: count records and find highest ID
    static void loadCounters() {
        totalRequests = 0;
        int maxID = 0;

        ifstream file(SERVICE_FILE);
        char line[600];

        while (file.getline(line, sizeof(line))) {
            trimLineEnd(line);

            char *fields[7];
            if (splitFields(line, fields, 7) < 7)
                continue;

            totalRequests++;

            int id = atoi(fields[0]);
            if (id > maxID)
                maxID = id;
        }

        nextID = maxID + 1;
    }

    bool saveToFile() {
        ofstream file(SERVICE_FILE, ios::app);

        if (!file) {
            cout << "Error opening service file!\n";
            return false;
        }

        file << requestID << "|" << imei << "|"
             << requestDate.day << "|" << requestDate.month << "|"
             << requestDate.year << "|" << (warrantyStatus ? 1 : 0) << "|"
             << issue << "\n";

        file.close();

        totalRequests++;
        nextID++;

        cout << "Service request saved successfully! (Request ID: "
             << requestID << ")\n";
        return true;
    }

    static void displayHistory(const char searchIMEI[]) {
        ifstream file(SERVICE_FILE);

        if (!file) {
            cout << "No service history found.\n";
            return;
        }

        char line[600];
        bool found = false;

        cout << "\n----- SERVICE HISTORY -----\n";

        while (file.getline(line, sizeof(line))) {
            trimLineEnd(line);

            char *f[7];
            if (splitFields(line, f, 7) < 7)
                continue;

            if (strcmp(f[1], searchIMEI) == 0) {
                found = true;

                cout << "\nRequest ID: " << f[0];
                cout << "\nIMEI: " << f[1];
                cout << "\nRequest Date: " << f[2] << "/" << f[3] << "/" << f[4];
                cout << "\nIssue: " << f[6];
                cout << "\nWarranty Covered: " << (atoi(f[5]) ? "Yes" : "No");
                cout << "\n--------------------------\n";
            }
        }

        if (!found)
            cout << "No service records for this phone.\n";
    }
};

int ServiceRequest::totalRequests = 0;
int ServiceRequest::nextID = 1;

// ---------------------------------------------------------
// Global phone storage
// ---------------------------------------------------------
Phone *phones[MAX_PHONES];
int phoneCount = 0;

Phone *findPhone(const char searchIMEI[]) {
    for (int i = 0; i < phoneCount; i++)
        if (strcmp(phones[i]->getIMEI(), searchIMEI) == 0)
            return phones[i];

    return NULL;
}

// Load registered phones from phones.txt at startup
void loadPhones() {
    ifstream file(PHONE_FILE);
    char line[400];

    while (file.getline(line, sizeof(line))) {
        if (phoneCount >= MAX_PHONES)
            break;

        trimLineEnd(line);

        char *f[7];
        if (splitFields(line, f, 7) < 7)
            continue;

        Date d;
        d.day = atoi(f[3]);
        d.month = atoi(f[4]);
        d.year = atoi(f[5]);
        int w = atoi(f[6]);

        if (!validDate(d) || (w != 12 && w != 24) || findPhone(f[0]) != NULL)
            continue;

        phones[phoneCount++] = new Phone(f[0], f[1], f[2], d, w);
    }
}

// ---------------------------------------------------------
// Menu actions
// ---------------------------------------------------------
void registerPhone() {
    if (phoneCount >= MAX_PHONES) {
        cout << "Phone storage is full!\n";
        return;
    }

    char imei[20], model[50], owner[50];
    int warranty;
    Date purchase;

    cout << "\n";
    if (!readLine("Enter IMEI (15 digits): ", imei, sizeof(imei)))
        return;

    if (!validIMEI(imei)) {
        cout << "Invalid IMEI! It must be exactly 15 digits.\n";
        return;
    }

    if (findPhone(imei) != NULL) {
        cout << "This IMEI is already registered!\n";
        return;
    }

    if (!readText("Enter Phone Model: ", model, sizeof(model)))
        return;

    if (!readText("Enter Owner Name: ", owner, sizeof(owner)))
        return;

    cout << "Enter Purchase Date:\n";
    if (!inputDate(purchase))
        return;

    if (!readInt("Enter Warranty (12 or 24 months): ", warranty)) {
        if (!inputEnded)
            cout << "Invalid input!\n";
        return;
    }

    if (warranty != 12 && warranty != 24) {
        cout << "Invalid warranty period!\n";
        return;
    }

    Phone *p = new Phone(imei, model, owner, purchase, warranty);

    if (!p->saveToFile()) {
        cout << "Error: could not save phone to file!\n";
        delete p;
        return;
    }

    phones[phoneCount++] = p;
    cout << "\nPhone registered successfully!\n";
}

void checkWarranty() {
    char imei[20];

    cout << "\n";
    if (!readLine("Enter IMEI: ", imei, sizeof(imei)))
        return;

    Phone *p = findPhone(imei);

    if (p == NULL) {
        cout << "Phone not registered!\n";
        return;
    }

    cout << "\nPhone Details:\n";
    p->displayDetails();

    cout << "\nEnter warranty checking date:\n";
    Date check;
    if (!inputDate(check))
        return;

    if (p->isUnderWarranty(check))
        cout << "\nPhone is UNDER WARRANTY.\n";
    else
        cout << "\nPhone is OUT OF WARRANTY.\n";
}

void raiseServiceRequest() {
    char imei[20];
    char issue[200];

    cout << "\n";
    if (!readLine("Enter IMEI: ", imei, sizeof(imei)))
        return;

    Phone *p = findPhone(imei);

    if (p == NULL) {
        cout << "Phone not registered!\n";
        return;
    }

    Date requestDate;
    cout << "Enter Service Request Date:\n";

    while (true) {
        if (!inputDate(requestDate))
            return;

        if (dateValue(requestDate) < dateValue(p->getPurchaseDate())) {
            cout << "Request date cannot be before the purchase date (";
            displayDate(p->getPurchaseDate());
            cout << ")!\n";
            continue;
        }
        break;
    }

    if (!readText("Enter Issue Description: ", issue, sizeof(issue)))
        return;

    bool covered = p->isUnderWarranty(requestDate);

    cout << "Warranty Status: " << (covered ? "Covered" : "Not Covered") << endl;

    ServiceRequest request(imei, requestDate, issue, covered);
    request.saveToFile();
}

void viewHistory() {
    char imei[20];

    cout << "\n";
    if (!readLine("Enter IMEI: ", imei, sizeof(imei)))
        return;

    if (findPhone(imei) == NULL) {
        cout << "Phone not registered!\n";
        return;
    }

    ServiceRequest::displayHistory(imei);
}

// ---------------------------------------------------------
// Main
// ---------------------------------------------------------
int main() {

    loadPhones();
    ServiceRequest::loadCounters();

    int choice = 0;

    do {
        cout << "\n================================";
        cout << "\n   MOBILE STORE MANAGEMENT SYSTEM";
        cout << "\n================================";

        cout << "\n1. Register Phone";
        cout << "\n2. Check Warranty";
        cout << "\n3. Raise Service Request";
        cout << "\n4. View Service History";
        cout << "\n5. Display Total Service Requests";
        cout << "\n6. Exit";

        if (!readInt("\nEnter your choice: ", choice)) {
            if (inputEnded)
                break;

            cout << "Invalid input! Enter a number.\n";
            choice = 0;
            continue;
        }

        switch (choice) {
            case 1: registerPhone(); break;
            case 2: checkWarranty(); break;
            case 3: raiseServiceRequest(); break;
            case 4: viewHistory(); break;

            case 5:
                cout << "\nTotal Service Requests: "
                     << ServiceRequest::getTotalRequests() << endl;
                break;

            case 6:
                cout << "\nThank you!\n";
                break;

            default:
                cout << "\nInvalid choice!\n";
        }

    } while (choice != 6);

    for (int i = 0; i < phoneCount; i++)
        delete phones[i];

    return 0;
}
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

using namespace std;

// ----------------------------------------------------------------------------
// Constants
// ----------------------------------------------------------------------------
const string STUDENTS_FILE   = "students.txt";
const string ATTENDANCE_FILE = "attendance.txt";
const string TEMP_FILE       = "temp_data.txt";
const string ADMIN_PASSWORD  = "project2";
const double MIN_ATTENDANCE  = 75.0;   // % below which a student is flagged

enum Faculty { SCIENCE_TECH = 1, MANAGEMENT = 2, EDUCATION = 3 };

// ----------------------------------------------------------------------------
// Data types
// ----------------------------------------------------------------------------
struct Student {
    int    id;
    string firstName, lastName;
    int    faculty;
    string email, phone, address, level, program, guardianName, dob;
    Student() : id(0), faculty(0) {}
};

struct AttendanceRecord {
    string date;     // DD/MM/YYYY
    int    id;       // student id
    char   status;   // 'P' present, 'A' absent, 'L' late
    AttendanceRecord() : id(0), status('P') {}
};

AttendanceRecord makeRecord(const string &d, int id, char st) {
    AttendanceRecord r;
    r.date = d;
    r.id = id;
    r.status = st;
    return r;
}

// ----------------------------------------------------------------------------
// Small utilities
// ----------------------------------------------------------------------------
string toStr(int n) {
    ostringstream o;
    o << n;
    return o.str();
}

int toInt(const string &s) {
    return atoi(s.c_str());
}

void stripCR(string &s) {
    if (!s.empty() && s[s.size() - 1] == '\r') s.erase(s.size() - 1);
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void animateText(const string &text) {
    for (size_t i = 0; i < text.size(); i++) {
        cout << text[i] << flush;
        pauseMs(45);
    }
    cout << "\n";
}

// Reads one line. If input is closed (Ctrl+Z / Ctrl+D), exit politely.
string readLine(const string &prompt) {
    cout << prompt << flush;
    string s;
    if (!getline(cin, s)) {
        cout << "\n";
        exit(0);
    }
    stripCR(s);
    return s;
}

string trim(const string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool parseInt(const string &s, int &out) {
    string t = trim(s);
    if (t.empty() || t.size() > 9) return false;
    for (size_t i = 0; i < t.size(); i++)
        if (!isdigit(static_cast<unsigned char>(t[i]))) return false;
    out = toInt(t);
    return true;
}

void waitForEnter() {
    readLine("\nPress Enter to go back to the menu...");
}

vector<string> split(const string &line, char delim) {
    vector<string> parts;
    string cur;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == delim) {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += line[i];
        }
    }
    parts.push_back(cur);
    return parts;
}

// Reads a text field. Rejects '|' (it is the file separator) and over-long text.
// If allowBlank is true, an empty answer is returned as "" (used for "keep current").
string readField(const string &prompt, size_t maxLen, bool allowBlank = false) {
    while (true) {
        string s = trim(readLine(prompt));
        if (s.empty()) {
            if (allowBlank) return "";
            cout << "  This field cannot be empty.\n";
            continue;
        }
        if (s.find('|') != string::npos) {
            cout << "  The '|' character is not allowed.\n";
            continue;
        }
        if (s.size() > maxLen) {
            cout << "  Too long (maximum " << maxLen << " characters).\n";
            continue;
        }
        return s;
    }
}

// ----------------------------------------------------------------------------
// Date / validation helpers
// ----------------------------------------------------------------------------
int currentYear() {
    time_t t = time(NULL);
    return localtime(&t)->tm_year + 1900;
}

string todayString() {
    time_t t = time(NULL);
    tm *lt = localtime(&t);
    ostringstream o;
    o << setfill('0') << setw(2) << lt->tm_mday << '/'
      << setw(2) << (lt->tm_mon + 1) << '/'
      << setw(4) << (lt->tm_year + 1900);
    return o.str();
}

// Validates DD/MM/YYYY (real day for that month, leap years handled).
bool isValidDate(const string &d, int minYear, int maxYear) {
    if (d.size() != 10) return false;
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) { if (d[i] != '/') return false; }
        else if (!isdigit(static_cast<unsigned char>(d[i]))) return false;
    }
    int day   = toInt(d.substr(0, 2));
    int month = toInt(d.substr(3, 2));
    int year  = toInt(d.substr(6, 4));

    if (year < minYear || year > maxYear) return false;
    if (month < 1 || month > 12) return false;

    int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leap) dim[1] = 29;
    return day >= 1 && day <= dim[month - 1];
}

bool isValidDob(const string &dob) {
    return isValidDate(dob, 1900, currentYear());
}

// DD/MM/YYYY -> YYYYMMDD so dates can be compared / sorted.
int dateKey(const string &d) {
    return toInt(d.substr(6, 4)) * 10000 + toInt(d.substr(3, 2)) * 100 + toInt(d.substr(0, 2));
}

bool isFutureDate(const string &d) {
    return dateKey(d) > dateKey(todayString());
}

bool isValidPhone(const string &p) {
    if (p.size() != 10) return false;
    for (size_t i = 0; i < p.size(); i++)
        if (!isdigit(static_cast<unsigned char>(p[i]))) return false;
    return true;
}

// Validates an email like  name123@gmail.com
//  - exactly one '@', no spaces
//  - name part: letters, digits and . _ % + -   (no leading/trailing/double dot)
//  - domain: labels of letters/digits/hyphen separated by dots, at least one dot,
//    last part (like com, np, edu.np) at least 2 letters
bool isValidEmail(const string &e) {
    if (e.size() < 6 || e.size() > 49) return false;
    size_t at = e.find('@');
    if (at == string::npos || at != e.rfind('@')) return false;

    string local  = e.substr(0, at);
    string domain = e.substr(at + 1);
    if (local.empty() || domain.empty()) return false;

    // --- name part ---
    if (local[0] == '.' || local[local.size() - 1] == '.') return false;
    for (size_t i = 0; i < local.size(); i++) {
        unsigned char c = static_cast<unsigned char>(local[i]);
        if (!(isalnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-')) return false;
        if (c == '.' && i + 1 < local.size() && local[i + 1] == '.') return false;
    }

    // --- domain part ---
    if (domain.find('.') == string::npos) return false;
    vector<string> labels = split(domain, '.');
    for (size_t i = 0; i < labels.size(); i++) {
        const string &lb = labels[i];
        if (lb.empty()) return false;
        if (lb[0] == '-' || lb[lb.size() - 1] == '-') return false;
        for (size_t j = 0; j < lb.size(); j++) {
            unsigned char c = static_cast<unsigned char>(lb[j]);
            if (!(isalnum(c) || c == '-')) return false;
        }
    }
    const string &tld = labels[labels.size() - 1];
    if (tld.size() < 2) return false;
    for (size_t i = 0; i < tld.size(); i++)
        if (!isalpha(static_cast<unsigned char>(tld[i]))) return false;
    return true;
}

string toLowerStr(string s) {
    for (size_t i = 0; i < s.size(); i++)
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    return s;
}

string facultyName(int f) {
    switch (f) {
        case SCIENCE_TECH: return "Science & Tech";
        case MANAGEMENT:   return "Management";
        case EDUCATION:    return "Education";
        default:           return "Unknown";
    }
}

string statusName(char s) {
    switch (s) {
        case 'P': return "Present";
        case 'A': return "Absent";
        case 'L': return "Late";
        default:  return "?";
    }
}

bool isYes(const string &s) {
    return !s.empty() && tolower(static_cast<unsigned char>(s[0])) == 'y';
}

// Sorting helpers
bool studentIdLess(const Student &a, const Student &b)               { return a.id < b.id; }
bool recordIdLess(const AttendanceRecord &a, const AttendanceRecord &b) { return a.id < b.id; }
bool recordDateLess(const AttendanceRecord &a, const AttendanceRecord &b) {
    return dateKey(a.date) < dateKey(b.date);
}

// ----------------------------------------------------------------------------
// File layer: students
// ----------------------------------------------------------------------------
string studentToLine(const Student &s) {
    ostringstream o;
    o << s.id << '|' << s.firstName << '|' << s.lastName << '|' << s.faculty << '|'
      << s.email << '|' << s.phone << '|' << s.address << '|' << s.level << '|'
      << s.program << '|' << s.guardianName << '|' << s.dob;
    return o.str();
}

bool parseStudentLine(const string &line, Student &s) {
    vector<string> f = split(line, '|');
    if (f.size() != 11) return false;
    if (!parseInt(f[0], s.id) || !parseInt(f[3], s.faculty)) return false;
    s.firstName    = f[1];
    s.lastName     = f[2];
    s.email        = f[4];
    s.phone        = f[5];
    s.address      = f[6];
    s.level        = f[7];
    s.program      = f[8];
    s.guardianName = f[9];
    s.dob          = f[10];
    return true;
}

// Loads all valid students. Lines that cannot be parsed are kept in 'badLines'
// so they are never silently destroyed when the file is rewritten.
vector<Student> loadStudents(vector<string> *badLines = NULL) {
    vector<Student> list;
    ifstream in(STUDENTS_FILE.c_str());
    string line;
    while (getline(in, line)) {
        stripCR(line);
        if (trim(line).empty()) continue;
        Student s;
        if (parseStudentLine(line, s)) list.push_back(s);
        else if (badLines) badLines->push_back(line);
    }
    return list;
}

// Writes to a temp file first, then swaps it in (safer than overwriting directly).
bool writeLines(const string &path, const vector<string> &lines) {
    {
        ofstream out(TEMP_FILE.c_str());
        if (!out) return false;
        for (size_t i = 0; i < lines.size(); i++) out << lines[i] << '\n';
        if (!out) return false;
    }
    remove(path.c_str());
    return rename(TEMP_FILE.c_str(), path.c_str()) == 0;
}

bool saveStudents(const vector<Student> &list, const vector<string> &badLines) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); i++) lines.push_back(studentToLine(list[i]));
    for (size_t i = 0; i < badLines.size(); i++) lines.push_back(badLines[i]);
    return writeLines(STUDENTS_FILE, lines);
}

int findStudentIndex(const vector<Student> &list, int id) {
    for (size_t i = 0; i < list.size(); i++)
        if (list[i].id == id) return static_cast<int>(i);
    return -1;
}

bool studentIdExists(int id) {
    vector<Student> list = loadStudents();
    return findStudentIndex(list, id) != -1;
}

// ----------------------------------------------------------------------------
// File layer: attendance
// ----------------------------------------------------------------------------
vector<AttendanceRecord> loadAttendance() {
    vector<AttendanceRecord> list;
    ifstream in(ATTENDANCE_FILE.c_str());
    string line;
    while (getline(in, line)) {
        stripCR(line);
        vector<string> f = split(line, '|');
        if (f.size() != 3) continue;
        int id;
        if (!isValidDate(f[0], 1900, 3000) || !parseInt(f[1], id)) continue;
        if (f[2] != "P" && f[2] != "A" && f[2] != "L") continue;
        list.push_back(makeRecord(f[0], id, f[2][0]));
    }
    return list;
}

bool saveAttendance(const vector<AttendanceRecord> &list) {
    vector<string> lines;
    for (size_t i = 0; i < list.size(); i++)
        lines.push_back(list[i].date + "|" + toStr(list[i].id) + "|" + string(1, list[i].status));
    return writeLines(ATTENDANCE_FILE, lines);
}

// ----------------------------------------------------------------------------
// Login
// ----------------------------------------------------------------------------
int getKey() {
#ifdef _WIN32
    return _getch();
#else
    termios oldt, newt;
    bool ok = (tcgetattr(STDIN_FILENO, &oldt) == 0);
    if (ok) {
        newt = oldt;
        newt.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
    int ch = getchar();
    if (ok) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

string hidePass() {
    string password;
    int ch;
    while ((ch = getKey()) != '\r' && ch != '\n' && ch != EOF) {
        if (ch == 8 || ch == 127) {                 // backspace
            if (!password.empty()) {
                password.erase(password.size() - 1);
                cout << "\b \b" << flush;
            }
        } else if (password.size() < 30) {
            password += static_cast<char>(ch);
            cout << '*' << flush;
        }
    }
    cout << "\n";
    return password;
}

bool authenticateAdmin() {
    const int MAX_ATTEMPTS = 3;
    for (int attempts = 0; attempts < MAX_ATTEMPTS; attempts++) {
        clearScreen();
        if (attempts > 0)
            cout << "\n\tIncorrect password! Attempts remaining: " << (MAX_ATTEMPTS - attempts) << "\n";
        cout << "\n\tEnter admin password to proceed: " << flush;
        if (hidePass() == ADMIN_PASSWORD) return true;
    }
    clearScreen();
    cout << "\n\n\n\tIncorrect password! Access denied.\n";
    pauseMs(2000);
    return false;
}

// ----------------------------------------------------------------------------
// Menus
// ----------------------------------------------------------------------------
void displayMenu() {
    clearScreen();
    cout << "\t\tStudent Record Management System\n"
         << "\t......................................\n"
         << "\t\t=== Main Menu ===\n"
         << "\t......................................\n"
         << "\t1. Add Student\n"
         << "\t2. View Students\n"
         << "\t3. View Students by Faculty\n"
         << "\t4. Update Student\n"
         << "\t5. Search Student by ID\n"
         << "\t6. Delete Student Record\n"
         << "\t7. Attendance\n"
         << "\t8. Exit\n\n";
}

// Asks for a faculty (1-3). Returns 0 if the choice is invalid.
int askFaculty() {
    cout << "1. Science and Technology\n2. Management\n3. Education\n";
    int f;
    if (!parseInt(readLine("Enter faculty choice (1-3): "), f) || f < 1 || f > 3) {
        cout << "\nInvalid faculty choice!\n";
        pauseMs(2000);
        return 0;
    }
    return f;
}

// ----------------------------------------------------------------------------
// Student operations
// ----------------------------------------------------------------------------
void addStudent() {
    clearScreen();
    cout << "=== Add Student ===\n\n";
    cout << "Select Faculty:\n";
    Student s;
    s.faculty = askFaculty();
    if (s.faculty == 0) return;

    // Unique, positive ID
    while (true) {
        int id;
        if (!parseInt(readLine("Enter student ID: "), id) || id <= 0) {
            cout << "  ID must be a positive number.\n";
            continue;
        }
        if (studentIdExists(id)) {
            cout << "\nID already exists! Please enter a different ID.\n\n";
            continue;
        }
        s.id = id;
        break;
    }

    s.firstName    = readField("Enter first name: ", 49);
    s.lastName     = readField("Enter last name: ", 49);
    s.guardianName = readField("Enter guardian name: ", 49);

    while (true) {
        s.email = toLowerStr(trim(readLine("Enter email (e.g. sangit123@gmail.com): ")));
        if (isValidEmail(s.email)) break;
        cout << "\nInvalid email! Use the format name@domain.com (no spaces, one '@', valid domain).\n";
    }


    while (true) {
        s.phone = trim(readLine("Enter phone (10 digits): "));
        if (isValidPhone(s.phone)) break;
        cout << "\nPhone must be exactly 10 digits (numbers only)!\n";
    }

    while (true) {
        s.dob = trim(readLine("Enter Date of Birth (DD/MM/YYYY): "));
        if (isValidDob(s.dob)) break;
        cout << "\nInvalid date! Use DD/MM/YYYY with a real day, month 1-12 and year 1900-"
             << currentYear() << ".\n";
    }

    s.address = readField("Enter address: ", 99);
    s.level   = readField("Enter level : ", 19);
    s.program = readField("Enter program : ", 49);

    ofstream out(STUDENTS_FILE.c_str(), ios::app);
    if (!out) {
        cout << "\nError opening file!\n";
        pauseMs(2000);
        return;
    }
    out << studentToLine(s) << '\n';
    out.close();

    cout << "\nStudent added successfully!\n";
    pauseMs(2000);
}

void viewStudents() {
    clearScreen();
    cout << "=== All Students ===\n\n";
    vector<Student> list = loadStudents();
    if (list.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }

    cout << left << setw(6) << "ID" << setw(13) << "First Name" << setw(13) << "Last Name"
         << setw(16) << "Faculty" << setw(13) << "Level" << setw(16) << "Program"
         << setw(16) << "Guardian" << setw(12) << "DOB" << "\n";
    for (size_t i = 0; i < list.size(); i++) {
        const Student &s = list[i];
        cout << left << setw(6) << s.id << setw(13) << s.firstName << setw(13) << s.lastName
             << setw(16) << facultyName(s.faculty) << setw(13) << s.level << setw(16) << s.program
             << setw(16) << s.guardianName << setw(12) << s.dob << "\n";
    }
    cout << "\nTotal Students: " << list.size() << "\n";
    waitForEnter();
}

void viewStudentsByFaculty() {
    clearScreen();
    cout << "=== View Students by Faculty ===\n\n";
    int f = askFaculty();
    if (f == 0) return;

    vector<Student> list = loadStudents();
    if (list.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }

    cout << "\nStudents in " << facultyName(f) << ":\n\n";
    cout << left << setw(6) << "ID" << setw(13) << "First" << setw(13) << "Last"
         << setw(16) << "Program" << "\n";
    bool found = false;
    for (size_t i = 0; i < list.size(); i++) {
        const Student &s = list[i];
        if (s.faculty != f) continue;
        cout << left << setw(6) << s.id << setw(13) << s.firstName << setw(13) << s.lastName
             << setw(16) << s.program << "\n";
        found = true;
    }
    if (!found) cout << "No students found in this faculty.\n";
    waitForEnter();
}

void updateStudent() {
    clearScreen();
    cout << "=== Update Student ===\n\n";
    vector<string> bad;
    vector<Student> list = loadStudents(&bad);
    if (list.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }

    int id;
    if (!parseInt(readLine("Enter student ID to update: "), id)) {
        cout << "\nInvalid ID.\n";
        pauseMs(2000);
        return;
    }
    int idx = findStudentIndex(list, id);
    if (idx < 0) {
        cout << "\nNo student found with ID " << id << ".\n";
        pauseMs(2000);
        return;
    }

    Student &s = list[idx];
    cout << "\nCurrent details:\n"
         << "First Name : " << s.firstName << "\n"
         << "Last Name  : " << s.lastName << "\n"
         << "Faculty    : " << facultyName(s.faculty) << "\n"
         << "Email      : " << s.email << "\n"
         << "Phone      : " << s.phone << "\n"
         << "Address    : " << s.address << "\n"
         << "Level      : " << s.level << "\n"
         << "Program    : " << s.program << "\n"
         << "Guardian   : " << s.guardianName << "\n"
         << "DOB        : " << s.dob << "\n\n";

    string v;
    v = readField("Enter new first name (or press Enter to keep current): ", 49, true);
    if (!v.empty()) s.firstName = v;
    v = readField("Enter new last name (or press Enter to keep current): ", 49, true);
    if (!v.empty()) s.lastName = v;
    v = readField("Enter new guardian name (or press Enter to keep current): ", 49, true);
    if (!v.empty()) s.guardianName = v;
    while (true) {
        v = toLowerStr(trim(readLine("Enter new email (e.g. sangit123@gmail.com, or press Enter to keep current): ")));
        if (v.empty()) break;
        if (isValidEmail(v)) { s.email = v; break; }
        cout << "Invalid email! Use the format name@domain.com.\n";
    }

    while (true) {
        v = trim(readLine("Enter new phone (10 digits, or press Enter to keep current): "));
        if (v.empty()) break;
        if (isValidPhone(v)) { s.phone = v; break; }
        cout << "Invalid phone number! Must be exactly 10 digits.\n";
    }
    while (true) {
        v = trim(readLine("Enter new DOB (DD/MM/YYYY, or press Enter to keep current): "));
        if (v.empty()) break;
        if (isValidDob(v)) { s.dob = v; break; }
        cout << "Invalid date! Use a real DD/MM/YYYY date.\n";
    }

    v = readField("Enter new address (or press Enter to keep current): ", 99, true);
    if (!v.empty()) s.address = v;
    v = readField("Enter new level (or press Enter to keep current): ", 19, true);
    if (!v.empty()) s.level = v;
    v = readField("Enter new program (or press Enter to keep current): ", 49, true);
    if (!v.empty()) s.program = v;

    if (saveStudents(list, bad)) cout << "\nStudent updated successfully!\n";
    else                         cout << "\nError saving file!\n";
    pauseMs(2000);
}

void searchStudent() {
    clearScreen();
    cout << "=== Search Student by ID ===\n\n";
    vector<Student> list = loadStudents();
    if (list.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }

    int id;
    if (!parseInt(readLine("Enter student ID to search: "), id)) {
        cout << "\nInvalid ID.\n";
        waitForEnter();
        return;
    }
    int idx = findStudentIndex(list, id);
    if (idx < 0) {
        cout << "\nNo student found with ID " << id << ".\n";
    } else {
        const Student &s = list[idx];
        cout << "\n--- Student Found ---\n"
             << "ID         : " << s.id << "\n"
             << "First Name : " << s.firstName << "\n"
             << "Last Name  : " << s.lastName << "\n"
             << "Guardian   : " << s.guardianName << "\n"
             << "Faculty    : " << facultyName(s.faculty) << "\n"
             << "Email      : " << s.email << "\n"
             << "Phone      : " << s.phone << "\n"
             << "Address    : " << s.address << "\n"
             << "Level      : " << s.level << "\n"
             << "Program    : " << s.program << "\n"
             << "DOB        : " << s.dob << "\n";
    }
    waitForEnter();
}

void deleteStudent() {
    clearScreen();
    cout << "=== Delete Student ===\n\n";
    vector<string> bad;
    vector<Student> list = loadStudents(&bad);
    if (list.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }

    int id;
    if (!parseInt(readLine("Enter student ID to delete: "), id)) {
        cout << "\nInvalid ID.\n";
        pauseMs(2000);
        return;
    }
    int idx = findStudentIndex(list, id);
    if (idx < 0) {
        cout << "\nNo student found with ID " << id << ".\n";
        pauseMs(2000);
        return;
    }

    string sure = readLine("Delete " + list[idx].firstName + " " + list[idx].lastName +
                           " and their attendance records? (y/n): ");
    if (!isYes(sure)) {
        cout << "\nDelete cancelled.\n";
        pauseMs(1500);
        return;
    }

    list.erase(list.begin() + idx);
    saveStudents(list, bad);

    // Also remove this student's attendance so no orphan records remain.
    vector<AttendanceRecord> att = loadAttendance();
    vector<AttendanceRecord> kept;
    for (size_t i = 0; i < att.size(); i++)
        if (att[i].id != id) kept.push_back(att[i]);
    if (kept.size() != att.size()) saveAttendance(kept);

    cout << "\nStudent with ID " << id << " deleted successfully!\n";
    pauseMs(2000);
}

// ----------------------------------------------------------------------------
// Attendance
// ----------------------------------------------------------------------------

// Asks for a date. Pressing Enter selects today. Returns "" if invalid
// (so the caller can cancel). allowFuture=false blocks future days.
string askDate(const string &prompt, bool allowFuture) {
    string d = trim(readLine(prompt + " [Enter = today " + todayString() + "]: "));
    if (d.empty()) d = todayString();
    if (!isValidDate(d, 2000, currentYear() + 1)) {
        cout << "\nInvalid date! Use DD/MM/YYYY.\n";
        pauseMs(2000);
        return "";
    }
    if (!allowFuture && isFutureDate(d)) {
        cout << "\nYou cannot take attendance for a future date.\n";
        pauseMs(2000);
        return "";
    }
    return d;
}

void markAttendance() {
    clearScreen();
    cout << "=== Take Attendance ===\n\n";

    vector<Student> all = loadStudents();
    if (all.empty()) {
        cout << "No students found! Add students first.\n";
        pauseMs(2000);
        return;
    }

    string date = askDate("Enter date (DD/MM/YYYY)", false);
    if (date.empty()) return;

    cout << "\nWho do you want to take attendance for?\n"
         << "0. All students\n"
         << "1. Science and Technology\n2. Management\n3. Education\n";
    int f = 0;
    if (!parseInt(readLine("Enter choice (0-3): "), f) || f < 0 || f > 3) {
        cout << "\nInvalid choice!\n";
        pauseMs(2000);
        return;
    }

    vector<Student> roll;
    for (size_t i = 0; i < all.size(); i++)
        if (f == 0 || all[i].faculty == f) roll.push_back(all[i]);
    sort(roll.begin(), roll.end(), studentIdLess);

    if (roll.empty()) {
        cout << "\nNo students in that selection.\n";
        pauseMs(2000);
        return;
    }

    vector<AttendanceRecord> records = loadAttendance();

    // Already taken for this date?
    bool already = false;
    for (size_t i = 0; i < records.size() && !already; i++) {
        if (records[i].date != date) continue;
        for (size_t j = 0; j < roll.size(); j++)
            if (roll[j].id == records[i].id) { already = true; break; }
    }
    if (already) {
        string ans = readLine("\nAttendance for " + date + " already exists for some of these students.\n"
                              "Overwrite it? (y/n): ");
        if (!isYes(ans)) {
            cout << "\nCancelled. Nothing was changed.\n";
            pauseMs(1500);
            return;
        }
    }

    cout << "\nAttendance for " << date << " (" << roll.size() << " students)\n"
         << "Type  P = Present,  A = Absent,  L = Late,  Q = Save and quit\n"
         << "Press Enter alone to mark Present.\n\n";

    vector<AttendanceRecord> fresh;
    for (size_t i = 0; i < roll.size(); i++) {
        const Student &s = roll[i];
        char status = 'P';
        bool quit = false;
        while (true) {
            string in = trim(readLine("  " + toStr(s.id) + "  " + s.firstName + " " + s.lastName + " : "));
            if (in.size() > 1) { cout << "    Please type just P, A, L or Q.\n"; continue; }
            char c = in.empty() ? 'P' : static_cast<char>(toupper(static_cast<unsigned char>(in[0])));
            if (c == 'P' || c == 'A' || c == 'L') { status = c; break; }
            if (c == 'Q') { quit = true; break; }
            cout << "    Please type P, A, L or Q.\n";
        }
        if (quit) break;
        fresh.push_back(makeRecord(date, s.id, status));
    }

    if (fresh.empty()) {
        cout << "\nNo attendance was recorded.\n";
        pauseMs(2000);
        return;
    }

    // Drop old records for the same (date, student) and add the new ones.
    vector<AttendanceRecord> merged;
    for (size_t i = 0; i < records.size(); i++) {
        bool replaced = false;
        if (records[i].date == date)
            for (size_t j = 0; j < fresh.size(); j++)
                if (fresh[j].id == records[i].id) { replaced = true; break; }
        if (!replaced) merged.push_back(records[i]);
    }
    merged.insert(merged.end(), fresh.begin(), fresh.end());

    int p = 0, a = 0, l = 0;
    for (size_t i = 0; i < fresh.size(); i++) {
        if (fresh[i].status == 'P') p++;
        else if (fresh[i].status == 'A') a++;
        else l++;
    }

    if (saveAttendance(merged)) {
        cout << "\nAttendance saved for " << date << ": "
             << p << " present, " << a << " absent, " << l << " late";
        if (fresh.size() < roll.size())
            cout << " (stopped early: " << (roll.size() - fresh.size()) << " not marked)";
        cout << ".\n";
    } else {
        cout << "\nError saving attendance file!\n";
    }
    waitForEnter();
}

void viewAttendanceByDate() {
    clearScreen();
    cout << "=== View Attendance by Date ===\n\n";
    string date = askDate("Enter date (DD/MM/YYYY)", true);
    if (date.empty()) return;

    vector<Student> students = loadStudents();
    vector<AttendanceRecord> records = loadAttendance();

    vector<AttendanceRecord> day;
    for (size_t i = 0; i < records.size(); i++)
        if (records[i].date == date) day.push_back(records[i]);
    sort(day.begin(), day.end(), recordIdLess);

    if (day.empty()) {
        cout << "\nNo attendance recorded for " << date << ".\n";
        waitForEnter();
        return;
    }

    cout << "\nAttendance on " << date << "\n\n"
         << left << setw(6) << "ID" << setw(26) << "Name" << setw(16) << "Faculty" << "Status\n";
    int p = 0, a = 0, l = 0;
    for (size_t i = 0; i < day.size(); i++) {
        const AttendanceRecord &r = day[i];
        int idx = findStudentIndex(students, r.id);
        string name = idx >= 0 ? students[idx].firstName + " " + students[idx].lastName : "(deleted)";
        string fac  = idx >= 0 ? facultyName(students[idx].faculty) : "-";
        cout << left << setw(6) << r.id << setw(26) << name << setw(16) << fac << statusName(r.status) << "\n";
        if (r.status == 'P') p++; else if (r.status == 'A') a++; else l++;
    }
    cout << "\nTotal: " << day.size() << "   Present: " << p << "   Absent: " << a << "   Late: " << l << "\n";
    waitForEnter();
}

// Late counts as attended for the percentage.
double attendancePercent(int present, int late, int total) {
    return total == 0 ? 0.0 : 100.0 * (present + late) / total;
}

void studentAttendanceReport() {
    clearScreen();
    cout << "=== Student Attendance Report ===\n\n";
    vector<Student> students = loadStudents();
    int id;
    if (!parseInt(readLine("Enter student ID: "), id)) {
        cout << "\nInvalid ID.\n";
        pauseMs(2000);
        return;
    }
    int idx = findStudentIndex(students, id);
    if (idx < 0) {
        cout << "\nNo student found with ID " << id << ".\n";
        pauseMs(2000);
        return;
    }

    vector<AttendanceRecord> all = loadAttendance();
    vector<AttendanceRecord> mine;
    for (size_t i = 0; i < all.size(); i++)
        if (all[i].id == id) mine.push_back(all[i]);
    sort(mine.begin(), mine.end(), recordDateLess);

    const Student &s = students[idx];
    cout << "\nStudent : " << s.firstName << " " << s.lastName << "  (ID " << s.id << ")\n"
         << "Faculty : " << facultyName(s.faculty) << "\n";

    if (mine.empty()) {
        cout << "\nNo attendance recorded for this student yet.\n";
        waitForEnter();
        return;
    }

    int p = 0, a = 0, l = 0;
    cout << "\n" << left << setw(14) << "Date" << "Status\n";
    for (size_t i = 0; i < mine.size(); i++) {
        cout << left << setw(14) << mine[i].date << statusName(mine[i].status) << "\n";
        if (mine[i].status == 'P') p++; else if (mine[i].status == 'A') a++; else l++;
    }
    double pct = attendancePercent(p, l, static_cast<int>(mine.size()));
    cout << fixed << setprecision(1)
         << "\nDays recorded: " << mine.size() << "   Present: " << p << "   Absent: " << a
         << "   Late: " << l << "\nAttendance: " << pct << "%";
    if (pct < MIN_ATTENDANCE) cout << "   ** Below " << MIN_ATTENDANCE << "% **";
    cout << "\n";
    waitForEnter();
}

void attendanceSummary() {
    clearScreen();
    cout << "=== Attendance Summary (All Students) ===\n\n";
    vector<Student> students = loadStudents();
    vector<AttendanceRecord> records = loadAttendance();
    if (students.empty()) {
        cout << "No students found!\n";
        pauseMs(2000);
        return;
    }
    if (records.empty()) {
        cout << "No attendance has been recorded yet.\n";
        waitForEnter();
        return;
    }
    sort(students.begin(), students.end(), studentIdLess);

    cout << left << setw(6) << "ID" << setw(26) << "Name" << setw(16) << "Faculty"
         << setw(6) << "Days" << setw(9) << "Present" << setw(8) << "Absent" << setw(6) << "Late"
         << "Attendance\n";

    int flagged = 0;
    for (size_t i = 0; i < students.size(); i++) {
        const Student &s = students[i];
        int p = 0, a = 0, l = 0;
        for (size_t j = 0; j < records.size(); j++) {
            if (records[j].id != s.id) continue;
            if (records[j].status == 'P') p++; else if (records[j].status == 'A') a++; else l++;
        }
        int total = p + a + l;
        cout << left << setw(6) << s.id << setw(26) << (s.firstName + " " + s.lastName)
             << setw(16) << facultyName(s.faculty) << setw(6) << total << setw(9) << p
             << setw(8) << a << setw(6) << l;
        if (total == 0) {
            cout << "-\n";
        } else {
            double pct = attendancePercent(p, l, total);
            cout << fixed << setprecision(1) << pct << "%";
            if (pct < MIN_ATTENDANCE) { cout << "  <-- low"; flagged++; }
            cout << "\n";
        }
    }
    cout << "\nStudents below " << fixed << setprecision(0) << MIN_ATTENDANCE << "%: " << flagged << "\n";
    waitForEnter();
}

void attendanceMenu() {
    while (true) {
        clearScreen();
        cout << "\t\t=== Attendance ===\n"
             << "\t......................................\n"
             << "\t1. Take Attendance\n"
             << "\t2. View Attendance by Date\n"
             << "\t3. Student Attendance Report\n"
             << "\t4. Attendance Summary (All Students)\n"
             << "\t5. Back to Main Menu\n\n";
        int choice;
        if (!parseInt(readLine("\tEnter your choice (1-5): "), choice)) continue;
        switch (choice) {
            case 1: markAttendance(); break;
            case 2: viewAttendanceByDate(); break;
            case 3: studentAttendanceReport(); break;
            case 4: attendanceSummary(); break;
            case 5: return;
            default:
                cout << "\n\tInvalid choice! Please try again.\n";
                pauseMs(1500);
        }
    }
}

// ----------------------------------------------------------------------------
// main
// ----------------------------------------------------------------------------
int main() {
    clearScreen();
    animateText("===== Welcome to Student Record Management System  =====");
    cout << "\n\t\tPrepared by SAHIL SHARMA, AMAN LAMICHHANE, SANGIT POUDEL\n\n"
         << " Please verify you're the admin!\n\n";

    if (!authenticateAdmin()) return 0;

    animateText("Login successful! Welcome admin...");
    pauseMs(2000);

    while (true) {
        displayMenu();
        int choice;
        if (!parseInt(readLine("\tEnter your choice (1-8): "), choice)) continue;

        switch (choice) {
            case 1: addStudent(); break;
            case 2: viewStudents(); break;
            case 3: viewStudentsByFaculty(); break;
            case 4: updateStudent(); break;
            case 5: searchStudent(); break;
            case 6: deleteStudent(); break;
            case 7: attendanceMenu(); break;
            case 8:
                clearScreen();
                animateText("\n\n\n\tThank you for using the system! Exiting...");
                pauseMs(2000);
                return 0;
            default:
                cout << "\n\tInvalid choice! Please try again.\n";
                pauseMs(2000);
        }
    }
    return 0;
}

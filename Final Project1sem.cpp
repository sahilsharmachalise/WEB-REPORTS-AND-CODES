#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include <windows.h>

#define SCIENCE_TECH 1
#define MANAGEMENT 2
#define EDUCATION 3

struct Student {
    int id;
    char firstName[50];
    char lastName[50];
    int faculty;
    char email[50];
    char phone[15];
    char address[100];
    char level[20];
    char program[50];
    char guardianName[50];
    char dob[15];
};

// Function Prototypes
void addStudent();
void viewStudents();
void viewstudentsfac();
void updateStudent();
void searchStudent();
void deletestudent();
void displayMenu();
int authenticateAdmin();
void animateText(const char *text);
void hidepass(char *password);
int parseStudentLine(char *line, struct Student *student);
void printFacultyName(int faculty, char *out);
int studentIdExists(int id);
int isValidDob(const char *dob);

int main() {
    int choice;
    system("cls");
    animateText("===== Welcome to Student Record Management System  =====");
    printf("\n\t\tPrepared by SAHIL SHARMA ,AMAN LAMICHANE,SANGIT POUDEL\n\n");
    printf(" Please verify you're the admin!\n\n");

    if (!authenticateAdmin()) {
        return 0;
    }

    animateText("Login successful! Welcome admin...");
    Sleep(2000);

    // Admin is already authenticated once at login; no need to
    // re-prompt for the password on every single menu action.
    while (1) {
        displayMenu();
        printf("\tEnter your choice (1-7): ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        switch (choice) {
            case 1: addStudent(); break;
            case 2: viewStudents(); break;
            case 3: viewstudentsfac(); break;
            case 4: updateStudent(); break;
            case 5: searchStudent(); break;
            case 6: deletestudent(); break;
            case 7:
                system("cls");
                animateText("\n\n\n\tThank you for using the system! Exiting...");
                Sleep(2000);
                return 0;
            default:
                printf("\n\tInvalid choice! Please try again.\n");
                Sleep(2000);
        }
    }
    return 0;
}

void animateText(const char *text) {
    for (int i = 0; text[i] != '\0'; i++) {
        printf("%c", text[i]);
        fflush(stdout);
        Sleep(45); // ~45ms per character
    }
    printf("\n");
}

void hidepass(char *password) {
    int i = 0;
    char ch;

    while ((ch = _getch()) != '\r' && ch != '\n' && i < 19) {
        if (ch == 8 || ch == 127) { // backspace
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else {
            password[i++] = ch;
            printf("*");
        }
    }
    password[i] = '\0';
    printf("\n");
}

int authenticateAdmin() {
    char password[20];
    int attempts = 0;
    const int MAX_ATTEMPTS = 3;

    while (attempts < MAX_ATTEMPTS) {
        system("cls");
        if (attempts > 0) {
            printf("\n\tIncorrect password! Attempts remaining: %d\n", MAX_ATTEMPTS - attempts);
        }
        printf("\n\tEnter admin password to proceed: ");
        hidepass(password);

        if (strcmp(password, "project") == 0) {
            return 1;
        }

        attempts++;
    }

    system("cls");
    printf("\n\n\n\tIncorrect password! Access denied.\n");
    Sleep(2000);
    return 0;
}

void displayMenu() {
    system("cls");
    printf("\t\tStudent Record Management System\n");
    printf("\t......................................\n");
    printf("\t\t=== Main Menu ===\n");
    printf("\t......................................\n");
    printf("\t1. Add Student\n");
    printf("\t2. View Students\n");
    printf("\t3. View Students by Faculty\n");
    printf("\t4. Update Student\n");
    printf("\t5. Search Student by ID\n");
    printf("\t6. Delete Student Record\n");
    printf("\t7. Exit\n\n");
}

// Helper: parse one line from students.txt into a Student struct.
// Returns 1 on success, 0 if the line is malformed.
int parseStudentLine(char *line, struct Student *student) {
    int parsed = sscanf(line, "%d|%49[^|]|%49[^|]|%d|%49[^|]|%14[^|]|%99[^|]|%19[^|]|%49[^|]|%49[^|]|%14[^|\n]",
                         &student->id, student->firstName, student->lastName,
                         &student->faculty, student->email, student->phone,
                         student->address, student->level, student->program,
                         student->guardianName, student->dob);
    return parsed == 11;
}

void printFacultyName(int faculty, char *out) {
    switch (faculty) {
        case 1: strcpy(out, "Science & Tech"); break;
        case 2: strcpy(out, "Management"); break;
        case 3: strcpy(out, "Education"); break;
        default: strcpy(out, "Unknown");
    }
}

// Checks whether a student with the given ID already exists in students.txt.
// Returns 1 if found, 0 otherwise (also 0 if the file doesn't exist yet).
int studentIdExists(int id) {
    FILE *fp = fopen("students.txt", "r");
    if (fp == NULL) return 0;

    struct Student student;
    char line[450];
    int exists = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue;
        if (!parseStudentLine(line, &student)) continue;
        if (student.id == id) {
            exists = 1;
            break;
        }
    }

    fclose(fp);
    return exists;
}

// Validates a DOB string in DD/MM/YYYY format.
// Checks: correct shape, month in 1-12, day in 1-(days in that month,
// accounting for leap years), and a sane year range (1900-2026, since
// the system currently runs in 2026 and no student can be born after
// the current year).
int isValidDob(const char *dob) {
    // 1) Shape check: exactly 10 chars, digits in the right places, slashes at 2 and 5
    if (strlen(dob) != 10) return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            if (dob[i] != '/') return 0;
        } else {
            if (!isdigit((unsigned char)dob[i])) return 0;
        }
    }

    // 2) Extract day, month, year as numbers
    int day, month, year;
    if (sscanf(dob, "%d/%d/%d", &day, &month, &year) != 3) return 0;

    // 3) Sane year range - reject things like year 2000000 or year 0
    const int CURRENT_YEAR = 2026;
    const int MIN_YEAR = 1900;
    if (year < MIN_YEAR || year > CURRENT_YEAR) return 0;

    // 4) Month must be 1-12
    if (month < 1 || month > 12) return 0;

    // 5) Day must be valid for that specific month (handles Feb/leap years,
    //    and 30 vs 31 day months) - rejects things like day 32 or day 45
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (isLeap) daysInMonth[1] = 29;

    if (day < 1 || day > daysInMonth[month - 1]) return 0;

    return 1;
}

void addStudent() {
    system("cls");
    struct Student newStudent;
    FILE *fp;
    int facultyChoice;

    printf("=== Add Student ===\n\n");
    printf("Select Faculty:\n");
    printf("1. Science and Technology\n");
    printf("2. Management\n");
    printf("3. Education\n");
    printf("Enter faculty choice (1-3): ");
    scanf("%d", &facultyChoice);
    while (getchar() != '\n');

    if (facultyChoice < 1 || facultyChoice > 3) {
        printf("\nInvalid faculty choice!\n");
        Sleep(2000);
        return;
    }

    // ID validation loop: keep asking until a unique, unused ID is given.
    while (1) {
        printf("Enter student ID: ");
        scanf("%d", &newStudent.id);
        while (getchar() != '\n');

        if (studentIdExists(newStudent.id)) {
            printf("\nID already exists! Please enter a different ID.\n\n");
            continue;
        }
        break;
    }

    printf("Enter first name: ");
    scanf("%s", newStudent.firstName);
    printf("Enter last name: ");
    scanf("%s", newStudent.lastName);
    printf("Enter guardian name: ");
    while (getchar() != '\n'); // in case any leftover, though scanf %s already consumed
    scanf(" %[^\n]", newStudent.guardianName);
    printf("Enter email: ");
    scanf("%s", newStudent.email);

    // Phone validation loop
    while (1) {
        printf("Enter phone (10 digits): ");
        scanf("%s", newStudent.phone);
        if (strlen(newStudent.phone) == 10) {
            int valid = 1;
            for (int i = 0; i < 10; i++) {
                if (!isdigit((unsigned char)newStudent.phone[i])) {
                    valid = 0;
                    break;
                }
            }
            if (valid) break;
            printf("\nInvalid phone number! Digits only.\n");
        } else {
            printf("\nPhone must be exactly 10 digits!\n");
        }
    }

    // DOB validation loop
    while (1) {
        printf("Enter Date of Birth (DD/MM/YYYY): ");
        scanf("%s", newStudent.dob);
        if (isValidDob(newStudent.dob)) break;
        printf("\nInvalid date! Check the day/month/year are real (e.g. month 1-12, day within that month's limit, year between 1900-2026).\n");
    }

    while (getchar() != '\n'); // clear leftover newline before reading address
    printf("Enter address: ");
    scanf(" %[^\n]", newStudent.address);
    printf("Enter level : ");
    scanf("%s", newStudent.level);
    printf("Enter program : ");
    scanf("%s", newStudent.program);

    newStudent.faculty = facultyChoice;

    // Guard against '|' characters breaking the file format
    if (strchr(newStudent.guardianName, '|') || strchr(newStudent.address, '|')) {
        printf("\nError: fields cannot contain the '|' character!\n");
        Sleep(2000);
        return;
    }

    fp = fopen("students.txt", "a");
    if (fp == NULL) {
        printf("\nError opening file!\n");
        Sleep(2000);
        return;
    }

    fprintf(fp, "%d|%s|%s|%d|%s|%s|%s|%s|%s|%s|%s\n",
            newStudent.id, newStudent.firstName, newStudent.lastName,
            newStudent.faculty, newStudent.email, newStudent.phone,
            newStudent.address, newStudent.level, newStudent.program,
            newStudent.guardianName, newStudent.dob);

    fclose(fp);
    printf("\nStudent added successfully!\n");
    Sleep(2000);
}

void viewStudents() {
    system("cls");
    FILE *fp;
    struct Student student;
    int count = 0;

    printf("=== All Students ===\n\n");
    fp = fopen("students.txt", "r");
    if (fp == NULL) {
        printf("No students found!\n");
        Sleep(2000);
        return;
    }

    printf("%-5s %-12s %-12s %-15s %-12s %-15s %-15s %-12s\n",
           "ID", "First Name", "Last Name", "Faculty", "Level", "Program", "Guardian", "DOB");

    char line[450];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue; // skip blank lines

        if (!parseStudentLine(line, &student)) continue; // skip malformed/corrupted lines

        char fac[20];
        printFacultyName(student.faculty, fac);
        printf("%-5d %-12s %-12s %-15s %-12s %-15s %-15s %-12s\n",
               student.id, student.firstName, student.lastName, fac,
               student.level, student.program, student.guardianName, student.dob);
        count++;
    }
    fclose(fp);
    printf("\nTotal Students: %d\n", count);
    printf("\nPress Enter to go back to the menu...");
    getchar();
}

void viewstudentsfac() {
    system("cls");
    FILE *fp;
    struct Student student;
    int facultyChoice, found = 0;
    char facultyName[20];

    printf("=== View Students by Faculty ===\n\n");
    printf("1. Science and Technology\n2. Management\n3. Education\n");
    printf("Enter faculty choice (1-3): ");
    scanf("%d", &facultyChoice);
    while (getchar() != '\n');

    if (facultyChoice < 1 || facultyChoice > 3) {
        printf("\nInvalid faculty choice!\n");
        Sleep(2000);
        return;
    }

    printFacultyName(facultyChoice, facultyName);

    fp = fopen("students.txt", "r");
    if (fp == NULL) {
        printf("No students found!\n");
        Sleep(2000);
        return;
    }

    printf("\nStudents in %s:\n\n", facultyName);
    printf("%-5s %-12s %-12s %-15s\n", "ID", "First", "Last", "Program");

    char line[450];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue;

        if (!parseStudentLine(line, &student)) continue;

        if (student.faculty == facultyChoice) {
            printf("%-5d %-12s %-12s %-15s\n",
                   student.id, student.firstName, student.lastName, student.program);
            found = 1;
        }
    }
    fclose(fp);

    if (!found) printf("No students found in this faculty.\n");
    printf("\nPress Enter to go back to the menu...");
    getchar();
}

void updateStudent() {
    system("cls");
    FILE *fp, *temp;
    struct Student student;
    int targetId, found = 0;

    printf("=== Update Student ===\n\n");
    fp = fopen("students.txt", "r");
    if (fp == NULL) {
        printf("No students found!\n");
        Sleep(2000);
        return;
    }

    printf("Enter student ID to update: ");
    scanf("%d", &targetId);
    while (getchar() != '\n');

    temp = fopen("temp_students.txt", "w");
    if (temp == NULL) {
        printf("\nError creating temporary file!\n");
        fclose(fp);
        Sleep(2000);
        return;
    }

    char line[450];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue;

        if (!parseStudentLine(line, &student)) {
            // preserve any line we can't parse, unchanged
            fputs(line, temp);
            continue;
        }

        if (student.id == targetId) {
            found = 1;
            char fac[20];
            printFacultyName(student.faculty, fac);
            printf("\nCurrent details:\n");
            printf("First Name : %s\n", student.firstName);
            printf("Last Name  : %s\n", student.lastName);
            printf("Faculty    : %s\n", fac);
            printf("Email      : %s\n", student.email);
            printf("Phone      : %s\n", student.phone);
            printf("Address    : %s\n", student.address);
            printf("Level      : %s\n", student.level);
            printf("Program    : %s\n", student.program);
            printf("Guardian   : %s\n", student.guardianName);
            printf("DOB        : %s\n\n", student.dob);

            printf("Enter new first name (or press Enter to keep current): ");
            char buf[100];
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.firstName, buf, sizeof(student.firstName) - 1);

            printf("Enter new last name (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.lastName, buf, sizeof(student.lastName) - 1);

            printf("Enter new guardian name (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.guardianName, buf, sizeof(student.guardianName) - 1);

            printf("Enter new email (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.email, buf, sizeof(student.email) - 1);

            while (1) {
                printf("Enter new phone (10 digits, or press Enter to keep current): ");
                fgets(buf, sizeof(buf), stdin);
                buf[strcspn(buf, "\n")] = '\0';
                if (strlen(buf) == 0) break; // keep current
                if (strlen(buf) == 10) {
                    int valid = 1;
                    for (int i = 0; i < 10; i++) {
                        if (!isdigit((unsigned char)buf[i])) { valid = 0; break; }
                    }
                    if (valid) {
                        strncpy(student.phone, buf, sizeof(student.phone) - 1);
                        break;
                    }
                }
                printf("Invalid phone number! Must be exactly 10 digits.\n");
            }

            while (1) {
                printf("Enter new DOB (DD/MM/YYYY, or press Enter to keep current): ");
                fgets(buf, sizeof(buf), stdin);
                buf[strcspn(buf, "\n")] = '\0';
                if (strlen(buf) == 0) break; // keep current
                if (isValidDob(buf)) {
                    strncpy(student.dob, buf, sizeof(student.dob) - 1);
                    break;
                }
                printf("Invalid date! Check the day/month/year are real (e.g. month 1-12, day within that month's limit, year between 1900-2026).\n");
            }

            printf("Enter new address (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.address, buf, sizeof(student.address) - 1);

            printf("Enter new level (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.level, buf, sizeof(student.level) - 1);

            printf("Enter new program (or press Enter to keep current): ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            if (strlen(buf) > 0) strncpy(student.program, buf, sizeof(student.program) - 1);
        }

        fprintf(temp, "%d|%s|%s|%d|%s|%s|%s|%s|%s|%s|%s\n",
                student.id, student.firstName, student.lastName,
                student.faculty, student.email, student.phone,
                student.address, student.level, student.program,
                student.guardianName, student.dob);
    }

    fclose(fp);
    fclose(temp);

    remove("students.txt");
    rename("temp_students.txt", "students.txt");

    if (found) {
        printf("\nStudent updated successfully!\n");
    } else {
        printf("\nNo student found with ID %d.\n", targetId);
    }
    Sleep(2000);
}

void searchStudent() {
    system("cls");
    FILE *fp;
    struct Student student;
    int targetId, found = 0;

    printf("=== Search Student by ID ===\n\n");
    fp = fopen("students.txt", "r");
    if (fp == NULL) {
        printf("No students found!\n");
        Sleep(2000);
        return;
    }

    printf("Enter student ID to search: ");
    scanf("%d", &targetId);
    while (getchar() != '\n');

    char line[450];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue;

        if (!parseStudentLine(line, &student)) continue;

        if (student.id == targetId) {
            char fac[20];
            printFacultyName(student.faculty, fac);
            printf("\n--- Student Found ---\n");
            printf("ID         : %d\n", student.id);
            printf("First Name : %s\n", student.firstName);
            printf("Last Name  : %s\n", student.lastName);
            printf("Guardian   : %s\n", student.guardianName);
            printf("Faculty    : %s\n", fac);
            printf("Email      : %s\n", student.email);
            printf("Phone      : %s\n", student.phone);
            printf("Address    : %s\n", student.address);
            printf("Level      : %s\n", student.level);
            printf("Program    : %s\n", student.program);
            printf("DOB        : %s\n", student.dob);
            found = 1;
            break;
        }
    }
    fclose(fp);

    if (!found) {
        printf("\nNo student found with ID %d.\n", targetId);
    }

    printf("\nPress Enter to go back to the menu...");
    getchar();
}

void deletestudent() {
    system("cls");
    FILE *fp, *temp;
    struct Student student;
    int targetId, found = 0;

    printf("=== Delete Student ===\n\n");
    fp = fopen("students.txt", "r");
    if (fp == NULL) {
        printf("No students found!\n");
        Sleep(2000);
        return;
    }

    printf("Enter student ID to delete: ");
    scanf("%d", &targetId);
    while (getchar() != '\n');

    temp = fopen("temp_students.txt", "w");
    if (temp == NULL) {
        printf("\nError creating temporary file!\n");
        fclose(fp);
        Sleep(2000);
        return;
    }

    char line[450];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '\n' || line[0] == '\0') continue;

        if (!parseStudentLine(line, &student)) {
            fputs(line, temp); // preserve unparsable lines unchanged
            continue;
        }

        if (student.id == targetId) {
            found = 1;
            continue; // skip writing this record -> effectively deletes it
        }

        fprintf(temp, "%d|%s|%s|%d|%s|%s|%s|%s|%s|%s|%s\n",
                student.id, student.firstName, student.lastName,
                student.faculty, student.email, student.phone,
                student.address, student.level, student.program,
                student.guardianName, student.dob);
    }

    fclose(fp);
    fclose(temp);

    remove("students.txt");
    rename("temp_students.txt", "students.txt");

    if (found) {
        printf("\nStudent with ID %d deleted successfully!\n", targetId);
    } else {
        printf("\nNo student found with ID %d.\n", targetId);
    }
    Sleep(2000);
}

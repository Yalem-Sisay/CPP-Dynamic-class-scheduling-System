#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "change_log.h"
#include "models.h"
#include "session.h"
#include "teacher_data.h"
#include "utils.h"
#include "users.h"

using namespace std;

const char TEACHER_DATA_FILE[] = "data/teachers.txt";

// NEW (string parsing): validates complete numeric fields read from the teacher file.
bool parseStoredTeacherNumber(const string &line, int &number) {
    istringstream input(line);
    char extraCharacter;

    return (input >> number) && !(input >> extraCharacter);
}

int findTeacherById(const Teacher teachers[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (teachers[i].id == id) {
            return i;
        }
    }

    return -1;
}

bool loadTeachers(Teacher teachers[], int &count) {
    ifstream input(TEACHER_DATA_FILE);

    if (!input.is_open()) {
        ofstream createFile(TEACHER_DATA_FILE, ios::app);
        if (!createFile) {
            cout << "Error: could not create " << TEACHER_DATA_FILE << "." << endl;
            return false;
        }
        createFile.close();
        input.open(TEACHER_DATA_FILE);
        if (!input.is_open()) {
            cout << "Error: could not open " << TEACHER_DATA_FILE << "." << endl;
            return false;
        }
    }

    count = 0;
    string idLine;

    while (getline(input, idLine)) {
        Teacher teacher;
        string nameLine;
        string departmentLine;

        if (!parseStoredTeacherNumber(idLine, teacher.id) || teacher.id <= 0 ||
            !getline(input, nameLine) || nameLine.empty() ||
            nameLine.length() >= sizeof(teacher.name) ||
            !getline(input, departmentLine) || departmentLine.empty() ||
            departmentLine.length() >= sizeof(teacher.department)) {
            cout << "Error: invalid teacher data in " << TEACHER_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }

        if (count == MAX_TEACHERS) {
            cout << "Error: " << TEACHER_DATA_FILE << " contains more than "
                 << MAX_TEACHERS << " teachers." << endl;
            return false;
        }

        if (findTeacherById(teachers, count, teacher.id) != -1) {
            cout << "Error: duplicate teacher ID " << teacher.id
                 << " in " << TEACHER_DATA_FILE << "." << endl;
            return false;
        }

        for (size_t i = 0; i < nameLine.length(); i++) {
            teacher.name[i] = nameLine[i];
        }
        teacher.name[nameLine.length()] = '\0';

        for (size_t i = 0; i < departmentLine.length(); i++) {
            teacher.department[i] = departmentLine[i];
        }
        teacher.department[departmentLine.length()] = '\0';

        teachers[count] = teacher;
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << TEACHER_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool teacherIdExists(int id, bool &exists) {
    Teacher teachers[MAX_TEACHERS];
    int count = 0;
    if (!loadTeachers(teachers, count)) {
        return false;
    }

    exists = findTeacherById(teachers, count, id) != -1;
    return true;
}

bool getTeacherList(Teacher teachers[], int &count) {
    return loadTeachers(teachers, count);
}

bool saveTeachers(const Teacher teachers[], int count) {
    ofstream output(TEACHER_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << TEACHER_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << teachers[i].id << '\n'
               << teachers[i].name << '\n'
               << teachers[i].department << '\n';
    }

    if (!output) {
        cout << "Error: could not finish writing " << TEACHER_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool readTeacherText(const char *prompt, const char *fieldName,
                     char value[], int valueSize) {
    string input;

    while (true) {
        cout << prompt;
        if (!getline(cin, input)) {
            return false;
        }

        if (input.empty() || input.length() >= static_cast<size_t>(valueSize)) {
            cout << fieldName << " must contain 1 to " << (valueSize - 1)
                 << " characters." << endl;
            continue;
        }

        for (size_t i = 0; i < input.length(); i++) {
            value[i] = input[i];
        }
        value[input.length()] = '\0';
        return true;
    }
}

bool addTeacher(Teacher teachers[], int &count) {
    if (count == MAX_TEACHERS) {
        cout << "Teacher list is full (" << MAX_TEACHERS << " teachers)." << endl;
        return true;
    }

    Teacher teacher;
    if (!getIntegerInput("Enter teacher ID: ", 1, INT_MAX, teacher.id)) {
        return false;
    }

    if (findTeacherById(teachers, count, teacher.id) != -1) {
        cout << "A teacher with that ID already exists." << endl;
        return true;
    }

    if (!readTeacherText("Enter teacher name: ", "Teacher name",
                         teacher.name, sizeof(teacher.name)) ||
        !readTeacherText("Enter department: ", "Department",
                         teacher.department, sizeof(teacher.department))) {
        return false;
    }

    teachers[count] = teacher;
    if (saveTeachers(teachers, count + 1)) {
        count++;
        cout << "Teacher added." << endl;
    }

    return true;
}

void viewTeachers(const Teacher teachers[], int count) {
    if (count == 0) {
        cout << "No teachers have been added." << endl;
        return;
    }

    cout << "\nTeachers" << endl;
    for (int i = 0; i < count; i++) {
        cout << "ID: " << teachers[i].id
             << " | Name: " << teachers[i].name
             << " | Department: " << teachers[i].department << endl;
    }
}

bool editTeacher(Teacher teachers[], int count) {
    int id;
    if (!getIntegerInput("Enter the ID of the teacher to edit: ", 1, INT_MAX, id)) {
        return false;
    }

    int teacherIndex = findTeacherById(teachers, count, id);
    if (teacherIndex == -1) {
        cout << "Teacher not found." << endl;
        return true;
    }

    Teacher updatedTeacher = teachers[teacherIndex];
    int updatedId;

    while (true) {
        if (!getIntegerInput("Enter the new teacher ID: ", 1, INT_MAX, updatedId)) {
            return false;
        }

        int duplicateIndex = findTeacherById(teachers, count, updatedId);
        if (duplicateIndex != -1 && duplicateIndex != teacherIndex) {
            cout << "A teacher with that ID already exists." << endl;
            continue;
        }
        if (updatedId != id) {
            bool usedInClass;
            if (!isTeacherUsedInClass(id, usedInClass)) {
                return false;
            }
            if (usedInClass) {
                cout << "Cannot change this teacher ID because a class uses it." << endl;
                continue;
            }
        }
        break;
    }

    updatedTeacher.id = updatedId;
    if (!readTeacherText("Enter teacher name: ", "Teacher name",
                         updatedTeacher.name, sizeof(updatedTeacher.name)) ||
        !readTeacherText("Enter department: ", "Department",
                         updatedTeacher.department, sizeof(updatedTeacher.department))) {
        return false;
    }

    Teacher originalTeacher = teachers[teacherIndex];
    teachers[teacherIndex] = updatedTeacher;
    if (saveTeachers(teachers, count)) {
        if (updatedId != id && !updateTeacherAccountLinks(id, updatedId)) {
            teachers[teacherIndex] = originalTeacher;
            if (!saveTeachers(teachers, count)) {
                cout << "Error: could not restore the teacher record." << endl;
            }
            return true;
        }
        cout << "Teacher updated." << endl;
    } else {
        teachers[teacherIndex] = originalTeacher;
    }

    return true;
}

bool deleteTeacher(Teacher teachers[], int &count) {
    int id;
    if (!getIntegerInput("Enter the ID of the teacher to delete: ", 1, INT_MAX, id)) {
        return false;
    }

    int teacherIndex = findTeacherById(teachers, count, id);
    if (teacherIndex == -1) {
        cout << "Teacher not found." << endl;
        return true;
    }

    bool usedInClass;
    if (!isTeacherUsedInClass(id, usedInClass)) {
        return true;
    }
    if (usedInClass) {
        cout << "Cannot delete this teacher because a class uses it." << endl;
        return true;
    }

    Teacher deletedTeacher = teachers[teacherIndex];
    for (int i = teacherIndex; i < count - 1; i++) {
        teachers[i] = teachers[i + 1];
    }

    if (saveTeachers(teachers, count - 1)) {
        if (!deleteTeacherAccounts(id)) {
            for (int i = count - 1; i > teacherIndex; i--) {
                teachers[i] = teachers[i - 1];
            }
            teachers[teacherIndex] = deletedTeacher;
            if (!saveTeachers(teachers, count)) {
                cout << "Error: could not restore the teacher record." << endl;
            }
            return true;
        }
        count--;
        cout << "Teacher deleted." << endl;
    } else {
        for (int i = count - 1; i > teacherIndex; i--) {
            teachers[i] = teachers[i - 1];
        }
        teachers[teacherIndex] = deletedTeacher;
    }

    return true;
}

bool manageTeachers() {
    Teacher teachers[MAX_TEACHERS];
    int count = 0;

    // NEW (text-file storage): loading and saving keeps teachers available between runs.
    if (!loadTeachers(teachers, count)) {
        return true;
    }

    int choice;
    while (true) {
        cout << "\nTeacher Management" << endl;
        cout << "1. Add teacher" << endl;
        cout << "2. View teachers" << endl;
        cout << "3. Edit teacher" << endl;
        cout << "4. Delete teacher" << endl;
        cout << "5. Back" << endl;
        cout << "6. Logout" << endl;

        if (!getMenuChoice(1, 6, choice)) {
            return false;
        }

        if (choice == 1) {
            if (!beginChange("Add teacher") ||
                !completeChange(addTeacher(teachers, count))) {
                return false;
            }
        } else if (choice == 2) {
            viewTeachers(teachers, count);
        } else if (choice == 3) {
            if (!beginChange("Edit teacher") ||
                !completeChange(editTeacher(teachers, count))) {
                return false;
            }
        } else if (choice == 4) {
            if (!beginChange("Delete teacher") ||
                !completeChange(deleteTeacher(teachers, count))) {
                return false;
            }
        } else if (choice == 5) {
            return true;
        } else {
            logoutRequested = true;
            return true;
        }
    }
}

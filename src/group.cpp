#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "change_log.h"
#include "group.h"
#include "models.h"
#include "session.h"
#include "utils.h"
#include "users.h"

using namespace std;

const int MAX_GROUPS = 100;
const char GROUP_DATA_FILE[] = "data/groups.txt";

// NEW (string parsing): validates complete numeric fields read from the group file.
bool parseStoredGroupNumber(const string &line, int &number) {
    istringstream input(line);
    char extraCharacter;

    return (input >> number) && !(input >> extraCharacter);
}

int findGroupById(const StudentGroup groups[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (groups[i].id == id) {
            return i;
        }
    }

    return -1;
}

bool loadGroups(StudentGroup groups[], int &count) {
    ifstream input(GROUP_DATA_FILE);

    if (!input.is_open()) {
        ofstream createFile(GROUP_DATA_FILE, ios::app);
        if (!createFile) {
            cout << "Error: could not create " << GROUP_DATA_FILE << "." << endl;
            return false;
        }
        createFile.close();
        input.open(GROUP_DATA_FILE);
        if (!input.is_open()) {
            cout << "Error: could not open " << GROUP_DATA_FILE << "." << endl;
            return false;
        }
    }

    count = 0;
    string idLine;

    while (getline(input, idLine)) {
        StudentGroup group;
        string nameLine;
        string sizeLine;

        if (!parseStoredGroupNumber(idLine, group.id) || group.id <= 0 ||
            !getline(input, nameLine) || nameLine.empty() ||
            nameLine.length() >= sizeof(group.name) ||
            !getline(input, sizeLine) ||
            !parseStoredGroupNumber(sizeLine, group.studentCount) ||
            group.studentCount <= 0) {
            cout << "Error: invalid group data in " << GROUP_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }

        if (count == MAX_GROUPS) {
            cout << "Error: " << GROUP_DATA_FILE << " contains more than "
                 << MAX_GROUPS << " groups." << endl;
            return false;
        }

        if (findGroupById(groups, count, group.id) != -1) {
            cout << "Error: duplicate group ID " << group.id
                 << " in " << GROUP_DATA_FILE << "." << endl;
            return false;
        }

        for (size_t i = 0; i < nameLine.length(); i++) {
            group.name[i] = nameLine[i];
        }
        group.name[nameLine.length()] = '\0';
        groups[count] = group;
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << GROUP_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool groupIdExists(int id, bool &exists) {
    StudentGroup groups[MAX_GROUPS];
    int count = 0;
    if (!loadGroups(groups, count)) {
        return false;
    }

    exists = findGroupById(groups, count, id) != -1;
    return true;
}

bool getGroupSize(int id, int &size, bool &exists) {
    StudentGroup groups[MAX_GROUPS];
    int count = 0;
    if (!loadGroups(groups, count)) {
        return false;
    }

    int groupIndex = findGroupById(groups, count, id);
    exists = groupIndex != -1;
    if (exists) {
        size = groups[groupIndex].studentCount;
    }
    return true;
}

bool saveGroups(const StudentGroup groups[], int count) {
    ofstream output(GROUP_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << GROUP_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << groups[i].id << '\n'
               << groups[i].name << '\n'
               << groups[i].studentCount << '\n';
    }

    if (!output) {
        cout << "Error: could not finish writing " << GROUP_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool readGroupName(char name[], int nameSize) {
    string input;

    while (true) {
        cout << "Enter group name: ";
        if (!getline(cin, input)) {
            return false;
        }

        if (input.empty() || input.length() >= static_cast<size_t>(nameSize)) {
            cout << "Group name must contain 1 to " << (nameSize - 1)
                 << " characters." << endl;
            continue;
        }

        for (size_t i = 0; i < input.length(); i++) {
            name[i] = input[i];
        }
        name[input.length()] = '\0';
        return true;
    }
}

bool addGroup(StudentGroup groups[], int &count) {
    if (count == MAX_GROUPS) {
        cout << "Group list is full (" << MAX_GROUPS << " groups)." << endl;
        return true;
    }

    StudentGroup group;
    if (!getIntegerInput("Enter group ID: ", 1, INT_MAX, group.id)) {
        return false;
    }

    if (findGroupById(groups, count, group.id) != -1) {
        cout << "A group with that ID already exists." << endl;
        return true;
    }

    if (!readGroupName(group.name, sizeof(group.name)) ||
        !getIntegerInput("Enter group size: ", 1, INT_MAX, group.studentCount)) {
        return false;
    }

    groups[count] = group;
    if (saveGroups(groups, count + 1)) {
        count++;
        cout << "Group added." << endl;
    }

    return true;
}

void viewGroups(const StudentGroup groups[], int count) {
    if (count == 0) {
        cout << "No student groups have been added." << endl;
        return;
    }

    cout << "\nStudent Groups" << endl;
    for (int i = 0; i < count; i++) {
        cout << "ID: " << groups[i].id
             << " | Name: " << groups[i].name
             << " | Size: " << groups[i].studentCount << endl;
    }
}

bool editGroup(StudentGroup groups[], int count) {
    int id;
    if (!getIntegerInput("Enter the ID of the group to edit: ", 1, INT_MAX, id)) {
        return false;
    }

    int groupIndex = findGroupById(groups, count, id);
    if (groupIndex == -1) {
        cout << "Group not found." << endl;
        return true;
    }

    StudentGroup updatedGroup = groups[groupIndex];
    int updatedId;

    while (true) {
        if (!getIntegerInput("Enter the new group ID: ", 1, INT_MAX, updatedId)) {
            return false;
        }

        int duplicateIndex = findGroupById(groups, count, updatedId);
        if (duplicateIndex != -1 && duplicateIndex != groupIndex) {
            cout << "A group with that ID already exists." << endl;
            continue;
        }
        if (updatedId != id) {
            bool usedInClass;
            if (!isGroupUsedInClass(id, usedInClass)) {
                return false;
            }
            if (usedInClass) {
                cout << "Cannot change this group ID because a class uses it." << endl;
                continue;
            }
        }
        break;
    }

    updatedGroup.id = updatedId;
    if (!readGroupName(updatedGroup.name, sizeof(updatedGroup.name)) ||
        !getIntegerInput("Enter the new group size: ", 1, INT_MAX,
                         updatedGroup.studentCount)) {
        return false;
    }

    StudentGroup originalGroup = groups[groupIndex];
    groups[groupIndex] = updatedGroup;
    if (saveGroups(groups, count)) {
        cout << "Group updated." << endl;
    } else {
        groups[groupIndex] = originalGroup;
    }

    return true;
}

bool deleteGroup(StudentGroup groups[], int &count) {
    int id;
    if (!getIntegerInput("Enter the ID of the group to delete: ", 1, INT_MAX, id)) {
        return false;
    }

    int groupIndex = findGroupById(groups, count, id);
    if (groupIndex == -1) {
        cout << "Group not found." << endl;
        return true;
    }

    bool usedInClass;
    if (!isGroupUsedInClass(id, usedInClass)) {
        return true;
    }
    if (usedInClass) {
        cout << "Cannot delete this group because a class uses it." << endl;
        return true;
    }

    StudentGroup deletedGroup = groups[groupIndex];
    for (int i = groupIndex; i < count - 1; i++) {
        groups[i] = groups[i + 1];
    }

    if (saveGroups(groups, count - 1)) {
        count--;
        cout << "Group deleted." << endl;
    } else {
        for (int i = count - 1; i > groupIndex; i--) {
            groups[i] = groups[i - 1];
        }
        groups[groupIndex] = deletedGroup;
    }

    return true;
}

bool manageGroups() {
    StudentGroup groups[MAX_GROUPS];
    int count = 0;

    // NEW (text-file storage): loading and saving keeps groups available between runs.
    if (!loadGroups(groups, count)) {
        return true;
    }

    int choice;
    while (true) {
        cout << "\nStudent Group Management" << endl;
        cout << "1. Add group" << endl;
        cout << "2. View groups" << endl;
        cout << "3. Edit group" << endl;
        cout << "4. Delete group" << endl;
        cout << "5. Back" << endl;
        cout << "6. Logout" << endl;

        if (!getMenuChoice(1, 6, choice)) {
            return false;
        }

        if (choice == 1) {
            if (!beginChange("Add student group") ||
                !completeChange(addGroup(groups, count))) {
                return false;
            }
        } else if (choice == 2) {
            viewGroups(groups, count);
        } else if (choice == 3) {
            if (!beginChange("Edit student group") ||
                !completeChange(editGroup(groups, count))) {
                return false;
            }
        } else if (choice == 4) {
            if (!beginChange("Delete student group") ||
                !completeChange(deleteGroup(groups, count))) {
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

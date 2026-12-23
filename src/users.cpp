#include <climits>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "change_log.h"
#include "models.h"
#include "teacher_data.h"
#include "users.h"
#include "utils.h"

using namespace std;

const int MAX_USERS = 100;
const char USER_DATA_FILE[] = "data/users.txt";

bool logoutRequested = false;

bool parseUserNumber(const string &text, int &number) {
    istringstream input(text);
    char extraCharacter;
    return (input >> number) && !(input >> extraCharacter);
}

bool usernameExists(const User users[], int count, const char username[]) {
    for (int i = 0; i < count; i++) {
        if (strcmp(users[i].username, username) == 0) {
            return true;
        }
    }
    return false;
}

bool userIdExists(const User users[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (users[i].id == id) {
            return true;
        }
    }
    return false;
}

// NEW (account record parsing): reads the pipe-separated fields from users.txt.
bool parseUserRecord(const string &line, User &user) {
    size_t separators[4];
    size_t start = 0;
    for (int i = 0; i < 4; i++) {
        separators[i] = line.find('|', start);
        if (separators[i] == string::npos) {
            return false;
        }
        start = separators[i] + 1;
    }
    if (line.find('|', start) != string::npos) {
        return false;
    }

    string idText = line.substr(0, separators[0]);
    string username = line.substr(separators[0] + 1,
                                  separators[1] - separators[0] - 1);
    string password = line.substr(separators[1] + 1,
                                  separators[2] - separators[1] - 1);
    string role = line.substr(separators[2] + 1,
                              separators[3] - separators[2] - 1);
    string teacherText = line.substr(separators[3] + 1);

    if (!parseUserNumber(idText, user.id) || user.id <= 0 ||
        username.empty() || username.length() >= sizeof(user.username) ||
        password.empty() || password.length() >= sizeof(user.password) ||
        (role != "Administrator" && role != "Teacher") ||
        !parseUserNumber(teacherText, user.teacherId)) {
        return false;
    }
    if ((role == "Administrator" && user.teacherId != 0) ||
        (role == "Teacher" && user.teacherId <= 0)) {
        return false;
    }

    for (size_t i = 0; i < username.length(); i++) {
        user.username[i] = username[i];
    }
    user.username[username.length()] = '\0';
    for (size_t i = 0; i < password.length(); i++) {
        user.password[i] = password[i];
    }
    user.password[password.length()] = '\0';
    for (size_t i = 0; i < role.length(); i++) {
        user.role[i] = role[i];
    }
    user.role[role.length()] = '\0';
    return true;
}

bool openUserFile(ifstream &input) {
    input.open(USER_DATA_FILE);
    if (input.is_open()) {
        return true;
    }

    // NEW (plain-text account storage): create the account file on first use.
    ofstream createFile(USER_DATA_FILE, ios::app);
    if (!createFile) {
        cout << "Error: could not create " << USER_DATA_FILE << "." << endl;
        return false;
    }
    createFile.close();

    input.clear();
    input.open(USER_DATA_FILE);
    if (!input.is_open()) {
        cout << "Error: could not open " << USER_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool loadUsers(User users[], int &count) {
    ifstream input;
    if (!openUserFile(input)) {
        return false;
    }

    count = 0;
    string line;
    while (getline(input, line)) {
        User user;
        if (!parseUserRecord(line, user)) {
            cout << "Error: invalid account data in " << USER_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }
        if (count == MAX_USERS) {
            cout << "Error: " << USER_DATA_FILE << " contains more than "
                 << MAX_USERS << " accounts." << endl;
            return false;
        }
        if (userIdExists(users, count, user.id) ||
            usernameExists(users, count, user.username)) {
            cout << "Error: duplicate account ID or username in "
                 << USER_DATA_FILE << "." << endl;
            return false;
        }
        users[count] = user;
        count++;
    }
    if (input.bad()) {
        cout << "Error: could not read " << USER_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool saveUsers(const User users[], int count) {
    ofstream output(USER_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << USER_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << users[i].id << "|"
               << users[i].username << "|"
               << users[i].password << "|"
               << users[i].role << "|"
               << users[i].teacherId << '\n';
    }
    if (!output) {
        cout << "Error: could not finish writing "
             << USER_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool readAccountField(const char *prompt, char value[], int valueSize) {
    string input;
    while (true) {
        cout << prompt;
        if (!getline(cin, input)) {
            return false;
        }
        if (input.empty() || input.length() >= static_cast<size_t>(valueSize) ||
            input.find('|') != string::npos) {
            cout << "Enter 1 to " << (valueSize - 1)
                 << " characters; | is not allowed." << endl;
            continue;
        }
        for (size_t i = 0; i < input.length(); i++) {
            value[i] = input[i];
        }
        value[input.length()] = '\0';
        return true;
    }
}

int nextUserId(const User users[], int count) {
    int largestId = 0;
    for (int i = 0; i < count; i++) {
        if (users[i].id > largestId) {
            largestId = users[i].id;
        }
    }
    return largestId == INT_MAX ? 0 : largestId + 1;
}

bool readUniqueUsername(const User users[], int count, char username[]) {
    while (true) {
        if (!readAccountField("Enter username: ", username, 50)) {
            return false;
        }
        if (usernameExists(users, count, username)) {
            cout << "That username is already in use." << endl;
            continue;
        }
        return true;
    }
}

bool ensureFirstAdministrator() {
    User users[MAX_USERS];
    int count = 0;
    if (!loadUsers(users, count)) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        if (strcmp(users[i].role, "Administrator") == 0) {
            return true;
        }
    }

    if (count == MAX_USERS) {
        cout << "No account slot is available for the first Administrator." << endl;
        return false;
    }

    int id = nextUserId(users, count);
    if (id == 0) {
        cout << "No account ID is available for the first Administrator." << endl;
        return false;
    }

    cout << "No Administrator account exists. Create the first Administrator."
         << endl;
    User administrator;
    administrator.id = id;
    administrator.teacherId = 0;
    strcpy(administrator.role, "Administrator");
    if (!readUniqueUsername(users, count, administrator.username) ||
        !readAccountField("Enter password: ", administrator.password,
                          sizeof(administrator.password))) {
        return false;
    }

    users[count] = administrator;
    setChangeActor(administrator.username);
    if (!beginChange("Create first Administrator") ||
        !completeChange(saveUsers(users, count + 1))) {
        return false;
    }
    cout << "First Administrator account created." << endl;
    return true;
}

bool loginUser(User &user) {
    User users[MAX_USERS];
    int count = 0;
    if (!loadUsers(users, count)) {
        return false;
    }

    for (int attempt = 1; attempt <= 3; attempt++) {
        char username[50];
        char password[50];
        if (!readAccountField("Username: ", username, sizeof(username)) ||
            !readAccountField("Password: ", password, sizeof(password))) {
            return false;
        }

        int userIndex = -1;
        for (int i = 0; i < count; i++) {
            if (strcmp(users[i].username, username) == 0 &&
                strcmp(users[i].password, password) == 0) {
                userIndex = i;
                break;
            }
        }

        if (userIndex != -1) {
            if (strcmp(users[userIndex].role, "Teacher") == 0) {
                bool exists;
                if (!teacherIdExists(users[userIndex].teacherId, exists)) {
                    return false;
                }
                if (!exists) {
                    cout << "This account is not linked to an existing teacher."
                         << endl;
                    continue;
                }
            }
            user = users[userIndex];
            setChangeActor(user.username);
            cout << "Login successful." << endl;
            return true;
        }

        cout << "Incorrect username or password." << endl;
    }

    cout << "3 login attempts failed. Returning to the start screen." << endl;
    return false;
}

bool createTeacherAccount() {
    User users[MAX_USERS];
    int count = 0;
    if (!loadUsers(users, count)) {
        return true;
    }
    if (count == MAX_USERS) {
        cout << "Account list is full (" << MAX_USERS << " accounts)." << endl;
        return true;
    }

    int id = nextUserId(users, count);
    if (id == 0) {
        cout << "No account ID is available." << endl;
        return true;
    }

    User teacherUser;
    teacherUser.id = id;
    strcpy(teacherUser.role, "Teacher");
    if (!getIntegerInput("Enter the existing teacher ID: ", 1, INT_MAX,
                         teacherUser.teacherId)) {
        return false;
    }

    bool exists;
    if (!teacherIdExists(teacherUser.teacherId, exists)) {
        return true;
    }
    if (!exists) {
        cout << "That teacher ID does not exist." << endl;
        return true;
    }

    if (!readUniqueUsername(users, count, teacherUser.username) ||
        !readAccountField("Enter password: ", teacherUser.password,
                          sizeof(teacherUser.password))) {
        return false;
    }

    users[count] = teacherUser;
    if (saveUsers(users, count + 1)) {
        cout << "Teacher account created." << endl;
    }
    return true;
}

bool deleteTeacherAccounts(int teacherId) {
    User users[MAX_USERS];
    int count = 0;
    if (!loadUsers(users, count)) {
        return false;
    }

    int originalCount = count;
    int writeIndex = 0;
    for (int i = 0; i < count; i++) {
        if (strcmp(users[i].role, "Teacher") == 0 &&
            users[i].teacherId == teacherId) {
            continue;
        }
        users[writeIndex] = users[i];
        writeIndex++;
    }

    if (writeIndex == originalCount) {
        return true;
    }
    if (!saveUsers(users, writeIndex)) {
        return false;
    }
    cout << "Teacher account deleted." << endl;
    return true;
}

bool updateTeacherAccountLinks(int oldTeacherId, int newTeacherId) {
    User users[MAX_USERS];
    int count = 0;
    if (!loadUsers(users, count)) {
        return false;
    }

    bool updated = false;
    for (int i = 0; i < count; i++) {
        if (strcmp(users[i].role, "Teacher") == 0 &&
            users[i].teacherId == oldTeacherId) {
            users[i].teacherId = newTeacherId;
            updated = true;
        }
    }
    if (!updated) {
        return true;
    }
    if (!saveUsers(users, count)) {
        return false;
    }
    cout << "Teacher account link updated." << endl;
    return true;
}

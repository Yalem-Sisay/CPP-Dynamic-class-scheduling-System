#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include "change_log.h"

using namespace std;

const int MAX_CHANGE_RECORDS = 10000;
const char CHANGE_LOG_FILE[] = "data/change_log.txt";
const char CHANGE_LOG_BACKUP_FILE[] = "data/change_log_backup.tmp";
const char PENDING_SNAPSHOT_FILE[] = "data/undo_pending.bin";
const char CURRENT_SNAPSHOT_FILE[] = "data/undo_current.bin";
const char ROLLBACK_SNAPSHOT_FILE[] = "data/undo_rollback.bin";
const char *DATA_FILES[] = {
    "data/teachers.txt",
    "data/rooms.txt",
    "data/groups.txt",
    "data/classes.txt",
    "data/holidays.txt",
    "data/users.txt",
    "data/class_status.txt"
};
const int DATA_FILE_COUNT = sizeof(DATA_FILES) / sizeof(DATA_FILES[0]);

char currentActor[50] = "";
char pendingAction[100] = "";
bool changeInProgress = false;

// NEW (change-log snapshots): each undo record stores all scheduling data files
// so linked edits and deletions can be restored as one operation.
bool copyFile(const char *sourcePath, const char *destinationPath) {
    ifstream input(sourcePath, ios::binary);
    if (!input.is_open()) {
        cout << "Error: could not open " << sourcePath << "." << endl;
        return false;
    }

    ofstream output(destinationPath, ios::binary | ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << destinationPath << "." << endl;
        return false;
    }

    char buffer[4096];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        output.write(buffer, input.gcount());
    }
    output.flush();
    if (input.bad() || !output) {
        cout << "Error: could not copy " << sourcePath << "." << endl;
        return false;
    }
    return true;
}

bool writeSnapshot(const char *snapshotPath) {
    ofstream snapshot(snapshotPath, ios::binary | ios::trunc);
    if (!snapshot.is_open()) {
        cout << "Error: could not write " << snapshotPath << "." << endl;
        return false;
    }

    snapshot << "DYNAMIC_TIMETABLE_UNDO_V1\n";
    char buffer[4096];
    for (int i = 0; i < DATA_FILE_COUNT; i++) {
        ifstream input(DATA_FILES[i], ios::binary);
        bool exists = input.is_open();
        streamoff length = 0;

        if (exists) {
            input.seekg(0, ios::end);
            streampos endPosition = input.tellg();
            if (endPosition < 0) {
                cout << "Error: could not read " << DATA_FILES[i] << "." << endl;
                return false;
            }
            length = static_cast<streamoff>(endPosition);
            input.seekg(0, ios::beg);
            if (!input) {
                cout << "Error: could not read " << DATA_FILES[i] << "." << endl;
                return false;
            }
        }

        snapshot << DATA_FILES[i] << "|" << (exists ? 1 : 0) << "|"
                 << static_cast<long long>(length) << '\n';
        if (exists) {
            streamoff remaining = length;
            while (remaining > 0) {
                streamsize chunkSize =
                    remaining < static_cast<streamoff>(sizeof(buffer))
                        ? static_cast<streamsize>(remaining)
                        : static_cast<streamsize>(sizeof(buffer));
                input.read(buffer, chunkSize);
                if (input.gcount() != chunkSize) {
                    cout << "Error: could not read " << DATA_FILES[i] << "."
                         << endl;
                    return false;
                }
                snapshot.write(buffer, chunkSize);
                if (!snapshot) {
                    cout << "Error: could not finish writing " << snapshotPath
                         << "." << endl;
                    return false;
                }
                remaining -= chunkSize;
            }
        }
        snapshot.put('\n');
        if (!snapshot) {
            cout << "Error: could not finish writing " << snapshotPath << "."
                 << endl;
            return false;
        }
    }

    snapshot.flush();
    if (!snapshot) {
        cout << "Error: could not finish writing " << snapshotPath << "." << endl;
        return false;
    }
    return true;
}

bool parseSnapshotHeader(const string &line, int fileIndex, bool &exists,
                         streamoff &length) {
    size_t firstSeparator = line.find('|');
    size_t secondSeparator = line.find('|', firstSeparator + 1);
    if (firstSeparator == string::npos || secondSeparator == string::npos ||
        line.find('|', secondSeparator + 1) != string::npos ||
        line.substr(0, firstSeparator) != DATA_FILES[fileIndex]) {
        return false;
    }

    string existsText = line.substr(firstSeparator + 1,
                                    secondSeparator - firstSeparator - 1);
    string lengthText = line.substr(secondSeparator + 1);
    if ((existsText != "0" && existsText != "1") || lengthText.empty()) {
        return false;
    }

    char *end = 0;
    long long parsedLength = strtoll(lengthText.c_str(), &end, 10);
    if (*end != '\0' || parsedLength < 0 ||
        (existsText == "0" && parsedLength != 0)) {
        return false;
    }

    exists = existsText == "1";
    length = static_cast<streamoff>(parsedLength);
    return true;
}

bool snapshotsMatchCurrent(const char *snapshotPath, bool &match) {
    ifstream snapshot(snapshotPath, ios::binary);
    string line;
    if (!snapshot.is_open() || !getline(snapshot, line) ||
        line != "DYNAMIC_TIMETABLE_UNDO_V1") {
        cout << "Error: invalid change snapshot " << snapshotPath << "." << endl;
        return false;
    }

    match = true;
    char savedByte;
    for (int i = 0; i < DATA_FILE_COUNT; i++) {
        bool savedExists;
        streamoff savedLength;
        if (!getline(snapshot, line) ||
            !parseSnapshotHeader(line, i, savedExists, savedLength)) {
            cout << "Error: invalid change snapshot " << snapshotPath << "."
                 << endl;
            return false;
        }

        ifstream current(DATA_FILES[i], ios::binary);
        bool currentExists = current.is_open();
        if (savedExists != currentExists) {
            match = false;
        }
        if (savedExists) {
            current.seekg(0, ios::end);
            streampos endPosition = current.tellg();
            if (endPosition < 0) {
                cout << "Error: could not read " << DATA_FILES[i] << "." << endl;
                return false;
            }
            streamoff currentLength = static_cast<streamoff>(endPosition);
            current.seekg(0, ios::beg);
            if (!current) {
                cout << "Error: could not read " << DATA_FILES[i] << "." << endl;
                return false;
            }
            if (currentLength != savedLength) {
                match = false;
            }

            for (streamoff byteIndex = 0; byteIndex < savedLength; byteIndex++) {
                if (!snapshot.get(savedByte)) {
                    cout << "Error: incomplete change snapshot "
                         << snapshotPath << "." << endl;
                    return false;
                }
                char currentByte = 0;
                if (byteIndex < currentLength && !current.get(currentByte)) {
                    cout << "Error: could not read " << DATA_FILES[i] << "."
                         << endl;
                    return false;
                }
                if (byteIndex < currentLength && savedByte != currentByte) {
                    match = false;
                }
            }
        }

        char separator;
        if (!snapshot.get(separator) || separator != '\n') {
            cout << "Error: invalid change snapshot " << snapshotPath << "."
                 << endl;
            return false;
        }
    }
    return true;
}

bool restoreSnapshot(const char *snapshotPath) {
    ifstream snapshot(snapshotPath, ios::binary);
    string line;
    if (!snapshot.is_open() || !getline(snapshot, line) ||
        line != "DYNAMIC_TIMETABLE_UNDO_V1") {
        cout << "Error: invalid change snapshot " << snapshotPath << "." << endl;
        return false;
    }

    char buffer[4096];
    for (int i = 0; i < DATA_FILE_COUNT; i++) {
        bool exists;
        streamoff remaining;
        if (!getline(snapshot, line) ||
            !parseSnapshotHeader(line, i, exists, remaining)) {
            cout << "Error: invalid change snapshot " << snapshotPath << "."
                 << endl;
            return false;
        }

        if (exists) {
            ofstream output(DATA_FILES[i], ios::binary | ios::trunc);
            if (!output.is_open()) {
                cout << "Error: could not restore " << DATA_FILES[i] << "."
                     << endl;
                return false;
            }
            while (remaining > 0) {
                streamsize chunkSize =
                    remaining < static_cast<streamoff>(sizeof(buffer))
                                           ? static_cast<streamsize>(remaining)
                                           : static_cast<streamsize>(sizeof(buffer));
                snapshot.read(buffer, chunkSize);
                if (snapshot.gcount() != chunkSize) {
                    cout << "Error: incomplete change snapshot "
                         << snapshotPath << "." << endl;
                    return false;
                }
                output.write(buffer, chunkSize);
                if (!output) {
                    cout << "Error: could not restore " << DATA_FILES[i] << "."
                         << endl;
                    return false;
                }
                remaining -= chunkSize;
            }
            output.flush();
            if (!output) {
                cout << "Error: could not finish restoring "
                     << DATA_FILES[i] << "." << endl;
                return false;
            }
        } else {
            ifstream current(DATA_FILES[i], ios::binary);
            if (current.is_open() && remove(DATA_FILES[i]) != 0) {
                cout << "Error: could not remove " << DATA_FILES[i] << "."
                     << endl;
                return false;
            }
        }

        char separator;
        if (!snapshot.get(separator) || separator != '\n') {
            cout << "Error: invalid change snapshot " << snapshotPath << "."
                 << endl;
            return false;
        }
    }
    return true;
}

bool loadLogState(bool activeChanges[], int &highestSequence) {
    ifstream input(CHANGE_LOG_FILE);
    if (!input.is_open()) {
        ofstream createFile(CHANGE_LOG_FILE, ios::app);
        if (!createFile) {
            cout << "Error: could not create " << CHANGE_LOG_FILE << "." << endl;
            return false;
        }
        createFile.close();
        input.open(CHANGE_LOG_FILE);
        if (!input.is_open()) {
            cout << "Error: could not open " << CHANGE_LOG_FILE << "." << endl;
            return false;
        }
    }

    highestSequence = 0;
    string line;
    while (getline(input, line)) {
        bool isChange = line.compare(0, 7, "CHANGE|") == 0;
        bool isUndo = line.compare(0, 5, "UNDO|") == 0;
        if (!isChange && !isUndo) {
            cout << "Error: invalid record in " << CHANGE_LOG_FILE << "." << endl;
            return false;
        }

        size_t sequenceStart = isChange ? 7 : 5;
        size_t separator = line.find('|', sequenceStart);
        if (separator == string::npos || separator == sequenceStart) {
            cout << "Error: invalid record in " << CHANGE_LOG_FILE << "." << endl;
            return false;
        }
        string sequenceText = line.substr(sequenceStart,
                                          separator - sequenceStart);
        char *end = 0;
        long parsedSequence = strtol(sequenceText.c_str(), &end, 10);
        if (*end != '\0' || parsedSequence < 1 ||
            parsedSequence > MAX_CHANGE_RECORDS) {
            cout << "Error: invalid record in " << CHANGE_LOG_FILE << "." << endl;
            return false;
        }

        int sequence = static_cast<int>(parsedSequence);
        if (isChange) {
            if (sequence != highestSequence + 1 ||
                line.find('|', separator + 1) == string::npos) {
                cout << "Error: invalid record in " << CHANGE_LOG_FILE << "."
                     << endl;
                return false;
            }
            highestSequence = sequence;
            activeChanges[sequence] = true;
        } else {
            if (sequence > highestSequence || !activeChanges[sequence] ||
                separator + 1 == line.length()) {
                cout << "Error: invalid undo record in " << CHANGE_LOG_FILE
                     << "." << endl;
                return false;
            }
            activeChanges[sequence] = false;
        }
    }

    if (input.bad()) {
        cout << "Error: could not read " << CHANGE_LOG_FILE << "." << endl;
        return false;
    }
    return true;
}

bool appendLogLine(const string &line) {
    if (!copyFile(CHANGE_LOG_FILE, CHANGE_LOG_BACKUP_FILE)) {
        return false;
    }

    ofstream output(CHANGE_LOG_FILE, ios::app);
    if (!output.is_open()) {
        cout << "Error: could not write " << CHANGE_LOG_FILE << "." << endl;
        copyFile(CHANGE_LOG_BACKUP_FILE, CHANGE_LOG_FILE);
        remove(CHANGE_LOG_BACKUP_FILE);
        return false;
    }
    output << line << '\n';
    output.flush();
    if (!output) {
        output.close();
        cout << "Error: could not finish writing " << CHANGE_LOG_FILE << "."
             << endl;
        if (!copyFile(CHANGE_LOG_BACKUP_FILE, CHANGE_LOG_FILE)) {
            cout << "Error: the previous change log could not be restored."
                 << endl;
        }
        remove(CHANGE_LOG_BACKUP_FILE);
        return false;
    }

    if (remove(CHANGE_LOG_BACKUP_FILE) != 0) {
        cout << "Warning: could not remove " << CHANGE_LOG_BACKUP_FILE << "."
             << endl;
    }
    return true;
}

bool appendChangeRecord(int sequence) {
    char line[200];
    snprintf(line, sizeof(line), "CHANGE|%d|%s|%s", sequence, currentActor,
             pendingAction);
    return appendLogLine(line);
}

bool appendUndoRecord(int sequence) {
    char line[100];
    snprintf(line, sizeof(line), "UNDO|%d|%s", sequence, currentActor);
    return appendLogLine(line);
}

void removePendingSnapshot() {
    remove(PENDING_SNAPSHOT_FILE);
    changeInProgress = false;
}

bool rollbackPendingChange() {
    bool restored = restoreSnapshot(PENDING_SNAPSHOT_FILE);
    removePendingSnapshot();
    if (!restored) {
        cout << "Error: the previous data could not be fully restored." << endl;
    }
    return restored;
}

void setChangeActor(const char *username) {
    if (username == 0 || username[0] == '\0' ||
        strlen(username) >= sizeof(currentActor)) {
        currentActor[0] = '\0';
        cout << "Error: invalid change-log username." << endl;
        return;
    }
    strcpy(currentActor, username);
}

bool beginChange(const char *action) {
    if (changeInProgress) {
        cout << "Error: another change is already in progress." << endl;
        return false;
    }
    if (currentActor[0] == '\0' || action == 0 || action[0] == '\0' ||
        strlen(action) >= sizeof(pendingAction)) {
        cout << "Error: could not identify this change." << endl;
        return false;
    }
    if (!writeSnapshot(PENDING_SNAPSHOT_FILE)) {
        return false;
    }

    strcpy(pendingAction, action);
    changeInProgress = true;
    return true;
}

bool completeChange(bool operationSucceeded) {
    if (!changeInProgress) {
        cout << "Error: there is no change to complete." << endl;
        return false;
    }

    if (!operationSucceeded) {
        rollbackPendingChange();
        return false;
    }

    bool unchanged;
    if (!snapshotsMatchCurrent(PENDING_SNAPSHOT_FILE, unchanged)) {
        rollbackPendingChange();
        return false;
    }
    if (unchanged) {
        removePendingSnapshot();
        return true;
    }

    bool activeChanges[MAX_CHANGE_RECORDS + 1] = {};
    int highestSequence = 0;
    if (!loadLogState(activeChanges, highestSequence)) {
        rollbackPendingChange();
        return false;
    }
    if (highestSequence == MAX_CHANGE_RECORDS) {
        cout << "Error: the change log is full." << endl;
        rollbackPendingChange();
        return false;
    }

    int nextSequence = highestSequence + 1;
    char backupPath[64];
    snprintf(backupPath, sizeof(backupPath), "data/undo_%d.bin", nextSequence);

    if (!copyFile(PENDING_SNAPSHOT_FILE, backupPath) ||
        !appendChangeRecord(nextSequence)) {
        remove(backupPath);
        rollbackPendingChange();
        return false;
    }

    removePendingSnapshot();
    cout << "Change saved in " << CHANGE_LOG_FILE << "." << endl;
    return true;
}

bool undoLastChange() {
    bool activeChanges[MAX_CHANGE_RECORDS + 1] = {};
    int highestSequence = 0;
    if (!loadLogState(activeChanges, highestSequence)) {
        return false;
    }

    int sequence = highestSequence;
    while (sequence > 0 && !activeChanges[sequence]) {
        sequence--;
    }
    if (sequence == 0) {
        cout << "There is no change available to undo." << endl;
        return true;
    }

    char backupPath[64];
    snprintf(backupPath, sizeof(backupPath), "data/undo_%d.bin", sequence);
    if (!writeSnapshot(ROLLBACK_SNAPSHOT_FILE)) {
        return false;
    }
    if (!restoreSnapshot(backupPath)) {
        bool rollbackSucceeded = restoreSnapshot(ROLLBACK_SNAPSHOT_FILE);
        remove(ROLLBACK_SNAPSHOT_FILE);
        if (!rollbackSucceeded) {
            cout << "Error: the current data could not be restored after undo failed."
                 << endl;
        }
        return false;
    }
    if (!appendUndoRecord(sequence)) {
        bool rollbackSucceeded = restoreSnapshot(ROLLBACK_SNAPSHOT_FILE);
        remove(ROLLBACK_SNAPSHOT_FILE);
        if (!rollbackSucceeded) {
            cout << "Error: the current data could not be restored after undo failed."
                 << endl;
        }
        return false;
    }

    remove(ROLLBACK_SNAPSHOT_FILE);
    cout << "Change #" << sequence << " undone." << endl;
    return true;
}

void viewChangeLog() {
    ifstream input(CHANGE_LOG_FILE);
    if (!input.is_open()) {
        cout << "No changes have been recorded." << endl;
        return;
    }

    string line;
    bool hasRecords = false;
    cout << "\nChange Log" << endl;
    while (getline(input, line)) {
        hasRecords = true;
        size_t firstSeparator = line.find('|');
        size_t secondSeparator = line.find('|', firstSeparator + 1);
        if (firstSeparator == string::npos || secondSeparator == string::npos) {
            cout << "Error: invalid record in " << CHANGE_LOG_FILE << "." << endl;
            return;
        }

        if (line.compare(0, 7, "CHANGE|") == 0) {
            size_t thirdSeparator = line.find('|', secondSeparator + 1);
            if (thirdSeparator == string::npos) {
                cout << "Error: invalid record in " << CHANGE_LOG_FILE << "."
                     << endl;
                return;
            }
            cout << "Change #" << line.substr(7, secondSeparator - 7)
                 << " by " << line.substr(secondSeparator + 1,
                                           thirdSeparator - secondSeparator - 1)
                 << ": " << line.substr(thirdSeparator + 1) << endl;
        } else if (line.compare(0, 5, "UNDO|") == 0) {
            cout << "Undo of change #" << line.substr(5, secondSeparator - 5)
                 << " by " << line.substr(secondSeparator + 1) << endl;
        } else {
            cout << "Error: invalid record in " << CHANGE_LOG_FILE << "." << endl;
            return;
        }
    }
    if (input.bad()) {
        cout << "Error: could not read " << CHANGE_LOG_FILE << "." << endl;
    } else if (!hasRecords) {
        cout << "No changes have been recorded." << endl;
    }
}

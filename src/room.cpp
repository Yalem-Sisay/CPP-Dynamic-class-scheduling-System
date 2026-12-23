#include <climits>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "change_log.h"
#include "models.h"
#include "room.h"
#include "session.h"
#include "utils.h"
#include "users.h"

using namespace std;

const char ROOM_DATA_FILE[] = "data/rooms.txt";

// NEW (string parsing): string streams validate complete numeric fields in the room file.
bool parseStoredNumber(const string &line, int &number) {
    istringstream input(line);
    char extraCharacter;

    return (input >> number) && !(input >> extraCharacter);
}

int findRoomById(const Room rooms[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (rooms[i].id == id) {
            return i;
        }
    }

    return -1;
}

bool loadRooms(Room rooms[], int &count) {
    ifstream input(ROOM_DATA_FILE);

    if (!input.is_open()) {
        ofstream createFile(ROOM_DATA_FILE, ios::app);
        if (!createFile) {
            cout << "Error: could not create " << ROOM_DATA_FILE << "." << endl;
            return false;
        }
        createFile.close();
        input.open(ROOM_DATA_FILE);
        if (!input.is_open()) {
            cout << "Error: could not open " << ROOM_DATA_FILE << "." << endl;
            return false;
        }
    }

    count = 0;
    string idLine;

    while (getline(input, idLine)) {
        Room room;
        string nameLine;
        string capacityLine;

        if (!parseStoredNumber(idLine, room.id) || room.id <= 0 ||
            !getline(input, nameLine) || nameLine.empty() ||
            nameLine.length() >= sizeof(room.name) ||
            !getline(input, capacityLine) ||
            !parseStoredNumber(capacityLine, room.capacity) ||
            room.capacity <= 0) {
            cout << "Error: invalid room data in " << ROOM_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }

        if (count == MAX_ROOMS) {
            cout << "Error: " << ROOM_DATA_FILE << " contains more than "
                 << MAX_ROOMS << " rooms." << endl;
            return false;
        }

        if (findRoomById(rooms, count, room.id) != -1) {
            cout << "Error: duplicate room ID " << room.id
                 << " in " << ROOM_DATA_FILE << "." << endl;
            return false;
        }

        for (size_t i = 0; i < nameLine.length(); i++) {
            room.name[i] = nameLine[i];
        }
        room.name[nameLine.length()] = '\0';
        rooms[count] = room;
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << ROOM_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool roomIdExists(int id, bool &exists) {
    Room rooms[MAX_ROOMS];
    int count = 0;
    if (!loadRooms(rooms, count)) {
        return false;
    }

    exists = findRoomById(rooms, count, id) != -1;
    return true;
}

bool getRoomCapacity(int id, int &capacity, bool &exists) {
    Room rooms[MAX_ROOMS];
    int count = 0;
    if (!loadRooms(rooms, count)) {
        return false;
    }

    int roomIndex = findRoomById(rooms, count, id);
    exists = roomIndex != -1;
    if (exists) {
        capacity = rooms[roomIndex].capacity;
    }
    return true;
}

bool getRoomList(Room rooms[], int &count) {
    return loadRooms(rooms, count);
}

bool saveRooms(const Room rooms[], int count) {
    ofstream output(ROOM_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << ROOM_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << rooms[i].id << '\n'
               << rooms[i].name << '\n'
               << rooms[i].capacity << '\n';
    }

    if (!output) {
        cout << "Error: could not finish writing " << ROOM_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool readRoomName(char name[], int nameSize) {
    string input;

    while (true) {
        cout << "Enter room name: ";
        if (!getline(cin, input)) {
            return false;
        }

        if (input.empty() || input.length() >= static_cast<size_t>(nameSize)) {
            cout << "Room name must contain 1 to " << (nameSize - 1)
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

bool addRoom(Room rooms[], int &count) {
    if (count == MAX_ROOMS) {
        cout << "Room list is full (" << MAX_ROOMS << " rooms)." << endl;
        return true;
    }

    Room room;
    if (!getIntegerInput("Enter room ID: ", 1, INT_MAX, room.id)) {
        return false;
    }

    if (findRoomById(rooms, count, room.id) != -1) {
        cout << "A room with that ID already exists." << endl;
        return true;
    }

    if (!readRoomName(room.name, sizeof(room.name)) ||
        !getIntegerInput("Enter room capacity: ", 1, INT_MAX, room.capacity)) {
        return false;
    }

    rooms[count] = room;
    if (saveRooms(rooms, count + 1)) {
        count++;
        cout << "Room added." << endl;
    }

    return true;
}

void viewRooms(const Room rooms[], int count) {
    if (count == 0) {
        cout << "No rooms have been added." << endl;
        return;
    }

    cout << "\nRooms" << endl;
    for (int i = 0; i < count; i++) {
        cout << "ID: " << rooms[i].id
             << " | Name: " << rooms[i].name
             << " | Capacity: " << rooms[i].capacity << endl;
    }
}

bool editRoom(Room rooms[], int count) {
    int id;
    if (!getIntegerInput("Enter the ID of the room to edit: ", 1, INT_MAX, id)) {
        return false;
    }

    int roomIndex = findRoomById(rooms, count, id);
    if (roomIndex == -1) {
        cout << "Room not found." << endl;
        return true;
    }

    Room updatedRoom = rooms[roomIndex];
    int updatedId;

    while (true) {
        if (!getIntegerInput("Enter the new room ID: ", 1, INT_MAX, updatedId)) {
            return false;
        }

        int duplicateIndex = findRoomById(rooms, count, updatedId);
        if (duplicateIndex != -1 && duplicateIndex != roomIndex) {
            cout << "A room with that ID already exists." << endl;
            continue;
        }
        if (updatedId != id) {
            bool usedInClass;
            if (!isRoomUsedInClass(id, usedInClass)) {
                return false;
            }
            if (usedInClass) {
                cout << "Cannot change this room ID because a class uses it." << endl;
                continue;
            }
        }
        break;
    }

    updatedRoom.id = updatedId;
    if (!readRoomName(updatedRoom.name, sizeof(updatedRoom.name)) ||
        !getIntegerInput("Enter the new room capacity: ", 1, INT_MAX,
                         updatedRoom.capacity)) {
        return false;
    }

    Room originalRoom = rooms[roomIndex];
    rooms[roomIndex] = updatedRoom;
    if (saveRooms(rooms, count)) {
        cout << "Room updated." << endl;
    } else {
        rooms[roomIndex] = originalRoom;
    }

    return true;
}

bool deleteRoom(Room rooms[], int &count) {
    int id;
    if (!getIntegerInput("Enter the ID of the room to delete: ", 1, INT_MAX, id)) {
        return false;
    }

    int roomIndex = findRoomById(rooms, count, id);
    if (roomIndex == -1) {
        cout << "Room not found." << endl;
        return true;
    }

    bool usedInClass;
    if (!isRoomUsedInClass(id, usedInClass)) {
        return true;
    }
    if (usedInClass) {
        cout << "Cannot delete this room because a class uses it." << endl;
        return true;
    }

    Room deletedRoom = rooms[roomIndex];
    for (int i = roomIndex; i < count - 1; i++) {
        rooms[i] = rooms[i + 1];
    }

    if (saveRooms(rooms, count - 1)) {
        count--;
        cout << "Room deleted." << endl;
    } else {
        for (int i = count - 1; i > roomIndex; i--) {
            rooms[i] = rooms[i - 1];
        }
        rooms[roomIndex] = deletedRoom;
    }

    return true;
}

bool manageRooms() {
    Room rooms[MAX_ROOMS];
    int count = 0;

    // NEW (text-file storage): loading and saving keeps rooms available between runs.
    if (!loadRooms(rooms, count)) {
        return true;
    }

    int choice;
    while (true) {
        cout << "\nRoom Management" << endl;
        cout << "1. Add room" << endl;
        cout << "2. View rooms" << endl;
        cout << "3. Edit room" << endl;
        cout << "4. Delete room" << endl;
        cout << "5. Back" << endl;
        cout << "6. Logout" << endl;

        if (!getMenuChoice(1, 6, choice)) {
            return false;
        }

        if (choice == 1) {
            if (!beginChange("Add room") ||
                !completeChange(addRoom(rooms, count))) {
                return false;
            }
        } else if (choice == 2) {
            viewRooms(rooms, count);
        } else if (choice == 3) {
            if (!beginChange("Edit room") ||
                !completeChange(editRoom(rooms, count))) {
                return false;
            }
        } else if (choice == 4) {
            if (!beginChange("Delete room") ||
                !completeChange(deleteRoom(rooms, count))) {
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

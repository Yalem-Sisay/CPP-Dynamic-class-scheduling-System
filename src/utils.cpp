#include <iostream>
#include <sstream>
#include <string>

#include "utils.h"

using namespace std;

// NEW (line-based input validation): checks the complete input line, not just its first number.
bool getIntegerInput(const char *prompt, int minimum, int maximum, int &value) {
    string input;

    while (true) {
        cout << prompt;

        if (!getline(cin, input)) {
            return false;
        }

        istringstream inputStream(input);
        char extraCharacter;

        if (!(inputStream >> value) || (inputStream >> extraCharacter) ||
            value < minimum || value > maximum) {
            cout << "Please enter a whole number from " << minimum
                 << " to " << maximum << "." << endl;
            continue;
        }

        return true;
    }
}

bool getMenuChoice(int minimum, int maximum, int &choice) {
    return getIntegerInput("Enter choice: ", minimum, maximum, choice);
}

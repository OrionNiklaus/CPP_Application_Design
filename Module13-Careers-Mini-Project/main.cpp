#include <iostream>
#include <string>
#include "ServoLibrary.h"
#include "Validation.h"
using namespace std;

const string DATA_FILE = "servos.txt";
const string ADMIN_PIN = "2040";  // demo only; a real app would not keep a PIN in source code
const int MAX_PIN_TRIES = 3;
const int MAX_MENU_CHOICE = 9;

// viewers can look things up; admins can also change the library
enum class Role { VIEWER, ADMIN };

string roleName(Role role) {
  return role == Role::ADMIN ? "Admin" : "Viewer";
}

// pick a role; admin needs the PIN, and falls back to viewer after too many wrong tries
Role login() {
  cout << endl << "--- Log in ---" << endl;
  cout << "1. Viewer (browse, search, torque check)" << endl;
  cout << "2. Admin  (also add, edit, remove, save)" << endl;
  int choice = readIntInRange("Select role (1-2): ", 1, 2);
  if (choice == 1) {
    cout << "Logged in as Viewer." << endl;
    return Role::VIEWER;
  }
  for (int tries = 1; tries <= MAX_PIN_TRIES; tries++) {
    string pin = trim(readLine("Admin PIN: "));
    if (pin == ADMIN_PIN) {
      cout << "Logged in as Admin." << endl;
      return Role::ADMIN;
    }
    cout << "  Wrong PIN (" << MAX_PIN_TRIES - tries << " tries left)." << endl;
  }
  cout << "Too many wrong tries. Logged in as Viewer." << endl;
  return Role::VIEWER;
}

void displayMenu(Role role, const ServoLibrary& library) {
  cout << endl << " --- Servo Picker [" << roleName(role) << "] --- " << endl;
  cout << "1. List all servos" << endl;
  cout << "2. Search by model name" << endl;
  cout << "3. Find servos by minimum torque" << endl;
  cout << "4. Torque checker: which servo can hold my load?" << endl;
  // admin items are always listed so viewers can see what exists, but they are locked
  string lock = role == Role::ADMIN ? "" : "  (admin)";
  cout << "5. Add a servo" << lock << endl;
  cout << "6. Edit a servo" << lock << endl;
  cout << "7. Remove a servo" << lock << endl;
  cout << "8. Save library" << lock << (library.hasUnsavedChanges() ? "  * unsaved changes" : "") << endl;
  cout << "9. Switch user" << endl;
  cout << "0. Exit" << endl;
}

// permission check used by every admin-only action
bool requireAdmin(Role role) {
  if (role != Role::ADMIN) {
    cout << "Permission denied: only an Admin can do this. Use option 9 to switch user." << endl;
    return false;
  }
  return true;
}

// --- viewer actions ---

void searchByName(const ServoLibrary& library) {
  string text = readSearchText("Model name or part of it (ex. mg, 996): ");
  vector<ServoModel> results = library.searchByName(text);
  cout << endl << results.size() << " match(es) for \"" << text << "\":" << endl;
  printServoTable(results);
}

void searchByTorque(const ServoLibrary& library) {
  double minTorque = readDoubleInRange("Minimum torque in kg-cm (0.1-100): ", MIN_TORQUE, MAX_TORQUE);
  vector<ServoModel> results = library.searchByTorque(minTorque);
  cout << endl << results.size() << " servo(s) with at least " << minTorque << " kg-cm, lightest first:" << endl;
  printServoTable(results);
}

void torqueChecker(const ServoLibrary& library) {
  cout << "Torque = load (kg) x lever arm (cm). For a robot leg, the arm is the" << endl
       << "horizontal distance from the joint to the foot." << endl;
  double load = readDoubleInRange("Load the servo must hold, in grams (1-50000): ", MIN_LOAD, MAX_LOAD);
  double arm = readDoubleInRange("Lever arm length, in cm (0.1-100): ", MIN_ARM, MAX_ARM);
  runTorqueCheck(library, load, arm);
}

// --- admin actions ---

// asks for every number of a servo; model name is passed in
ServoModel readServoValues(const string& model) {
  ServoModel s;
  s.model = model;
  s.torque = readDoubleInRange("Stall torque in kg-cm (0.1-100): ", MIN_TORQUE, MAX_TORQUE);
  s.speed = readDoubleInRange("Speed in seconds per 60 degrees (0.01-2): ", MIN_SPEED, MAX_SPEED);
  s.weight = readDoubleInRange("Weight in grams (1-1000): ", MIN_WEIGHT, MAX_WEIGHT);
  s.voltage = readDoubleInRange("Voltage the specs are rated at (3-24): ", MIN_VOLTAGE, MAX_VOLTAGE);
  return s;
}

void addServo(ServoLibrary& library) {
  string model = readModelName("New model name (one word, ex. DS3218): ");
  if (library.find(model) != nullptr) {
    cout << model << " is already in the library. Use option 6 to edit it." << endl;
    return;
  }
  ServoModel s = readServoValues(model);
  library.add(s);
  cout << "Added:" << endl;
  printServo(s);
}

void editServo(ServoLibrary& library) {
  string model = readModelName("Model to edit: ");
  const ServoModel * existing = library.find(model);
  if (existing == nullptr) {
    cout << model << " is not in the library. Try option 2 to search." << endl;
    return;
  }
  cout << "Current values:" << endl;
  printServo(*existing);
  ServoModel s = readServoValues(existing->model); // keep the stored spelling of the name
  library.update(s);
  cout << "Updated:" << endl;
  printServo(s);
}

void removeServo(ServoLibrary& library) {
  string model = readModelName("Model to remove: ");
  const ServoModel * existing = library.find(model);
  if (existing == nullptr) {
    cout << model << " is not in the library." << endl;
    return;
  }
  printServo(*existing);
  string name = existing->model;
  if (readYesNo("Remove " + name + "? (y/n): ")) {
    library.remove(name);
    cout << "Removed " << name << "." << endl;
  } else {
    cout << "Nothing removed." << endl;
  }
}

int main() {
  cout << "=== Servo Picker & Torque Checker ===" << endl;

  ServoLibrary library;
  if (!library.load(DATA_FILE)) {
    cout << "Could not load the servo library. Exiting." << endl;
    return 1;
  }

  try {
    Role role = login();
    int choice = -1;
    while (choice != 0) {
      displayMenu(role, library);
      choice = readIntInRange("Enter selection (0-" + to_string(MAX_MENU_CHOICE) + "): ", 0, MAX_MENU_CHOICE);
      cout << endl;

      switch (choice) {
        case 1:
          printServoTable(library.getAll());
          break;
        case 2:
          searchByName(library);
          break;
        case 3:
          searchByTorque(library);
          break;
        case 4:
          torqueChecker(library);
          break;
        case 5:
          if (requireAdmin(role)) addServo(library);
          break;
        case 6:
          if (requireAdmin(role)) editServo(library);
          break;
        case 7:
          if (requireAdmin(role)) removeServo(library);
          break;
        case 8:
          if (requireAdmin(role)) library.save(DATA_FILE);
          break;
        case 9:
          role = login();
          break;
        case 0:
          // don't silently lose an admin's edits
          if (library.hasUnsavedChanges() && role == Role::ADMIN
              && readYesNo("You have unsaved changes. Save before exiting? (y/n): ")) {
            library.save(DATA_FILE);
          }
          cout << "See you next time!" << endl;
          break;
      }
    }
  } catch (const InputClosed&) {
    // Ctrl+D or end of piped input: stop instead of looping forever
    cout << endl << "Input closed. Exiting without saving." << endl;
  }
  return 0;
}

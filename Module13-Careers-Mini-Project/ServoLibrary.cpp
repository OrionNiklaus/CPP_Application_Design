#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <algorithm>
#include "ServoLibrary.h"
#include "Validation.h"
using namespace std;

ServoLibrary::ServoLibrary() {
  changed = false;
}

void ServoLibrary::sortByName() {
  sort(servos.begin(), servos.end(), [](const ServoModel& a, const ServoModel& b) {
    return toLower(a.model) < toLower(b.model);
  });
}

// binary search on the name-sorted list
int ServoLibrary::indexOf(const string& model) const {
  string target = toLower(trim(model));
  int low = 0;
  int high = static_cast<int>(servos.size()) - 1;
  while (low <= high) {
    int mid = low + (high - low) / 2;
    string name = toLower(servos[mid].model);
    if (name == target) {
      return mid;
    } else if (name < target) {
      low = mid + 1;
    } else {
      high = mid - 1;
    }
  }
  return -1;
}

// --- file i/o ---

// check one field of a data line; prefixes the error with the field name
static bool readField(const string& text, const string& field, double min, double max, double& value, string& error) {
  if (!parseDouble(text, value, error) || !checkRange(value, min, max, error)) {
    error = field + ": " + error;
    return false;
  }
  return true;
}

// format: model torque speed weight voltage; lines starting with # are comments.
// bad lines are reported with their line number and skipped.
bool ServoLibrary::load(const string& filename) {
  ifstream file(filename);
  if (!file.is_open()) {
    cout << "Error - could not open " << filename << endl;
    return false;
  }

  servos.clear();
  string line;
  int lineNumber = 0;
  int skipped = 0;
  while (getline(file, line)) {
    lineNumber++;
    line = trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }

    istringstream in(line);
    vector<string> words;
    string word;
    while (in >> word) {
      words.push_back(word);
    }

    ServoModel servo;
    string error;
    bool ok = true;
    if (words.size() != 5) {
      error = "expected 5 values (model torque speed weight voltage), found " + to_string(words.size());
      ok = false;
    } else if (!checkModelName(words[0], error)) {
      ok = false;
    } else {
      servo.model = words[0];
      ok = readField(words[1], "torque", MIN_TORQUE, MAX_TORQUE, servo.torque, error)
        && readField(words[2], "speed", MIN_SPEED, MAX_SPEED, servo.speed, error)
        && readField(words[3], "weight", MIN_WEIGHT, MAX_WEIGHT, servo.weight, error)
        && readField(words[4], "voltage", MIN_VOLTAGE, MAX_VOLTAGE, servo.voltage, error);
    }
    if (ok) {
      // list isn't sorted yet while loading, so check duplicates with a simple scan
      for (const ServoModel& existing : servos) {
        if (toLower(existing.model) == toLower(servo.model)) {
          error = "duplicate model " + servo.model;
          ok = false;
          break;
        }
      }
    }

    if (ok) {
      servos.push_back(servo);
    } else {
      cout << "  Skipped " << filename << " line " << lineNumber << ": " << error << endl;
      skipped++;
    }
  }
  sortByName();
  changed = false;

  cout << "Loaded " << servos.size() << " servo models from " << filename;
  if (skipped > 0) {
    cout << " (" << skipped << " bad line(s) skipped)";
  }
  cout << endl;
  return true;
}

bool ServoLibrary::save(const string& filename) {
  ofstream file(filename);
  if (!file.is_open()) {
    cout << "Error - could not write " << filename << endl;
    return false;
  }
  file << "# model torque_kgcm speed_s_per_60deg weight_g voltage_v" << endl;
  file << "# typical datasheet values; check your servo's own datasheet before relying on them" << endl;
  for (const ServoModel& s : servos) {
    file << s.model << " " << s.torque << " " << s.speed << " " << s.weight << " " << s.voltage << endl;
  }
  changed = false;
  cout << "Saved " << servos.size() << " servo models to " << filename << "." << endl;
  return true;
}

bool ServoLibrary::hasUnsavedChanges() const {
  return changed;
}

// --- read access ---

int ServoLibrary::size() const {
  return static_cast<int>(servos.size());
}

const vector<ServoModel>& ServoLibrary::getAll() const {
  return servos;
}

const ServoModel * ServoLibrary::find(const string& model) const {
  int i = indexOf(model);
  return i == -1 ? nullptr : &servos[i];
}

vector<ServoModel> ServoLibrary::searchByName(const string& text) const {
  string target = toLower(trim(text));
  vector<ServoModel> results;
  for (const ServoModel& s : servos) {
    if (toLower(s.model).find(target) != string::npos) {
      results.push_back(s);
    }
  }
  return results;
}

vector<ServoModel> ServoLibrary::searchByTorque(double minTorque) const {
  vector<ServoModel> results;
  for (const ServoModel& s : servos) {
    if (s.torque >= minTorque) {
      results.push_back(s);
    }
  }
  // lightest first: on a walking robot every gram of servo is a gram the other servos carry
  sort(results.begin(), results.end(), [](const ServoModel& a, const ServoModel& b) {
    return a.weight < b.weight;
  });
  return results;
}

// --- changes ---

bool ServoLibrary::add(const ServoModel& servo) {
  if (indexOf(servo.model) != -1) {
    return false;
  }
  servos.push_back(servo);
  sortByName();
  changed = true;
  return true;
}

bool ServoLibrary::update(const ServoModel& servo) {
  int i = indexOf(servo.model);
  if (i == -1) {
    return false;
  }
  servos[i] = servo;
  changed = true;
  return true;
}

bool ServoLibrary::remove(const string& model) {
  int i = indexOf(model);
  if (i == -1) {
    return false;
  }
  servos.erase(servos.begin() + i);
  changed = true;
  return true;
}

// --- torque math ---

double requiredTorque(double loadGrams, double armCm) {
  return (loadGrams / 1000.0) * armCm;
}

double calculateLoadPercent(double required, double rated) {
  if (rated <= 0.0) return 0.0;
  return (required / rated) * 100.0;
}

// --- display ---

static void printTableHeader() {
  cout << left << setw(12) << "Model" << right
       << setw(10) << "Torque" << setw(10) << "Speed" << setw(9) << "Weight" << setw(9) << "Voltage" << endl;
  cout << left << setw(12) << "" << right
       << setw(10) << "(kg-cm)" << setw(10) << "(s/60)" << setw(9) << "(g)" << setw(9) << "(V)" << endl;
  cout << string(50, '-') << endl;
}

static void printTableRow(const ServoModel& s) {
  streamsize oldPrecision = cout.precision(); // put it back after, so later output isn't affected
  cout << left << setw(12) << s.model << right << fixed
       << setw(10) << setprecision(1) << s.torque
       << setw(10) << setprecision(2) << s.speed
       << setw(9) << setprecision(1) << s.weight
       << setw(9) << setprecision(1) << s.voltage << endl;
  cout.unsetf(ios::floatfield);
  cout.precision(oldPrecision);
}

void printServoTable(const vector<ServoModel>& list) {
  if (list.empty()) {
    cout << "No servos to show." << endl;
    return;
  }
  printTableHeader();
  for (const ServoModel& s : list) {
    printTableRow(s);
  }
}

void printServo(const ServoModel& s) {
  printServoTable({s});
}

void runTorqueCheck(const ServoLibrary& library, double loadGrams, double armCm) {
  double needed = requiredTorque(loadGrams, armCm);
  double withMargin = needed * SAFETY_FACTOR;

  cout << fixed << setprecision(2);
  cout << endl << "Load " << setprecision(0) << loadGrams << " g at " << setprecision(1) << armCm << " cm" << endl;
  cout << setprecision(2);
  cout << "  Torque needed to hold it:     " << needed << " kg-cm" << endl;
  cout << "  With " << setprecision(1) << SAFETY_FACTOR << "x safety margin:      "
       << setprecision(2) << withMargin << " kg-cm" << endl << endl;

  // strongest first so the list reads from best fit down to too weak
  vector<ServoModel> list = library.getAll();
  sort(list.begin(), list.end(), [](const ServoModel& a, const ServoModel& b) {
    return a.torque > b.torque;
  });

  cout << left << setw(12) << "Model" << right << setw(10) << "Torque" << setw(9) << "Weight"
       << setw(11) << "Load used" << "  Result" << endl;
  cout << string(56, '-') << endl;

  const ServoModel * best = nullptr;
  for (const ServoModel& s : list) {
    double percent = calculateLoadPercent(needed, s.torque);
    string result;
    if (s.torque >= withMargin) {
      result = "OK";
      if (best == nullptr || s.weight < best->weight) {
        best = &s;
      }
    } else if (s.torque >= needed) {
      result = "TIGHT (no margin)";
    } else {
      result = "TOO WEAK";
    }
    cout << left << setw(12) << s.model << right
         << setw(10) << setprecision(1) << s.torque
         << setw(9) << setprecision(1) << s.weight
         << setw(10) << setprecision(0) << percent << "%" << "  " << result << endl;
  }
  cout << endl;

  if (best != nullptr) {
    cout << "Recommended: " << best->model << " - the lightest servo that passes with margin ("
         << setprecision(0) << calculateLoadPercent(needed, best->torque) << "% of its rated torque)." << endl;
  } else {
    cout << "No servo in the library passes with margin. Shorten the lever arm, reduce the load," << endl
         << "or add a stronger servo (admin)." << endl;
  }
  cout.unsetf(ios::floatfield);
  cout << setprecision(6);
}

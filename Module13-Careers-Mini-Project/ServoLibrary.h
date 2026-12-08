#pragma once
#include <string>
#include <vector>

// allowed values, used by the menu prompts and the file loader
const double MIN_TORQUE = 0.1,   MAX_TORQUE = 100.0;   // kg-cm
const double MIN_SPEED = 0.01,   MAX_SPEED = 2.0;      // seconds per 60 degrees
const double MIN_WEIGHT = 1.0,   MAX_WEIGHT = 1000.0;  // grams
const double MIN_VOLTAGE = 3.0,  MAX_VOLTAGE = 24.0;   // volts
const double MIN_LOAD = 1.0,     MAX_LOAD = 50000.0;   // grams
const double MIN_ARM = 0.1,      MAX_ARM = 100.0;      // cm

// a servo should only need 1 / 1.5 = 67% of its rated torque to hold a load,
// leaving room for acceleration, friction, and spec sheets that run optimistic
const double SAFETY_FACTOR = 1.5;

// one servo model from a datasheet
struct ServoModel {
  std::string model;  // one word, ex. "MG996R"
  double torque;      // stall torque, kg-cm
  double speed;       // seconds per 60 degrees (smaller is faster)
  double weight;      // grams
  double voltage;     // voltage the specs were measured at
};

// owns the list of servos and the data file
class ServoLibrary {
private:
  std::vector<ServoModel> servos; // kept sorted by model name (case-insensitive) for binary search
  bool changed;                   // true if there are edits not saved to the file

  void sortByName();
  int indexOf(const std::string& model) const; // binary search; -1 if not found

public:
  ServoLibrary();

  // file i/o
  bool load(const std::string& filename);
  bool save(const std::string& filename);
  bool hasUnsavedChanges() const;

  // read access
  int size() const;
  const std::vector<ServoModel>& getAll() const;
  const ServoModel * find(const std::string& model) const;           // exact name, any case
  std::vector<ServoModel> searchByName(const std::string& text) const; // name contains text, any case
  std::vector<ServoModel> searchByTorque(double minTorque) const;     // strong enough, lightest first

  // changes (admin only; main checks the role before calling these)
  bool add(const ServoModel& servo);
  bool update(const ServoModel& servo); // replaces the servo with the same model name
  bool remove(const std::string& model);
};

// --- torque math ---

// torque needed to hold a load at the end of a lever arm: kg x cm = kg-cm
double requiredTorque(double loadGrams, double armCm);

// percent of a servo's rated torque the load uses (100% = at its limit)
double calculateLoadPercent(double required, double rated);

// --- display ---
void printServoTable(const std::vector<ServoModel>& list);
void printServo(const ServoModel& servo);

// rate every servo against a load and recommend the lightest one that passes
void runTorqueCheck(const ServoLibrary& library, double loadGrams, double armCm);

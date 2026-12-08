#include <iostream>
#include <sstream>
#include <cctype>
#include <cmath>
#include "Validation.h"
using namespace std;

const size_t MAX_MODEL_LENGTH = 20;
const size_t MAX_SEARCH_LENGTH = 20;

string trim(const string& text) {
  size_t start = text.find_first_not_of(" \t\r\n");
  if (start == string::npos) {
    return "";
  }
  size_t end = text.find_last_not_of(" \t\r\n");
  return text.substr(start, end - start + 1);
}

string toLower(const string& text) {
  string result = text;
  for (char& c : result) {
    c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  }
  return result;
}

// format a number without trailing zeros for error messages: 2.5 not 2.500000
static string numberText(double value) {
  ostringstream out;
  out << value;
  return out.str();
}

// the whole string must be a whole number: "12" ok; "12abc", "1.5", "" rejected
bool parseInt(const string& rawText, int& value, string& error) {
  string text = trim(rawText);
  if (text.empty()) {
    error = "A value is required.";
    return false;
  }
  try {
    size_t used = 0;
    int result = stoi(text, &used);
    if (used != text.size()) { // characters left over after the number
      error = "\"" + text + "\" is not a whole number.";
      return false;
    }
    value = result;
    return true;
  } catch (const invalid_argument&) {
    error = "\"" + text + "\" is not a whole number.";
  } catch (const out_of_range&) {
    error = "\"" + text + "\" is too large.";
  }
  return false;
}

// the whole string must be a number: "2.5" ok; "2.5kg", "abc", "nan", "" rejected
bool parseDouble(const string& rawText, double& value, string& error) {
  string text = trim(rawText);
  if (text.empty()) {
    error = "A value is required.";
    return false;
  }
  try {
    size_t used = 0;
    double result = stod(text, &used);
    if (used != text.size()) {
      error = "\"" + text + "\" is not a number (leave off units).";
      return false;
    }
    if (!isfinite(result)) {
      error = "\"" + text + "\" is not a usable number.";
      return false;
    }
    value = result;
    return true;
  } catch (const invalid_argument&) {
    error = "\"" + text + "\" is not a number.";
  } catch (const out_of_range&) {
    error = "\"" + text + "\" is too large.";
  }
  return false;
}

bool checkRange(double value, double min, double max, string& error) {
  if (value >= min && value <= max) {
    return true;
  }
  string allowed = "(allowed: " + numberText(min) + " to " + numberText(max) + ")";
  if (value < 0 && min >= 0) {
    error = "Value cannot be negative " + allowed + ".";
  } else {
    error = numberText(value) + " is out of range " + allowed + ".";
  }
  return false;
}

// model names are one word so the data file can be split on spaces: MG996R, HS-645MG
bool checkModelName(const string& rawName, string& error) {
  string name = trim(rawName);
  if (name.empty()) {
    error = "Model name cannot be empty.";
    return false;
  }
  if (name.size() > MAX_MODEL_LENGTH) {
    error = "Model name must be " + to_string(MAX_MODEL_LENGTH) + " characters or fewer.";
    return false;
  }
  bool hasAlnum = false;
  for (char c : name) {
    unsigned char uc = static_cast<unsigned char>(c);
    if (isalnum(uc)) {
      hasAlnum = true;
    } else if (c != '-' && c != '_' && c != '.') {
      error = "Model name can only use letters, digits, -, _, and . (no spaces).";
      return false;
    }
  }
  if (!hasAlnum) {
    error = "Model name must contain a letter or digit.";
    return false;
  }
  return true;
}

// read a full line; getline everywhere means no leftover input between prompts
string readLine(const string& prompt) {
  cout << prompt;
  string line;
  if (!getline(cin, line)) {
    throw InputClosed();
  }
  return line;
}

static void showError(const string& error) {
  cout << "  Invalid input: " << error << " Please try again." << endl;
}

int readIntInRange(const string& prompt, int min, int max) {
  while (true) {
    string line = readLine(prompt);
    int value;
    string error;
    if (parseInt(line, value, error) && checkRange(value, min, max, error)) {
      return value;
    }
    showError(error);
  }
}

double readDoubleInRange(const string& prompt, double min, double max) {
  while (true) {
    string line = readLine(prompt);
    double value;
    string error;
    if (parseDouble(line, value, error) && checkRange(value, min, max, error)) {
      return value;
    }
    showError(error);
  }
}

string readModelName(const string& prompt) {
  while (true) {
    string line = readLine(prompt);
    string error;
    if (checkModelName(line, error)) {
      return trim(line);
    }
    showError(error);
  }
}

// any non-empty text, short enough to be a search term
string readSearchText(const string& prompt) {
  while (true) {
    string text = trim(readLine(prompt));
    if (text.empty()) {
      showError("Search text cannot be empty.");
    } else if (text.size() > MAX_SEARCH_LENGTH) {
      showError("Search text must be " + to_string(MAX_SEARCH_LENGTH) + " characters or fewer.");
    } else {
      return text;
    }
  }
}

bool readYesNo(const string& prompt) {
  while (true) {
    string answer = toLower(trim(readLine(prompt)));
    if (answer == "y" || answer == "yes") {
      return true;
    }
    if (answer == "n" || answer == "no") {
      return false;
    }
    showError("Answer must be y or n.");
  }
}

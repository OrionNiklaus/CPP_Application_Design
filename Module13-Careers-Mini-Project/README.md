## Description:
---

* Module 13 Careers Mini-Project Assignment.
* Build a mini C++ application with data storage, functions, input validation, a search feature, and a clear user experience.
* The application is a **Servo Picker & Torque Checker**: a small library of hobby servos plus a calculator that answers "which servo can hold this load?". It is a new application, separate from the hexapod calibration tool, but built for the same kind of work: choosing actuators is one of the first decisions in any robotics or embedded project.

## The problem
---

Every joint on a robot needs a servo strong enough to hold its load, but stronger servos are heavier, and on a walking robot every extra gram is carried by the other servos. The torque a joint needs is:

```
torque (kg-cm) = load (kg) x lever arm (cm)
```

The app does that math, adds a safety margin, compares the result against a library of servos, and recommends the **lightest** servo that passes.

## Mini-project checklist
---

| # | Requirement | Where it is |
|---|---|---|
| 1 | Menu | `main.cpp` - `displayMenu()` and the `switch` loop; options 0-9 |
| 2 | Functions | `main.cpp` (one function per menu action), `ServoLibrary.cpp` (`requiredTorque`, `calculateLoadPercent`, `runTorqueCheck`, display helpers) |
| 3 | Data storage | `servos.txt` loaded at startup into a `std::vector<ServoModel>` inside the `ServoLibrary` class; option 8 saves it back |
| 4 | Input validation | `Validation.h` / `Validation.cpp` - whole-line number parsing (`15kg` and `abc` are rejected), range checks, model name rules, y/n answers; the file loader validates every line and reports bad ones by line number |
| 5 | Search | Option 2: model name contains text, any case (`mg` finds MG90S, MG996R, HS-645MG). Option 3: minimum torque, lightest first. `find()` uses **binary search** on the name-sorted list for exact lookups |
| 6 | User roles | `enum class Role { VIEWER, ADMIN }`. Viewers browse, search, and run the torque checker. Admin (PIN required, 3 tries) can also add, edit, remove, and save. Locked options are marked `(admin)` and `requireAdmin()` blocks them |
| 7 | Features | Torque checker with OK / TIGHT / TOO WEAK ratings and a recommendation; unsaved-changes reminder; clean exit on Ctrl+D |
| 8 | GitHub repository | This folder |

## How to run
---

```
cd Module13-Careers-Mini-Project
g++ -std=c++17 *.cpp -o servo_picker
./servo_picker
```

* Run it from this folder so it can find `servos.txt`.
* Log in as **Viewer** (1) or **Admin** (2). The demo admin PIN is `2040`. It is in the source code, so it is not real security; a real app would store a hashed password.

## Example: sizing a hexapod femur servo
---

A 1.5 kg hexapod standing on a tripod (3 feet down) puts about 500 g on each leg. If the foot is 8 cm out from the femur joint:

```
Load 500 g at 8.0 cm
  Torque needed to hold it:     4.00 kg-cm
  With 1.5x safety margin:      6.00 kg-cm

Model           Torque   Weight  Load used  Result
--------------------------------------------------------
DS3225            25.0     60.0        16%  OK
DS3218            21.5     60.0        19%  OK
LX-16A            17.0     52.0        24%  OK
MG996R            11.0     55.0        36%  OK
HS-645MG           9.6     55.0        42%  OK
MG90S              2.2     13.4       182%  TOO WEAK
SG90               1.8      9.0       222%  TOO WEAK

Recommended: LX-16A - the lightest servo that passes with margin (24% of its rated torque).
```

* **OK**: rated torque covers the load with the 1.5x safety margin.
* **TIGHT**: it can hold the load, but with no margin for acceleration or friction.
* **TOO WEAK**: the load is more than the servo's rated torque.

The servo specs in `servos.txt` are typical datasheet values. Check your own servo's datasheet before relying on them.

## Files
---

* `main.cpp` - login, menu, and one function per menu action
* `ServoLibrary.h` / `ServoLibrary.cpp` - `ServoModel` struct, `ServoLibrary` class (load, save, search, add, edit, remove), torque math, and display
* `Validation.h` / `Validation.cpp` - input checks and prompts that repeat until the input is valid
* `servos.txt` - the servo library: `model torque speed weight voltage`, one per line

## Career connection
---

Picking actuators against a load and weight budget is everyday work in **robotics** and **embedded systems**, two of the C++ career paths from this module. The same pattern (a validated parts database, a physics calculation, and a recommendation) shows up in hardware design tools at robotics and automotive companies.

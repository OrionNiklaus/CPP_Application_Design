## Description:
---

* Module 10 Future of AI Assignment.
* Imagine the application five years from now. Identify three tasks AI could help automate and two tasks where human developers should remain responsible. Create a short "Future of My Application" plan and explain why.
* The application is the **hexapod robot software**: today a C++ calibration tool with an AI health check (Modules 8 and 9).

## The application in five years
---

By 2031 the hexapod should walk on its own. The Raspberry Pi 5 runs real-time C++ gait control and IMU body leveling, an AI Pi hat runs computer vision for trajectory planning, and the robot is developed and tested in a ROS 2 simulation before code reaches the real hardware. The calibration tool and health check from this course become one part of that larger system.

That means much more code: gaits, inverse kinematics, sensor fusion, vision, simulation, and the tools around them. It is too much for one person to write, test, and document by hand. That is where AI helps, but a walking robot is also a physical machine that can break itself, so some decisions have to stay with a person.

## Three tasks AI could help automate
---

### 1. Writing tests and simulation scenarios
AI can generate unit tests for the parts with clear rules, such as config file parsing, input validation, and the torque and kinematics math. It can also generate simulation scenarios: stairs, a slope, a stuck servo, a foot switch that never presses. All of them would run in ROS 2 on every change.
* **Why:** tests are repetitive to write but easy to check. A failing test is obvious, so a wrong AI-generated test does little harm. More scenarios also find more bugs before the real robot falls over.

### 2. Keeping documentation in sync with the code
AI can update the READMEs, the `servo_config.txt` format description, the data flow diagrams, and code comments every time the code changes. It can also explain unfamiliar libraries (ROS 2 `rclcpp`, the AI hat's inference runtime) while I learn them.
* **Why:** documentation goes out of date quickly on a growing project, and outdated documentation is worse than none. AI is good at reading a change and describing it, and a person can quickly read the result to check it.

### 3. Finding bugs and problems in logs
AI can review each change for common C++ mistakes. These are the same kinds of bugs fixed in Module 8: a negative number wrapping around in a `uint8_t`, `cin >>` accepting `12abc`, and an infinite loop when input closes. AI can also read the robot's telemetry logs (servo current, IMU, foot contact) and flag anomalies, like a live version of the Module 9 health check.
* **Why:** the robot will produce far more data than a person can read, and spotting a pattern in thousands of samples is exactly what AI is good at. AI only flags problems here; a person decides what to do about them.

## Two tasks humans should stay responsible for
---

### 1. Safety and physical limits
A person must own the servo pulse limits, the torque margins, the emergency stop, and the rules for what the robot is allowed to do on its own. AI can suggest values, but nothing that reaches the hardware is accepted without a person reviewing it and testing it on the real robot.
* **Why:** a wrong number here doesn't just crash a program. It can strip a gear, burn out a servo, or swing a leg into someone's hand. Simulation is never a perfect copy of the real robot, and AI can be confidently wrong. Someone has to be accountable for what the machine does.

### 2. System design and final technical decisions
A person must decide the architecture. That covers what runs in real-time C++ and what runs in Python, which hardware to buy, what data leaves the robot, and how remote control is secured. A person also decides what code gets merged.
* **Why:** these decisions involve trade-offs among cost, safety, privacy, and the project's goals, and AI doesn't own those goals. AI can lay out options, but each choice shapes everything built afterward, so the developer needs to understand it and own it. Merging code you don't understand means you can't fix it when it breaks.

## Future development workflow
---

How each step of the workflow would work on the hexapod, and who leads it:

| Step | Who leads | On the hexapod |
|---|---|---|
| 1. Define the problem | Human | Decide what the robot should do next, e.g. "climb a 5 cm step" |
| 2. Design the application | Human (AI for options) | Choose the approach: new gait, sensor changes, where the code runs |
| 3. Ask AI for implementation ideas | AI | Compare approaches, find examples, explain unfamiliar libraries |
| 4. Write / generate code | Both | AI drafts; I write the safety-critical parts and review everything |
| 5. Test the code | AI generates, human checks | Unit tests and ROS 2 scenarios run automatically on every change |
| 6. Review security and correctness | Human (AI assists) | AI flags issues; I check limits, the emergency stop, and remote access |
| 7. Improve the design | Both | AI points out patterns in test results and logs; I decide what changes |
| 8. Deploy and monitor | Human deploys, AI monitors | I load code onto the robot and test it in person; AI watches telemetry for anomalies |

## Summary
---

AI should take the work that is **repetitive and easy to check**: tests, documentation, and scanning code and logs. People should keep the work where **a mistake has physical consequences or shapes the whole system**: safety limits and design decisions. My role shifts from writing every line toward defining problems, designing the system, and verifying that what AI produces is correct and safe to run on a real robot.

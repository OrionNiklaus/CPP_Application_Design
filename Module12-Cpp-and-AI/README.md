## Description:
---

* Module 12 C++ and AI Assignment.
* Research one AI system or product that uses C++. Identify what C++ contributes to the system, then explain where C++ would be valuable if the application became much larger.
* The AI system researched is **PyTorch**. The application discussed is the hexapod calibration tool from Modules 8 and 9.

## Research: PyTorch
---

PyTorch is Meta's open-source machine learning framework. Most people use it from Python, but Python is only the top layer. The work underneath is done in C++.

### What C++ contributes
1. **The tensor engine (ATen).** Every tensor operation, like matrix multiplies, convolutions, and activations, is a C++ function, or a C++/CUDA kernel when running on a GPU. Calling `torch.matmul(a, b)` in Python goes almost straight into compiled C++.
2. **Autograd.** The engine that computes gradients during training is written in C++. It runs the backward pass outside the Python interpreter, so it can use multiple threads without being limited by Python's Global Interpreter Lock (GIL).
3. **Memory control.** PyTorch has its own GPU memory allocator that reuses freed blocks instead of asking the driver for memory every time. This kind of low-level memory management is something C++ does well and Python cannot do.
4. **The Python bindings.** The Python API is a thin wrapper around the C++ core, built with pybind11. Python provides convenience and fast experimentation; C++ provides the speed.
5. **Deployment without Python (LibTorch).** PyTorch has a full C++ API. A model trained in Python can be loaded and run from a C++ program with no Python interpreter installed. This is how models get deployed on robots, embedded devices, and low-latency servers.

### Summary
PyTorch is a clear example of a multi-language AI system. Researchers experiment in Python, but the speed, memory control, and ability to deploy come from C++.

## Where C++ would matter if the hexapod application became much larger
---

Right now the application is a calibration tool that works on 18 servos and 6 foot switches, and speed doesn't matter. The full robot I'm planning would change that:

1. **Real-time gait control.** Walking means solving inverse kinematics for 6 legs and sending 18 servo commands about 50-200 times a second, every cycle. A late command makes the robot stumble. C++ has no garbage-collector pauses, so it can meet that deadline every cycle.
2. **Body leveling from the IMU.** The IMU reports hundreds of readings per second, and a filter combines them into the body's tilt. That math runs in a tight loop where compiled C++ is much faster than interpreted Python.
3. **Continuous health monitoring.** The Module 9 AI health check runs once on saved calibration data. On the real robot it would watch live current draw from all 18 servos to catch a stalled servo as it happens. C++ lets that run with fixed-size buffers, in a fixed amount of memory, and in constant time per reading.
4. **Computer vision with the AI Pi hat.** For autonomous trajectory planning, each camera frame has to be captured, preprocessed, and run through a neural network quickly enough to steer. The inference runtimes and OpenCV are C++ libraries. Writing the whole pipeline in C++ avoids copying every frame between languages.
5. **ROS 2.** The plan is to simulate the robot in ROS 2. Its C++ client library (`rclcpp`) is the usual choice for control and sensor nodes. Python nodes are used for less time-sensitive work.
6. **Limited hardware.** A Raspberry Pi 5 has limited memory and CPU. The application already uses fixed-width types (`uint8_t`, `uint16_t`) and dynamic arrays it manages itself. At a larger scale, that control over memory layout keeps the robot within the Pi's limits.

### Where Python still fits
* Training the gait and vision models in PyTorch.
* Analyzing logged telemetry and tuning anomaly thresholds.
* Running and scripting simulations.

The trained models would then be exported to run in C++ on the robot, the same Python-to-C++ split that PyTorch itself uses.

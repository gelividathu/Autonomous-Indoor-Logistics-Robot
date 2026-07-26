				PROJECT: LogiBot - Autonomous AI Warehouse Navigator

SYSTEM REQUIREMENTS:

- Hardware: ESP32 DOIT DevKit V1, RC522 RFID, HC-SR04 Sonar, L298N Driver.
- Software: Arduino IDE (for Firmware), Python 3.10+ (for Strategic Brain).

STEPS TO RUN FROM SCRATCH:

1. FIRMWARE DEPLOYMENT (Robot):
   - Open 'LogiBot_Firmware.ino' in Arduino IDE.
   - Install the 'MFRC522' library via Library Manager.
   - Update the WiFi SSID and Password in the code.
   - Upload to ESP32 (Hold BOOT button when connecting).
   - Open Serial Monitor (115200 baud) to retrieve the Robot's IP Address.

2. NETWORK CONFIGURATION:
   - Ensure the Robot and the control Laptop are connected to the SAME Wi-Fi hotspot.

3. BRAIN INITIALIZATION (Laptop):
   - Install Python dependencies: pip install streamlit requests.
   - Open 'LogiBot_Brain.py' and update the 'ROBOT_IP' constant with the IP from Step 1.
   - In terminal/CMD, run: streamlit run LogiBot_Brain.py

4. MISSION EXECUTION:
   - Place the robot on a starting Node facing North.
   - The Dashboard will auto-detect the current Node ID via RFID.
   - Select a Target Destination on the Streamlit Sidebar.
   - Click 'LAUNCH A* MISSION'.

The agent will now use Informed Search (A*) to calculate the path and navigate autonomously.
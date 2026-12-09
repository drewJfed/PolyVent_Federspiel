# PolyVent Control Project Report

This project has been developed by three individual groups. Each section/paragraph of this report is followed by a number to credit the group that produced that section/paragraph. The numbers are assigned as follows:
Moffit {1}
Hamaker, McMillan, and Woldruff {2}
Federspiel {3}

This repository has been compiled by Drew Federspiel: https://github.com/drewJfed/PolyVent_Federspiel

# Introduction
The PolyVent is an open-source ventilator initially developed by the team at Public Invention [1], which includes Nathaniel Bechard, Antal Zuiderwijk, and Robert L. Read. The primary goal of the PolyVent project is to offer a fully open-source, affordable, and easy-to-assemble ventilator intended as an educational or researching tool for students and educators. Its components are cost-effective and widely available, making it accessible for schools to construct and utilize in various learning environments.[2] {1}

The motivation behind this project arose from the COVID-19 pandemic, which exposed 
significant vulnerabilities in the global medical supply, particularly the limited availability of ventilators during times of high demand.
As stated on the Public Invention website:[2] 

“The PolyVent is highly extensible in software, electronics, and the physical modules. Unlike almost any other ventilator, the PolyVent is released under free-and-open licenses, which allow researchers to modify and extend the PolyVent for research purposes. For example, a new tool or a new ventilation mode can be legally added to PolyVent. We believe we have made and are making an excellent educational and research tool that offers flexibility simply not available in any other way.” 

In the fall of 2024, I (Moffit) participated in a Bioengineering course at Colorado Mesa University. Under the guidance of Dr. Michelle Mellenthin, our class used resources provided by Public Invention to build a functioning PolyVent. All construction details and documentation are hosted on Gitlab (see Reference 1). After acquiring the necessary materials and following the assembly instructions, our class successfully constructed the ventilator as seen in Figure 1. The block diagram in Figure 2 describes how the ventilator operates. {1}

<img width="460" height="347" alt="fig1" src="https://github.com/user-attachments/assets/611bee65-392c-4ad9-be66-0b245d4dd783" />

Figure 1. PolyVent Device

<img width="507" height="485" alt="fig2" src="https://github.com/user-attachments/assets/6ccbe3b8-8f8d-4297-be59-f6beed097159" />

Figure 2. Block Diagram of PolyVent Function (NOTE: Our implementation does not use the Oxygen Valve or the Flow Sensors)

# Breakdown of PolyVent 
1. The air source we used is an airline from the CMU engineering building that connects to a manual pressure regulating valve (set from 20-30 psi). This feeds the ventilator with all the necessary pressure. In the future, adding the oxygen supply will allow the full function of the ventilator by mixing the two gases using the oxygen sensor.  
2. The two valves regulate the pressure within the tank (we only use the air valve and keep the oxygen valve closed). The tank pressure sensor measures the pressure and opens the valve as needed.  
3. There is a manual safety pressure relief valve mounted directly onto the tank to release any excess pressure, usually set to 30 psi.  
4. From the tank, the inhale proportional valve opens during the inhale phase of the breathing cycle.  
5. The air runs through a flow sensor and oxygen sensor, but they are currently not being used.  
6. There is a lung pressure sensor right before entering the test lungs, which is the main 
control sensor for the breathing cycle. This controls both the inhalation proportion valve 
and the exhalation (PEEP) proportional valve.  
7. The exhalation or PEEP proportional valve controls the air exiting the lungs and holds the “PEEP” pressure in the lungs. 
8. In the future, a second flow sensor after the PEEP valve should be added for better 
control and measurements of the system.  
9. The air then leaves the system into the atmosphere.
{1}

# Methodology
System and Hardware Design
The control system for the PolyVent is centered around a single custom-designed printed circuit board (PCB). The PCB was designed using KiCad, with layout decisions made to favor both solderability and accessibility. All traces were routed on the back layer (bCu) of the board, and component pads were flipped to facilitate easier CNC milling and hand-soldering. Figure 3 shows the PCB with its traces and the soldered components. {1}

<img width="677" height="330" alt="fig3" src="https://github.com/user-attachments/assets/c0adfb1c-dc62-4f8c-a785-874638040576" />

Figure 3. Front (left) and Back (right) of CNC Milled PCB with soldered Components

Key components included: 
Microcontroller: ESP32 DevKitC v4, chosen for its dual-core processing, SPI communication capabilities, and compatibility with the Arduino development environment (NOTE: Use Arduino device ESP32-WROOM-DA in Arduino IDE {3}). 
Sensors: Two Honeywell digital pressure sensors (100 PSI and ±101 cmH₂O), communicating via SPI for high accuracy and reliability. 
Valves: Two solenoid valves (air and oxygen), and two proportional valves (inhale and exhale) enabled precision control of airflow to and from the artificial lung. {1}

<img width="552" height="272" alt="BOM" src="https://github.com/user-attachments/assets/daab087f-76bf-4c87-9a92-f6d85eecb9c3" />

{2}

The PCB was manufactured in-house using FlatCam and a CNC milling machine, with a 0.15 mm depth and 0.8 mm drill bit for vias. Post-manufacture, traces were cleaned manually to ensure electrical continuity, and sockets were installed to allow replaceable sensor and microcontroller modules. The image in Figure 4 shows how the control system works between the ESP32 microcontroller and all the other hardware within the ventilator. Figure 5 shows the wiring diagram of the entire system within the ventilator.  

The physical integration of the board into the ventilator included a new mounting bracket 
system, improved cable routing with zip ties and clips, and a more compact internal layout. These improvements not only enhanced the ventilator’s functionality but also made it easier for future students to visually trace connections and understand system behavior during assembly or debugging. {1}

<img width="702" height="335" alt="fig4" src="https://github.com/user-attachments/assets/318ccab7-0320-4a3a-8f65-e078bcbdd554" />

Figure 4. Simple Control System

<img width="665" height="462" alt="fig5" src="https://github.com/user-attachments/assets/6447e756-07ba-4216-a010-9f5cb59ad989" />

Figure 5. Wiring Diagram of ESP32 DevKitC V4

# Software Design
The software for the redesigned control system was written in Arduino IDE, taking advantage of the ESP32’s support for FreeRTOS, which allowed multiple concurrent tasks to run independently. The firmware was structured into three main tasks: 
1. Sensor reading – Continually acquires lung and tank pressure data via SPI. 
2. Tank pressure control – Opens or closes the air supply valve based on pressure 
thresholds. 
3. Lung pressure control – Manages the inhale/exhale process through a PID-driven finite state machine. 

PID Control System 
Two PID controllers were implemented using the PID_v1.h library: 
The inhale PID regulates pressure between the tank and lungs, maintaining a target inspiratory pressure. 
The exhale PID controls expiratory pressure to maintain PEEP. 

Each PID loop has: 
Input: Real-time pressure data from the lung pressure sensor. 
Setpoint: Desired pressure (e.g., 15 cmH₂O for inhale, 5–6 cmH₂O for exhale). 
Output: PWM signal to the proportional valve. 

The direction of control for each PID is critical: 
Inhale PID uses a DIRECT configuration—higher pressure requires greater valve opening. 
Exhale PID uses a REVERSE configuration—higher pressure requires greater valve closing. 

Breathing Cycle 
The entire ventilation process was modeled using a finite state machine with four states: 
INHALE: Opens the inhale valve using PID to reach target pressure. 
HOLD_INHALE: Maintains pressure without advancing until a set duration elapses. 
EXHALE: Closes the inhale valve, opens the exhale valve using PID to reach PEEP.  
HOLD_EXHALE: Prevents pressure from dropping too far below PEEP before restarting the cycle. 
This design mimics clinical ventilators more closely, giving students a realistic simulation platform. The addition of multitasking with FreeRTOS ensured that sensor reads, tank refills, and breathing logic were processed with minimal delay and high reliability. 
Overall, the software architecture emphasizes readability and modularity, making it 
approachable for students with limited embedded programming experience. {1}

# Validation
In the fall of 2026, a problem was found with the system. There was an issue with the soldering conducted by previous students that caused the exhale valve to behave incorrectly. The behavior of the system is depicted in Figure 6. {3}

<img width="510" height="351" alt="fig6" src="https://github.com/user-attachments/assets/c8c44462-fb71-4014-b7b3-7db7dc5e61a3" />

Figure 6. System failing to release air due to loose wiring.

I, Drew Federspiel, was tasked with determining the cause of this issue and fixing it. First, I fixed the solder on the exhale valve and found that the exhale valve had a more secure connection. 

Then, I performed several tests to determine whether the valves operated as proportional valves as we desire. I copied the original Arduino code file and altered the code to open the inhale valve a specific amount for a set amount of time. Figure 7 depicts an example result from these tests. 

<img width="510" height="352" alt="fig7" src="https://github.com/user-attachments/assets/d284f1df-539f-4083-8d34-b3edd186abdb" />

Figure 7. The inhale valve is set to 130 / 255. The exhale valve is set to 254 / 255. The inhale valve is partly open and allows a slow rise time. See \PolyVent_Federspiel_Files\ValveTestingImages for all test cases.

After determining that the inhale valve worked properly, I tested the exhale valve in the same way.

<img width="525" height="357" alt="fig8" src="https://github.com/user-attachments/assets/f9e27a9e-ab88-4a2a-9f9d-1766fc1473d8" />

Figure 8. The inhale valve is set to 150 / 255. The exhale valve is set to 170 / 255. The exhale valve is partly open and allows a slow depressurization time. See \PolyVent_Federspiel_Files\ValveTestingImages for all test cases.

Performing this test at a variety of values and recording the results, I determined that the proportional valves are functioning properly. {3}

# Testing

Initial tests were run on a version of the code that worked as a “Bang-Bang” control. This type of system does not use a PID. Instead, the inhale valve is set to fully open until the lung reaches target pressure. Next, both valves are closed during the hold phase. After the hold timer elapses, the exhalation valve fully opens. This process repeats without an exhale hold. The data is seen in Figure 9. {2}

With the PID control, the ventilator was set to multiple values to prove that the system could control. First, the max pressure was set to 15 cmH2O and the PEEP was set to 5 cmH2O. The time was set to a 7 second inhale hold and a 3 second exhale hold. The result is displayed in Figure 10. {2}

# Results and Discussion

<img width="712" height="296" alt="fig9" src="https://github.com/user-attachments/assets/30214c0a-b6b7-4565-a134-23c64cfaf07a" />

Figure 9. Pressure Reading of Ventilator with no PID Control. {2}

<img width="705" height="327" alt="fig10" src="https://github.com/user-attachments/assets/390cfd62-9c8f-4df8-bf20-26f6bca11e35" />

Figure 10. 15-5 cmH2O with 7/3 Second Inhale/Exhale Hold. {2}

Observations 
PID performance was greatly improved over bang-bang control, especially in simulating realistic lung behavior. 
Real-time tuning via serial monitor would greatly streamline testing and is a recommended improvement.  
Slight valve stuttering during transitions suggests future PID gain optimization or use of derivative filtering. PID tuning will clean overshooting in the future.  

These results confirmed that the redesigned control system could reliably regulate breathing parameters with precision and serve as a robust educational platform for future experimentation. {1}

# Secondary Testing: Point Profile-Based PID Control 
To explore an alternative to the finite state machine approach, a second control strategy was implemented and tested: point profile-based pressure control. This method allows the ventilator to follow a predefined sequence of target pressures over time, enabling finer control and smoother transitions compared to the four-state breath cycle. {1}

Objectives 
Replace the discrete phase-based breathing logic with a continuous target pressure profile. 
Implement a single PID controller to track a time-varying pressure waveform in realtime. 
Evaluate responsiveness, accuracy, and stability of the new system compared to the previous control methods. 

Implementation 
This control approach uses two arrays: 
timeProfile[]: An array of time points (in milliseconds), defining the x-axis of the breathing cycle. 
pressureProfile[]: Corresponding lung pressure targets (in cmH₂O), forming a discrete stepwise waveform. 

A preprocessing step builds a profile[][] matrix for interpolation between time points. The getTargetPressure() function computes a linearly interpolated target pressure value based on elapsed time. {1}

A single PID controller then: 
Continuously reads lung pressure from the filtered pressure sensor input. 
Calculates the error between actual and target pressure. 
Outputs a PWM signal to either the inhalation or exhalation valves depending on the sign (+/-) of the PID output. 

Key features: 
Bidirectional Valve Control: The same PID output is used to control either inhalation or exhalation. A positive PID result increases lung pressure; a negative result triggers pressure release. 
PWM Mapping: The PID outputs are mapped to optimized valve response ranges using the applyValvePWM() function, which tailors signal output to each valve’s effective PWM window. 
Pressure Smoothing: A circular buffer readFilteredPressure() averages recent lung pressure readings to improve stability and noise resistance. 
Profile Repetition: Once the full pressure profile is completed, the timer resets and repeats, allowing continuous operation. 

Figure 11 shows the results of testing this alternative point profile and the PID control 
effectiveness. With further PID tuning, the system should follow the proposed curve more 
closely and with other profiles easily. {1}

# Test Results

<img width="626" height="355" alt="fig11" src="https://github.com/user-attachments/assets/2f3dc277-b556-4040-86f0-409108a1274f" />

Figure 11. Point Profile PID Control MATLAB Results {1}

The figure shows the results of a test using point profile-based PID control. 
Left Plot – Pressure Tracking: The red line is the target pressure (reference), switching between 6 cmH₂O and 15 cmH₂O. The blue line is the actual lung pressure. The system follows the target closely, with small overshoots and fast recovery. Pressure control is consistent across multiple breath cycles. 
Right Plot – Valve Output: The red line shows the PWM signal to the inhale valve; the blue line shows the exhale valve. Only one valve is active at a time. The inhale valve opens to reach the target pressure, and the exhale valve releases pressure when needed. The exhale valve shows sharp peaks to quickly reduce pressure. {1}

Summary: 
Good tracking of the pressure profile 
Minor overshoot but overall stable control 
Efficient valve switching 
Repeats the breathing cycle reliably 

This confirms the point profile control works well for smooth and responsive ventilation. 
Limitations & Future Improvements 
The current system uses fixed PID gains for all portions of the cycle; adaptive tuning could further improve performance across pressure ranges. 
Real-time profile switching (via serial interface or Bluetooth) would enhance flexibility for classroom use. 
Adding a second PID loop for simultaneous flow control could simulate patient effort or resistance scenarios. {1}

# Conclusion
This project successfully controls the PolyVent open-source ventilator by integrating 
a custom-designed PCB and implementing a PID-based control system with a ESP32 
microcontroller. Through careful sensor integration, circuit optimization, and software 
development, including a finite state machine and multitasking control, the ventilator was 
able to achieve reliable artificial respiration with configurable pressure parameters and 
timing. Initial testing validated the system's performance under varying conditions, 
demonstrating its ability to maintain stable lung pressures across breathing cycles. While 
the ventilator is functional, planned improvements such as real-time parameter tuning, 
PCB refinement, and expanded sensor support offer a clear path for continued 
development. This work not only contributes to accessible ventilator design but also serves 
as a practical educational tool for students exploring biomedical engineering and 
embedded systems. {2}

# References 
[1] Public Invention. PolyVent Open Source Ventilator – Project Repository. GitLab. https://gitlab.com/polyvent 
[2] Public Invention. PolyVent Project Overview. Public Invention Website. https://www.pubinv.org/project/polyvent/ 


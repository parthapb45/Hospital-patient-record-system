# 🏥 Hospital Patient Record System (DSA in C — Win32 GUI Dashboard)

![Language](https://img.shields.io/badge/Language-C%20(C11)-00599C?style=for-the-badge&logo=c&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%20(Win32%20API)-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![DSA](https://img.shields.io/badge/DSA-Linked%20List%20%7C%20Priority%20Queue%20%7C%20Stack-2EA44F?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)

A real-world, zero-dependency **Windows Desktop Application** built entirely in **C** using core **Data Structures & Algorithms (DSA)** and the native **Win32 API** (`<windows.h>`, `<commctrl.h>`).  
Developed as a 3rd Semester B.Tech CSE Mini Project at **Budge Budge Institute of Technology (BBIT), Kolkata**.

---

## 📸 Live Dashboard Preview

![Hospital Patient Record System Dashboard](Output_Dashboard.png)

---

## ✨ Key Features

- **2×2 Real-World Clinical Layout:** Cleanly separates **Patient Registration** (top panels) from **Doctor & Appointment Scheduling** (bottom panels).
- **Strict Unique Patient ID Guard:** Built-in **Auto ID** generator and strict duplicate ID prevention during both record creation and record updates.
- **Native Calendar & Time Pickers:** Uses Windows `SysDateTimePick32` controls (`dd-MM-yyyy` calendar dropdown & `hh:mm AM/PM` time spinner) to eliminate manual date/time errors.
- **Emergency Priority + FIFO Queue:** Emergency patients are automatically placed ahead of Normal appointments while maintaining strict FIFO order within each priority tier.
- **Undo Delete (LIFO Stack):** Accidentally deleted patient records are pushed onto an in-memory stack and can be restored with a single click.
- **Multi-Field Search & Sorting:** Instant case-insensitive search by Patient ID, Name, Disease, or Blood Group, plus ascending ID sorting via optimized Bubble Sort.
- **Interactive Directory:** Click any row to auto-fill both the Edit Form and Appointment Patient ID; double-click any row to view the full medical summary popup.
- **Persistent Storage & Excel Export:** Automatically saves/loads records using binary files (`patients_v3.dat`, `appointments_v3.dat`) and supports one-click Excel-ready CSV export (`patients_export.csv`).

---

## 🧠 DSA Concepts & Complexity Analysis

| Operation | Data Structure / Algorithm | Time Complexity | Space Complexity |
| :--- | :--- | :---: | :---: |
| Add Patient (Unique Check + Tail Insert) | Singly Linked List | $O(n)$ | $O(1)$ |
| Display All Patients / Export CSV | Linked List Traversal | $O(n)$ | $O(1)$ |
| Search (ID / Name / Disease / Blood) | Linear Search | $O(n)$ | $O(1)$ |
| Update / Delete Patient Record | Linear Lookup + Pointer Re-link | $O(n)$ | $O(1)$ |
| Undo Last Delete (Push / Pop) | LIFO Linked Stack | $O(1)$ | $O(1)$ |
| Sort Patients by ID | Optimized Bubble Sort | $O(n^2)$ worst / $O(n)$ best | $O(1)$ |
| Book Normal Appointment (Enqueue) | Linked Queue Rear Insert | $O(1)$ | $O(1)$ |
| Book Emergency Appointment | Priority Queue Insertion | $O(k)$ | $O(1)$ |
| Serve Next Appointment (Dequeue) | Linked Queue Front Removal | $O(1)$ | $O(1)$ |

*(where $n$ is the number of patients and $k$ is the number of pending emergency appointments)*

---

## 🏗️ System Architecture & Memory Layout

### Three-Tier System Architecture
![System Architecture](System%20Architecture.png)

### In-Memory Heap Representation
![In-Memory Data Structure Layout](In-Memory%20Data%20Structure%20Layout.png)

---

## 📂 Repository Structure

```text
Hospital-patient-record-system/
├── Hospital_patient_record_system.c      # Complete C source code (Win32 GUI + DSA Engine)
├── Hospital_Patient_Record_System.pdf    # Official BBIT Mini Project Report
├── Output_Dashboard.png                  # Live GUI Dashboard screenshot
├── System Architecture.png               # Three-tier system architecture diagram
├── In-Memory Data Structure Layout.png   # Heap layout of Linked List, Queue & Stack
├── LICENSE                               # Repository license
└── README.md                             # Project documentation
```

---

## 🛠️ How to Compile & Run (Windows)

### Prerequisites
- Windows 10 / Windows 11
- **MinGW-w64 / GCC** compiler (or **Code::Blocks** with MinGW)

### Option 1: Command Line (GCC / MinGW)
```bash
git clone https://github.com/parthapb45/Hospital-patient-record-system.git
cd Hospital-patient-record-system
gcc -Wall -Wextra -std=c11 Hospital_patient_record_system.c -o HospitalDashboard.exe -lcomctl32 -lgdi32 -mwindows
.\HospitalDashboard.exe
```

### Option 2: Code::Blocks IDE
1. Open `Hospital_patient_record_system.c` in **Code::Blocks**.
2. Go to **Settings → Compiler → Linker settings → Other linker options**.
3. Add the following linker flags and click **OK**:
   ```text
   -lgdi32 -lcomctl32 -mwindows
   ```
4. Press **`F9`** (**Build and Run**) to launch the GUI dashboard directly without a console window.

---

## 📄 Project Report

The complete academic mini-project report (including problem statement, algorithms, flowchart, test cases, and references) is available in this repository:  
👉 [Hospital_Patient_Record_System.pdf](Hospital_Patient_Record_System.pdf)

---

## 👥 Project Team (Group 4)

**Institution:** Budge Budge Institute of Technology (BBIT), Kolkata  
**Department:** Computer Science & Engineering (3rd Semester, Section A | 2026–2027)  
**Under the Guidance of:** Mr. Ashis Pramanick & Ms. Swarnali Goswami  
**Head of Department:** Prof. Sagar Chakraborty

| Sl. No. | Student Name | University Roll No. |
| :---: | :--- | :---: |
| 1 | **SK MD FIRDOSE ALAM** | `27600125050` |
| 2 | **SHREYA MANDAL** | `27600125051` |
| 3 | **MASUD MOLLA** | `27600125052` |
| 4 | **PARTHA PRATIM BISWAS** | `27600125053` |

---

## 📜 License

This project is licensed under the terms of the [LICENSE](LICENSE) file included in this repository.

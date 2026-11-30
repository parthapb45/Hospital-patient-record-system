/*
 * Project Title : Hospital Patient Record System — Win32 GUI Dashboard (DSA in C)
 * Version       : 3.0 (Separated Patient Registration & Doctor/Appointment Scheduling)
 * Institution   : Budge Budge Institute of Technology (BBIT), Kolkata
 * Class         : DSA (Gr. 2)
 * Department    : Computer Science & Engineering
 *
 * DSA Concepts Demonstrated:
 *   1. Singly Linked List        -> Dynamic Patient Record storage (CRUD)
 *   2. Priority Queue (Linked)   -> Emergency-first + FIFO Appointment Scheduling
 *   3. Stack (LIFO)              -> Undo Last Deleted Patient Record
 *   4. Bubble Sort & Linear Srch -> Ascending Patient ID Sort & Multi-field Search
 *   5. Struct Composition        -> Person + MedicalInfo in Patient; Doctor in Appointment
 *   6. File Handling             -> Binary persistence (patients_v3.dat, appointments_v3.dat)
 *                                   + Excel-compatible CSV Export (patients_export.csv)
 *
 * OPEN in Code::Blocks:------
 * Code::Blocks Linker Options (Settings -> Compiler -> Linker settings -> Other linker options):
 *   -lgdi32 -lcomctl32 -mwindows
 *
 * Command-Line Compile (MinGW GCC on Windows):
 *   gcc -Wall -Wextra -std=c11 hospital_patient_gui_v3.c -o HospitalDashboard.exe -lcomctl32 -lgdi32 -mwindows
 */

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Compatibility guards for older MinGW/Code::Blocks headers */
#ifndef DATETIMEPICK_CLASSA
#define DATETIMEPICK_CLASSA "SysDateTimePick32"
#endif
#ifndef ICC_DATE_CLASSES
#define ICC_DATE_CLASSES 0x00000100
#endif
#ifndef DTM_FIRST
#define DTM_FIRST 0x1000
#endif
#ifndef DTM_GETSYSTEMTIME
#define DTM_GETSYSTEMTIME (DTM_FIRST + 1)
#endif
#ifndef DTM_SETSYSTEMTIME
#define DTM_SETSYSTEMTIME (DTM_FIRST + 2)
#endif
#ifndef DTM_SETFORMATA
#define DTM_SETFORMATA (DTM_FIRST + 5)
#endif
#ifndef GDT_VALID
#define GDT_VALID 0
#endif

#define DATA_FILE   "patients_v3.dat"
#define APPT_FILE   "appointments_v3.dat"
#define EXPORT_FILE "patients_export.csv"

/* ==================== CONTROL IDs ==================== */
/* Patient Registration Form */
#define IDC_EDIT_PID        101
#define IDC_BTN_AUTOID      102
#define IDC_EDIT_NAME       103
#define IDC_EDIT_AGE        104
#define IDC_COMBO_GENDER    105
#define IDC_COMBO_BLOOD     106
#define IDC_EDIT_CONTACT    107
#define IDC_EDIT_DISEASE    108
#define IDC_EDIT_TREAT      109

#define IDC_BTN_ADD         201
#define IDC_BTN_UPDATE      202
#define IDC_BTN_DELETE      203
#define IDC_BTN_UNDO        204
#define IDC_BTN_CLEAR       205

/* Patient Table & Toolbar */
#define IDC_EDIT_SEARCH     206
#define IDC_BTN_SEARCH      207
#define IDC_BTN_SHOWALL     208
#define IDC_BTN_SORT        209
#define IDC_BTN_EXPORT      210
#define IDC_LIST_PATIENTS   301

/* Appointment & Doctor Booking Form */
#define IDC_EDIT_APPT_PID   401
#define IDC_EDIT_DOCID      402
#define IDC_EDIT_DOCNAME    403
#define IDC_EDIT_SPEC       404
#define IDC_APPT_DATE       405
#define IDC_APPT_TIME       406
#define IDC_COMBO_PRIORITY  407
#define IDC_BTN_ENQUEUE     408
#define IDC_BTN_DEQUEUE     409
#define IDC_LIST_QUEUE      410

/* ==================== DSA DATA STRUCTURES ==================== */

/* Base struct: Person (Encapsulation / Inheritance base) */
typedef struct {
    char name[60];
    int age;
    char gender[15];
    char bloodGroup[10];
    char contact[20];
} Person;

/* Medical details struct */
typedef struct {
    char disease[80];
    char treatmentDetails[150];
} MedicalInfo;

/* Composite struct: Patient (Patient Registration Record) */
typedef struct {
    int patientId;
    Person personalInfo;
    MedicalInfo medicalInfo;
} Patient;

/* Doctor struct (Used in Appointment Scheduling) */
typedef struct {
    int doctorId;
    char doctorName[60];
    char specialization[50];
} Doctor;

/* 1. Singly Linked List Node for Patient Records */
typedef struct PatientNode {
    Patient data;
    struct PatientNode *next;
} PatientNode;

/* 2. Stack Node (LIFO) for Undo Delete */
typedef struct UndoStackNode {
    Patient data;
    struct UndoStackNode *next;
} UndoStackNode;

/* 3. Priority Queue Node for Appointments (Emergency = 1, Normal = 0) */
typedef struct AppointmentData {
    int appointmentId;
    int patientId;
    char patientName[60];
    Doctor doctorInfo;
    char apptDate[20];
    char timeSlot[25];
    int isEmergency;
} AppointmentData;

typedef struct AppointmentNode {
    AppointmentData info;
    struct AppointmentNode *next;
} AppointmentNode;

typedef struct {
    AppointmentNode *front;
    AppointmentNode *rear;
    int count;
} AppointmentQueue;

/* ==================== GLOBAL STATE ==================== */
static PatientNode *head = NULL;
static int totalPatients = 0;

static UndoStackNode *undoTop = NULL;
static int undoCount = 0;

static AppointmentQueue apptQueue = {NULL, NULL, 0};
static int nextAppointmentId = 1001;

/* Track currently selected Patient ID from table for safe updates */
static int selectedOriginalId = -1;

/* GUI Handles */
static HWND hMainWnd = NULL;
static HWND hEditPid, hEditName, hEditAge, hComboGender, hComboBlood, hEditContact;
static HWND hEditDisease, hEditTreat;
static HWND hEditSearch, hListPatients, hBtnUndo;
static HWND hEditApptPid, hEditDocId, hEditDocName, hEditSpec;
static HWND hApptDatePicker, hApptTimePicker, hComboPriority, hListQueue;

static HFONT hFontNormal = NULL;
static HFONT hFontBold = NULL;
static HFONT hFontTitle = NULL;
static HBRUSH hBrushBg = NULL;

/* ==================== HELPER FUNCTIONS ==================== */

static void trimString(char *s) {
    char *start = s;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

static int parsePositiveInt(const char *text, int *outVal) {
    char buf[64];
    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    trimString(buf);
    if (buf[0] == '\0') {
        return 0;
    }
    for (size_t i = 0; buf[i] != '\0'; i++) {
        if (!isdigit((unsigned char)buf[i])) {
            return 0;
        }
    }
    *outVal = atoi(buf);
    return (*outVal > 0);
}

static int containsIgnoreCase(const char *text, const char *pattern) {
    char t[128], p[128];
    size_t i;
    for (i = 0; i < sizeof(t) - 1 && text[i] != '\0'; i++) {
        t[i] = (char)tolower((unsigned char)text[i]);
    }
    t[i] = '\0';
    for (i = 0; i < sizeof(p) - 1 && pattern[i] != '\0'; i++) {
        p[i] = (char)tolower((unsigned char)pattern[i]);
    }
    p[i] = '\0';
    return strstr(t, p) != NULL;
}

static void getDateFromPicker(HWND hPicker, char *outBuf, size_t outSize) {
    SYSTEMTIME st;
    if (SendMessageA(hPicker, DTM_GETSYSTEMTIME, 0, (LPARAM)&st) == GDT_VALID) {
        snprintf(outBuf, outSize, "%02u-%02u-%04u", st.wDay, st.wMonth, st.wYear);
    } else {
        strncpy(outBuf, "30-11-2026", outSize - 1);
        outBuf[outSize - 1] = '\0';
    }
}

static void getTimeFromPicker(HWND hPicker, char *outBuf, size_t outSize) {
    SYSTEMTIME st;
    if (SendMessageA(hPicker, DTM_GETSYSTEMTIME, 0, (LPARAM)&st) == GDT_VALID) {
        int hour24 = st.wHour;
        const char *ampm = (hour24 >= 12) ? "PM" : "AM";
        int hour12 = hour24 % 12;
        if (hour12 == 0) hour12 = 12;
        snprintf(outBuf, outSize, "%02d:%02u %s", hour12, st.wMinute, ampm);
    } else {
        strncpy(outBuf, "10:30 AM", outSize - 1);
        outBuf[outSize - 1] = '\0';
    }
}

/* ==================== DSA: LINKED LIST, STACK & FILE I/O ==================== */

static PatientNode *findPatientById(int id) {
    PatientNode *curr = head;
    while (curr != NULL) {
        if (curr->data.patientId == id) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static int getNextUniquePatientId(void) {
    int maxId = 100;
    PatientNode *curr = head;
    while (curr != NULL) {
        if (curr->data.patientId > maxId) {
            maxId = curr->data.patientId;
        }
        curr = curr->next;
    }
    return maxId + 1;
}

static void pushUndoStack(const Patient *p) {
    UndoStackNode *node = (UndoStackNode *)malloc(sizeof(UndoStackNode));
    if (node == NULL) {
        return;
    }
    node->data = *p;
    node->next = undoTop;
    undoTop = node;
    undoCount++;
}

static int popUndoStack(Patient *outPatient) {
    if (undoTop == NULL) {
        return 0;
    }
    UndoStackNode *temp = undoTop;
    *outPatient = temp->data;
    undoTop = temp->next;
    free(temp);
    undoCount--;
    return 1;
}

static void saveRecordsToFile(void) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        return;
    }
    PatientNode *curr = head;
    while (curr != NULL) {
        fwrite(&curr->data, sizeof(Patient), 1, fp);
        curr = curr->next;
    }
    fclose(fp);
}

static void loadRecordsFromFile(void) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) {
        return;
    }
    Patient temp;
    PatientNode *tail = NULL;
    while (fread(&temp, sizeof(Patient), 1, fp) == 1) {
        if (findPatientById(temp.patientId) != NULL) {
            continue;
        }
        PatientNode *node = (PatientNode *)malloc(sizeof(PatientNode));
        if (node == NULL) {
            break;
        }
        node->data = temp;
        node->next = NULL;
        if (head == NULL) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        totalPatients++;
    }
    fclose(fp);
}

static void saveAppointmentsToFile(void) {
    FILE *fp = fopen(APPT_FILE, "wb");
    if (fp == NULL) {
        return;
    }
    AppointmentNode *curr = apptQueue.front;
    while (curr != NULL) {
        fwrite(&curr->info, sizeof(AppointmentData), 1, fp);
        curr = curr->next;
    }
    fclose(fp);
}

static void loadAppointmentsFromFile(void) {
    FILE *fp = fopen(APPT_FILE, "rb");
    if (fp == NULL) {
        return;
    }
    AppointmentData temp;
    while (fread(&temp, sizeof(AppointmentData), 1, fp) == 1) {
        AppointmentNode *node = (AppointmentNode *)malloc(sizeof(AppointmentNode));
        if (node == NULL) {
            break;
        }
        node->info = temp;
        node->next = NULL;
        if (apptQueue.rear == NULL) {
            apptQueue.front = apptQueue.rear = node;
        } else {
            apptQueue.rear->next = node;
            apptQueue.rear = node;
        }
        apptQueue.count++;
        if (temp.appointmentId >= nextAppointmentId) {
            nextAppointmentId = temp.appointmentId + 1;
        }
    }
    fclose(fp);
}

static void freeAllMemory(void) {
    PatientNode *pCurr = head;
    while (pCurr != NULL) {
        PatientNode *next = pCurr->next;
        free(pCurr);
        pCurr = next;
    }
    head = NULL;
    totalPatients = 0;

    UndoStackNode *uCurr = undoTop;
    while (uCurr != NULL) {
        UndoStackNode *next = uCurr->next;
        free(uCurr);
        uCurr = next;
    }
    undoTop = NULL;
    undoCount = 0;

    AppointmentNode *aCurr = apptQueue.front;
    while (aCurr != NULL) {
        AppointmentNode *next = aCurr->next;
        free(aCurr);
        aCurr = next;
    }
    apptQueue.front = apptQueue.rear = NULL;
    apptQueue.count = 0;
}

/* ==================== GUI TABLE REFRESH FUNCTIONS ==================== */

static void updateHeaderStats(void) {
    if (hBtnUndo != NULL) {
        char undoLabel[48];
        snprintf(undoLabel, sizeof(undoLabel), "Undo Delete (%d)", undoCount);
        SetWindowTextA(hBtnUndo, undoLabel);
        EnableWindow(hBtnUndo, undoCount > 0 ? TRUE : FALSE);
    }
    RECT rc = {0, 0, 1180, 64};
    InvalidateRect(hMainWnd, &rc, FALSE);
}

static void addListViewColumn(HWND hList, int colIndex, const char *title, int width) {
    LVCOLUMNA lvc;
    ZeroMemory(&lvc, sizeof(lvc));
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    lvc.pszText = (LPSTR)title;
    lvc.cx = width;
    lvc.iSubItem = colIndex;
    SendMessageA(hList, LVM_INSERTCOLUMNA, (WPARAM)colIndex, (LPARAM)&lvc);
}

static void setListViewCell(HWND hList, int row, int col, const char *text) {
    LVITEMA lvi;
    ZeroMemory(&lvi, sizeof(lvi));
    lvi.iSubItem = col;
    lvi.pszText = (LPSTR)text;
    SendMessageA(hList, LVM_SETITEMTEXTA, (WPARAM)row, (LPARAM)&lvi);
}

static void refreshPatientTable(const char *filterText) {
    SendMessageA(hListPatients, LVM_DELETEALLITEMS, 0, 0);

    char filter[64] = "";
    if (filterText != NULL) {
        strncpy(filter, filterText, sizeof(filter) - 1);
        filter[sizeof(filter) - 1] = '\0';
        trimString(filter);
    }

    int row = 0;
    PatientNode *curr = head;
    while (curr != NULL) {
        Patient *p = &curr->data;
        char idBuf[20], ageBuf[16];
        snprintf(idBuf, sizeof(idBuf), "%d", p->patientId);
        snprintf(ageBuf, sizeof(ageBuf), "%d", p->personalInfo.age);

        int match = 1;
        if (filter[0] != '\0') {
            match = (strstr(idBuf, filter) != NULL) ||
                    containsIgnoreCase(p->personalInfo.name, filter) ||
                    containsIgnoreCase(p->medicalInfo.disease, filter) ||
                    containsIgnoreCase(p->personalInfo.bloodGroup, filter);
        }

        if (match) {
            LVITEMA lvi;
            ZeroMemory(&lvi, sizeof(lvi));
            lvi.mask = LVIF_TEXT;
            lvi.iItem = row;
            lvi.iSubItem = 0;
            lvi.pszText = idBuf;
            SendMessageA(hListPatients, LVM_INSERTITEMA, 0, (LPARAM)&lvi);

            setListViewCell(hListPatients, row, 1, p->personalInfo.name);
            setListViewCell(hListPatients, row, 2, ageBuf);
            setListViewCell(hListPatients, row, 3, p->personalInfo.gender);
            setListViewCell(hListPatients, row, 4, p->personalInfo.bloodGroup);
            setListViewCell(hListPatients, row, 5, p->personalInfo.contact);
            setListViewCell(hListPatients, row, 6, p->medicalInfo.disease);
            setListViewCell(hListPatients, row, 7, p->medicalInfo.treatmentDetails);
            row++;
        }
        curr = curr->next;
    }
    updateHeaderStats();
}

static void refreshQueueTable(void) {
    SendMessageA(hListQueue, LVM_DELETEALLITEMS, 0, 0);

    int row = 0;
    AppointmentNode *curr = apptQueue.front;
    while (curr != NULL) {
        char apptIdBuf[20], pidBuf[20], docBuf[80];
        snprintf(apptIdBuf, sizeof(apptIdBuf), "#%d", curr->info.appointmentId);
        snprintf(pidBuf, sizeof(pidBuf), "%d", curr->info.patientId);
        snprintf(docBuf, sizeof(docBuf), "Dr. %s", curr->info.doctorInfo.doctorName);

        LVITEMA lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = row;
        lvi.iSubItem = 0;
        lvi.pszText = apptIdBuf;
        SendMessageA(hListQueue, LVM_INSERTITEMA, 0, (LPARAM)&lvi);

        setListViewCell(hListQueue, row, 1, pidBuf);
        setListViewCell(hListQueue, row, 2, curr->info.patientName);
        setListViewCell(hListQueue, row, 3, docBuf);
        setListViewCell(hListQueue, row, 4, curr->info.doctorInfo.specialization);
        setListViewCell(hListQueue, row, 5, curr->info.apptDate);
        setListViewCell(hListQueue, row, 6, curr->info.timeSlot);
        setListViewCell(hListQueue, row, 7, curr->info.isEmergency ? "EMERGENCY" : "Normal");
        setListViewCell(hListQueue, row, 8, (row == 0) ? "Next Up" : "Waiting");

        curr = curr->next;
        row++;
    }
    updateHeaderStats();
}

/* ==================== FORM OPERATIONS ==================== */

static void setAutoNextIdInForm(void) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", getNextUniquePatientId());
    SetWindowTextA(hEditPid, buf);
}

static void clearFormFields(void) {
    selectedOriginalId = -1;
    setAutoNextIdInForm();
    SetWindowTextA(hEditName, "");
    SetWindowTextA(hEditAge, "");
    SendMessageA(hComboGender, CB_SETCURSEL, 0, 0);
    SendMessageA(hComboBlood, CB_SETCURSEL, 0, 0);
    SetWindowTextA(hEditContact, "");
    SetWindowTextA(hEditDisease, "");
    SetWindowTextA(hEditTreat, "");
}

static void populateFormFromPatient(const Patient *p) {
    char buf[32];
    selectedOriginalId = p->patientId;

    snprintf(buf, sizeof(buf), "%d", p->patientId);
    SetWindowTextA(hEditPid, buf);
    SetWindowTextA(hEditApptPid, buf); /* Auto-fill Patient ID in Appointment Box too! */

    SetWindowTextA(hEditName, p->personalInfo.name);
    snprintf(buf, sizeof(buf), "%d", p->personalInfo.age);
    SetWindowTextA(hEditAge, buf);

    LRESULT idx = SendMessageA(hComboGender, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)p->personalInfo.gender);
    if (idx != CB_ERR) SendMessageA(hComboGender, CB_SETCURSEL, (WPARAM)idx, 0);

    idx = SendMessageA(hComboBlood, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)p->personalInfo.bloodGroup);
    if (idx != CB_ERR) SendMessageA(hComboBlood, CB_SETCURSEL, (WPARAM)idx, 0);

    SetWindowTextA(hEditContact, p->personalInfo.contact);
    SetWindowTextA(hEditDisease, p->medicalInfo.disease);
    SetWindowTextA(hEditTreat, p->medicalInfo.treatmentDetails);
}

static void showPatientSummaryDialog(const Patient *p) {
    char summary[512];
    snprintf(summary, sizeof(summary),
             "Patient ID        : %d\n"
             "Patient Name      : %s\n"
             "Age / Gender      : %d / %s\n"
             "Blood Group       : %s\n"
             "Contact Number    : %s\n"
             "----------------------------------------\n"
             "Disease / Cond.   : %s\n"
             "Treatment / Notes : %s",
             p->patientId,
             p->personalInfo.name,
             p->personalInfo.age,
             p->personalInfo.gender,
             p->personalInfo.bloodGroup,
             p->personalInfo.contact,
             p->medicalInfo.disease,
             p->medicalInfo.treatmentDetails);
    MessageBoxA(hMainWnd, summary, "Patient Profile Summary", MB_ICONINFORMATION | MB_OK);
}

static int readPatientFromForm(Patient *p) {
    char pidStr[32], ageStr[32];

    GetWindowTextA(hEditPid, pidStr, sizeof(pidStr));
    GetWindowTextA(hEditName, p->personalInfo.name, sizeof(p->personalInfo.name));
    GetWindowTextA(hEditAge, ageStr, sizeof(ageStr));
    GetWindowTextA(hComboGender, p->personalInfo.gender, sizeof(p->personalInfo.gender));
    GetWindowTextA(hComboBlood, p->personalInfo.bloodGroup, sizeof(p->personalInfo.bloodGroup));
    GetWindowTextA(hEditContact, p->personalInfo.contact, sizeof(p->personalInfo.contact));
    GetWindowTextA(hEditDisease, p->medicalInfo.disease, sizeof(p->medicalInfo.disease));
    GetWindowTextA(hEditTreat, p->medicalInfo.treatmentDetails, sizeof(p->medicalInfo.treatmentDetails));

    trimString(p->personalInfo.name);
    trimString(p->personalInfo.contact);
    trimString(p->medicalInfo.disease);
    trimString(p->medicalInfo.treatmentDetails);

    if (!parsePositiveInt(pidStr, &p->patientId)) {
        MessageBoxA(hMainWnd, "Please enter a valid positive numeric Patient ID.", "Validation Error", MB_ICONWARNING | MB_OK);
        return 0;
    }
    if (p->personalInfo.name[0] == '\0') {
        MessageBoxA(hMainWnd, "Patient Name cannot be empty.", "Validation Error", MB_ICONWARNING | MB_OK);
        return 0;
    }
    if (!parsePositiveInt(ageStr, &p->personalInfo.age) || p->personalInfo.age > 130) {
        MessageBoxA(hMainWnd, "Please enter a valid Age (1 - 130).", "Validation Error", MB_ICONWARNING | MB_OK);
        return 0;
    }
    if (p->personalInfo.contact[0] == '\0') {
        MessageBoxA(hMainWnd, "Contact Number cannot be empty.", "Validation Error", MB_ICONWARNING | MB_OK);
        return 0;
    }
    return 1;
}

/* ==================== BUTTON HANDLERS ==================== */

static void onAddPatient(void) {
    Patient p;
    if (!readPatientFromForm(&p)) {
        return;
    }

    /* Strict Duplicate Patient ID Prevention */
    PatientNode *existing = findPatientById(p.patientId);
    if (existing != NULL) {
        char errMsg[200];
        snprintf(errMsg, sizeof(errMsg),
                 "Duplicate Patient ID Blocked!\n\nPatient ID %d is already assigned to '%s'.\nEach patient must have a unique ID.",
                 p.patientId, existing->data.personalInfo.name);
        MessageBoxA(hMainWnd, errMsg, "Duplicate Patient ID", MB_ICONERROR | MB_OK);
        return;
    }

    PatientNode *newNode = (PatientNode *)malloc(sizeof(PatientNode));
    if (newNode == NULL) {
        MessageBoxA(hMainWnd, "Memory allocation failed!", "Error", MB_ICONERROR | MB_OK);
        return;
    }
    newNode->data = p;
    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        PatientNode *curr = head;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = newNode;
    }
    totalPatients++;
    saveRecordsToFile();
    refreshPatientTable(NULL);

    /* Auto-fill newly registered Patient ID into Appointment box for quick booking */
    char pidBuf[20];
    snprintf(pidBuf, sizeof(pidBuf), "%d", p.patientId);
    SetWindowTextA(hEditApptPid, pidBuf);

    clearFormFields();
    MessageBoxA(hMainWnd, "Patient registered and saved successfully!", "Success", MB_ICONINFORMATION | MB_OK);
}

static void onUpdatePatient(void) {
    Patient p;
    if (!readPatientFromForm(&p)) {
        return;
    }

    int targetId = (selectedOriginalId > 0) ? selectedOriginalId : p.patientId;
    PatientNode *node = findPatientById(targetId);
    if (node == NULL) {
        MessageBoxA(hMainWnd, "Patient ID not found! Click a row in the Patient Table first.", "Not Found", MB_ICONWARNING | MB_OK);
        return;
    }

    if (p.patientId != node->data.patientId && findPatientById(p.patientId) != NULL) {
        char errMsg[180];
        snprintf(errMsg, sizeof(errMsg),
                 "Cannot update! Patient ID %d already belongs to another patient.",
                 p.patientId);
        MessageBoxA(hMainWnd, errMsg, "Duplicate Patient ID", MB_ICONERROR | MB_OK);
        return;
    }

    node->data = p;
    selectedOriginalId = p.patientId;
    saveRecordsToFile();
    refreshPatientTable(NULL);
    MessageBoxA(hMainWnd, "Patient record updated successfully!", "Updated", MB_ICONINFORMATION | MB_OK);
}

static void onDeletePatient(void) {
    char pidStr[32];
    int id = 0;
    GetWindowTextA(hEditPid, pidStr, sizeof(pidStr));
    if (!parsePositiveInt(pidStr, &id)) {
        MessageBoxA(hMainWnd, "Select a patient from the table or enter a valid Patient ID to delete.", "Delete Error", MB_ICONWARNING | MB_OK);
        return;
    }

    PatientNode *curr = head;
    PatientNode *prev = NULL;
    while (curr != NULL && curr->data.patientId != id) {
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) {
        MessageBoxA(hMainWnd, "Patient ID not found in records.", "Not Found", MB_ICONWARNING | MB_OK);
        return;
    }

    char confirmMsg[160];
    snprintf(confirmMsg, sizeof(confirmMsg),
             "Delete patient '%s' (ID: %d)?\n(You can restore it using Undo Delete.)",
             curr->data.personalInfo.name, id);
    if (MessageBoxA(hMainWnd, confirmMsg, "Confirm Delete", MB_ICONQUESTION | MB_YESNO) != IDYES) {
        return;
    }

    pushUndoStack(&curr->data);

    if (prev == NULL) {
        head = curr->next;
    } else {
        prev->next = curr->next;
    }
    free(curr);
    totalPatients--;
    saveRecordsToFile();
    refreshPatientTable(NULL);
    clearFormFields();
}

static void onUndoDelete(void) {
    Patient restored;
    if (!popUndoStack(&restored)) {
        MessageBoxA(hMainWnd, "Nothing to undo.", "Undo Stack Empty", MB_ICONINFORMATION | MB_OK);
        return;
    }

    if (findPatientById(restored.patientId) != NULL) {
        restored.patientId = getNextUniquePatientId();
    }

    PatientNode *newNode = (PatientNode *)malloc(sizeof(PatientNode));
    if (newNode == NULL) {
        MessageBoxA(hMainWnd, "Memory allocation failed during Undo!", "Error", MB_ICONERROR | MB_OK);
        return;
    }
    newNode->data = restored;
    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        PatientNode *curr = head;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = newNode;
    }
    totalPatients++;
    saveRecordsToFile();
    refreshPatientTable(NULL);

    char msg[160];
    snprintf(msg, sizeof(msg), "Restored '%s' (ID: %d) from Undo Stack!",
             restored.personalInfo.name, restored.patientId);
    MessageBoxA(hMainWnd, msg, "Undo Successful", MB_ICONINFORMATION | MB_OK);
}

static void onSortPatients(void) {
    if (head == NULL || head->next == NULL) {
        MessageBoxA(hMainWnd, "Need at least 2 patient records to sort.", "Info", MB_ICONINFORMATION | MB_OK);
        return;
    }
    int swapped;
    PatientNode *ptr;
    PatientNode *last = NULL;
    do {
        swapped = 0;
        ptr = head;
        while (ptr->next != last) {
            if (ptr->data.patientId > ptr->next->data.patientId) {
                Patient temp = ptr->data;
                ptr->data = ptr->next->data;
                ptr->next->data = temp;
                swapped = 1;
            }
            ptr = ptr->next;
        }
        last = ptr;
    } while (swapped);

    saveRecordsToFile();
    refreshPatientTable(NULL);
    MessageBoxA(hMainWnd, "Patient records sorted in ascending order by Patient ID (Bubble Sort).", "Sorted", MB_ICONINFORMATION | MB_OK);
}

static void onExportCsv(void) {
    if (head == NULL) {
        MessageBoxA(hMainWnd, "No patient records to export.", "Export CSV", MB_ICONWARNING | MB_OK);
        return;
    }
    FILE *fp = fopen(EXPORT_FILE, "w");
    if (fp == NULL) {
        MessageBoxA(hMainWnd, "Failed to create patients_export.csv!", "Export Error", MB_ICONERROR | MB_OK);
        return;
    }
    fprintf(fp, "Patient ID,Name,Age,Gender,Blood Group,Contact,Disease,Treatment\n");
    PatientNode *curr = head;
    while (curr != NULL) {
        Patient *p = &curr->data;
        fprintf(fp, "%d,\"%s\",%d,\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n",
                p->patientId,
                p->personalInfo.name,
                p->personalInfo.age,
                p->personalInfo.gender,
                p->personalInfo.bloodGroup,
                p->personalInfo.contact,
                p->medicalInfo.disease,
                p->medicalInfo.treatmentDetails);
        curr = curr->next;
    }
    fclose(fp);
    MessageBoxA(hMainWnd, "Exported all patient records to 'patients_export.csv' (Excel ready)!", "Export Successful", MB_ICONINFORMATION | MB_OK);
}

/* Book Appointment with Doctor Details + Calendar Date + Time + Priority */
static void onEnqueueAppointment(void) {
    char pidStr[32], docIdStr[32], docName[60], spec[50];
    char dateStr[20], timeStr[25];
    int pid = 0, docId = 0;

    GetWindowTextA(hEditApptPid, pidStr, sizeof(pidStr));
    GetWindowTextA(hEditDocId, docIdStr, sizeof(docIdStr));
    GetWindowTextA(hEditDocName, docName, sizeof(docName));
    GetWindowTextA(hEditSpec, spec, sizeof(spec));
    getDateFromPicker(hApptDatePicker, dateStr, sizeof(dateStr));
    getTimeFromPicker(hApptTimePicker, timeStr, sizeof(timeStr));

    trimString(docName);
    trimString(spec);

    if (!parsePositiveInt(pidStr, &pid)) {
        MessageBoxA(hMainWnd, "Enter a valid registered Patient ID to book an appointment.", "Validation Error", MB_ICONWARNING | MB_OK);
        return;
    }
    PatientNode *pNode = findPatientById(pid);
    if (pNode == NULL) {
        MessageBoxA(hMainWnd, "Patient ID not found! Please register the patient first.", "Not Registered", MB_ICONERROR | MB_OK);
        return;
    }
    if (!parsePositiveInt(docIdStr, &docId)) {
        MessageBoxA(hMainWnd, "Please enter a valid positive numeric Doctor ID.", "Validation Error", MB_ICONWARNING | MB_OK);
        return;
    }
    if (docName[0] == '\0') {
        MessageBoxA(hMainWnd, "Doctor Name cannot be empty.", "Validation Error", MB_ICONWARNING | MB_OK);
        return;
    }
    if (spec[0] == '\0') {
        strcpy(spec, "General");
    }

    int isEmergency = (SendMessageA(hComboPriority, CB_GETCURSEL, 0, 0) == 1) ? 1 : 0;

    AppointmentNode *newAppt = (AppointmentNode *)malloc(sizeof(AppointmentNode));
    if (newAppt == NULL) {
        MessageBoxA(hMainWnd, "Memory allocation failed.", "Error", MB_ICONERROR | MB_OK);
        return;
    }

    newAppt->info.appointmentId = nextAppointmentId++;
    newAppt->info.patientId = pid;
    strncpy(newAppt->info.patientName, pNode->data.personalInfo.name, sizeof(newAppt->info.patientName) - 1);
    newAppt->info.patientName[sizeof(newAppt->info.patientName) - 1] = '\0';

    newAppt->info.doctorInfo.doctorId = docId;
    strncpy(newAppt->info.doctorInfo.doctorName, docName, sizeof(newAppt->info.doctorInfo.doctorName) - 1);
    newAppt->info.doctorInfo.doctorName[sizeof(newAppt->info.doctorInfo.doctorName) - 1] = '\0';
    strncpy(newAppt->info.doctorInfo.specialization, spec, sizeof(newAppt->info.doctorInfo.specialization) - 1);
    newAppt->info.doctorInfo.specialization[sizeof(newAppt->info.doctorInfo.specialization) - 1] = '\0';

    strncpy(newAppt->info.apptDate, dateStr, sizeof(newAppt->info.apptDate) - 1);
    newAppt->info.apptDate[sizeof(newAppt->info.apptDate) - 1] = '\0';
    strncpy(newAppt->info.timeSlot, timeStr, sizeof(newAppt->info.timeSlot) - 1);
    newAppt->info.timeSlot[sizeof(newAppt->info.timeSlot) - 1] = '\0';
    newAppt->info.isEmergency = isEmergency;
    newAppt->next = NULL;

    /* Priority Queue Insertion: Emergency ahead of Normal, FIFO within same priority */
    if (apptQueue.front == NULL) {
        apptQueue.front = apptQueue.rear = newAppt;
    } else if (isEmergency) {
        if (!apptQueue.front->info.isEmergency) {
            newAppt->next = apptQueue.front;
            apptQueue.front = newAppt;
        } else {
            AppointmentNode *curr = apptQueue.front;
            while (curr->next != NULL && curr->next->info.isEmergency) {
                curr = curr->next;
            }
            newAppt->next = curr->next;
            curr->next = newAppt;
            if (newAppt->next == NULL) {
                apptQueue.rear = newAppt;
            }
        }
    } else {
        apptQueue.rear->next = newAppt;
        apptQueue.rear = newAppt;
    }

    apptQueue.count++;
    saveAppointmentsToFile();
    refreshQueueTable();
}

static void onDequeueAppointment(void) {
    if (apptQueue.front == NULL) {
        MessageBoxA(hMainWnd, "The appointment queue is currently empty.", "Queue Empty", MB_ICONINFORMATION | MB_OK);
        return;
    }
    AppointmentNode *temp = apptQueue.front;
    char msg[360];
    snprintf(msg, sizeof(msg),
             "Now Serving Appointment #%d [%s]\n\n"
             "Patient        : %s (ID: %d)\n"
             "Doctor         : Dr. %s (ID: %d)\n"
             "Specialization : %s\n"
             "Date & Time    : %s at %s",
             temp->info.appointmentId,
             temp->info.isEmergency ? "EMERGENCY" : "Normal",
             temp->info.patientName,
             temp->info.patientId,
             temp->info.doctorInfo.doctorName,
             temp->info.doctorInfo.doctorId,
             temp->info.doctorInfo.specialization,
             temp->info.apptDate,
             temp->info.timeSlot);

    apptQueue.front = apptQueue.front->next;
    if (apptQueue.front == NULL) {
        apptQueue.rear = NULL;
    }
    free(temp);
    apptQueue.count--;
    saveAppointmentsToFile();
    refreshQueueTable();
    MessageBoxA(hMainWnd, msg, "Serving Next Patient", MB_ICONINFORMATION | MB_OK);
}

/* ==================== UI CREATION HELPERS ==================== */

static HWND createLabel(HWND parent, const char *text, int x, int y, int w, int h, HFONT font) {
    HWND hw = CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
                              x, y, w, h, parent, NULL, GetModuleHandleA(NULL), NULL);
    SendMessageA(hw, WM_SETFONT, (WPARAM)font, TRUE);
    return hw;
}

static HWND createEdit(HWND parent, int id, int x, int y, int w, int h, DWORD extraStyle) {
    HWND hw = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | extraStyle,
                              x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(hw, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    return hw;
}

static HWND createButton(HWND parent, int id, const char *text, int x, int y, int w, int h) {
    HWND hw = CreateWindowExA(0, "BUTTON", text,
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                              x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(hw, WM_SETFONT, (WPARAM)hFontBold, TRUE);
    return hw;
}

static void buildDashboardControls(HWND hwnd) {
    HINSTANCE hInst = GetModuleHandleA(NULL);

    /* =====================================================================
     * TOP LEFT: PATIENT REGISTRATION FORM
     * ===================================================================== */
    HWND hGrpPatient = CreateWindowExA(0, "BUTTON", " 1. Patient Registration ",
                                       WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                       16, 74, 382, 360, hwnd, NULL, hInst, NULL);
    SendMessageA(hGrpPatient, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    int lx = 30, ex = 132, ew = 250, y = 100, step = 33;

    createLabel(hwnd, "Patient ID*:", lx, y + 3, 98, 20, hFontBold);
    hEditPid = createEdit(hwnd, IDC_EDIT_PID, ex, y, 160, 24, ES_NUMBER);
    createButton(hwnd, IDC_BTN_AUTOID, "Auto ID", ex + 166, y - 1, 84, 26);
    y += step;

    createLabel(hwnd, "Patient Name:", lx, y + 3, 98, 20, hFontNormal);
    hEditName = createEdit(hwnd, IDC_EDIT_NAME, ex, y, ew, 24, 0);
    y += step;

    createLabel(hwnd, "Age:", lx, y + 3, 98, 20, hFontNormal);
    hEditAge = createEdit(hwnd, IDC_EDIT_AGE, ex, y, 56, 24, ES_NUMBER);

    createLabel(hwnd, "Gender:", ex + 64, y + 3, 50, 20, hFontNormal);
    hComboGender = CreateWindowExA(0, "COMBOBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                   ex + 116, y, 134, 120, hwnd, (HMENU)(INT_PTR)IDC_COMBO_GENDER, hInst, NULL);
    SendMessageA(hComboGender, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hComboGender, CB_ADDSTRING, 0, (LPARAM)"Male");
    SendMessageA(hComboGender, CB_ADDSTRING, 0, (LPARAM)"Female");
    SendMessageA(hComboGender, CB_ADDSTRING, 0, (LPARAM)"Other");
    SendMessageA(hComboGender, CB_SETCURSEL, 0, 0);
    y += step;

    createLabel(hwnd, "Contact No:", lx, y + 3, 98, 20, hFontNormal);
    hEditContact = createEdit(hwnd, IDC_EDIT_CONTACT, ex, y, 130, 24, 0);

    createLabel(hwnd, "Blood:", ex + 136, y + 3, 44, 20, hFontNormal);
    hComboBlood = CreateWindowExA(0, "COMBOBOX", "",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                  ex + 182, y, 68, 180, hwnd, (HMENU)(INT_PTR)IDC_COMBO_BLOOD, hInst, NULL);
    SendMessageA(hComboBlood, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    const char *bloodGroups[] = {"O+", "O-", "A+", "A-", "B+", "B-", "AB+", "AB-"};
    for (int i = 0; i < 8; i++) {
        SendMessageA(hComboBlood, CB_ADDSTRING, 0, (LPARAM)bloodGroups[i]);
    }
    SendMessageA(hComboBlood, CB_SETCURSEL, 0, 0);
    y += step;

    createLabel(hwnd, "Disease:", lx, y + 3, 98, 20, hFontNormal);
    hEditDisease = createEdit(hwnd, IDC_EDIT_DISEASE, ex, y, ew, 24, 0);
    y += step;

    createLabel(hwnd, "Treatment:", lx, y + 3, 98, 20, hFontNormal);
    hEditTreat = createEdit(hwnd, IDC_EDIT_TREAT, ex, y, ew, 24, 0);
    y += step + 6;

    createButton(hwnd, IDC_BTN_ADD,    "Add Patient",    30,  y, 172, 32);
    createButton(hwnd, IDC_BTN_UPDATE, "Update Record",  210, y, 172, 32);
    y += 38;
    createButton(hwnd, IDC_BTN_DELETE, "Delete Record",  30,  y, 172, 32);
    hBtnUndo = createButton(hwnd, IDC_BTN_UNDO, "Undo Delete (0)", 210, y, 172, 32);
    EnableWindow(hBtnUndo, FALSE);
    y += 38;
    createButton(hwnd, IDC_BTN_CLEAR,  "Clear Form / New Entry", 30, y, 352, 28);

    /* =====================================================================
     * BOTTOM LEFT: BOOK APPOINTMENT & DOCTOR DETAILS
     * ===================================================================== */
    HWND hGrpAppt = CreateWindowExA(0, "BUTTON", " 2. Book Appointment & Doctor Details ",
                                    WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                    16, 446, 382, 266, hwnd, NULL, hInst, NULL);
    SendMessageA(hGrpAppt, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    y = 472;
    createLabel(hwnd, "Patient ID*:", lx, y + 3, 98, 20, hFontBold);
    hEditApptPid = createEdit(hwnd, IDC_EDIT_APPT_PID, ex, y, 80, 24, ES_NUMBER);

    createLabel(hwnd, "Priority:", ex + 88, y + 3, 52, 20, hFontNormal);
    hComboPriority = CreateWindowExA(0, "COMBOBOX", "",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                     ex + 142, y, 108, 100, hwnd, (HMENU)(INT_PTR)IDC_COMBO_PRIORITY, hInst, NULL);
    SendMessageA(hComboPriority, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hComboPriority, CB_ADDSTRING, 0, (LPARAM)"Normal");
    SendMessageA(hComboPriority, CB_ADDSTRING, 0, (LPARAM)"Emergency");
    SendMessageA(hComboPriority, CB_SETCURSEL, 0, 0);
    y += step;

    createLabel(hwnd, "Doctor ID:", lx, y + 3, 98, 20, hFontNormal);
    hEditDocId = createEdit(hwnd, IDC_EDIT_DOCID, ex, y, ew, 24, ES_NUMBER);
    y += step;

    createLabel(hwnd, "Doctor Name:", lx, y + 3, 98, 20, hFontNormal);
    hEditDocName = createEdit(hwnd, IDC_EDIT_DOCNAME, ex, y, ew, 24, 0);
    y += step;

    createLabel(hwnd, "Specialization:", lx, y + 3, 98, 20, hFontNormal);
    hEditSpec = createEdit(hwnd, IDC_EDIT_SPEC, ex, y, ew, 24, 0);
    y += step;

    /* Calendar Date Picker + Time Picker */
    createLabel(hwnd, "Date & Time:", lx, y + 3, 98, 20, hFontNormal);
    hApptDatePicker = CreateWindowExA(0, DATETIMEPICK_CLASSA, "",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | DTS_SHORTDATEFORMAT,
                                      ex, y, 136, 25, hwnd, (HMENU)(INT_PTR)IDC_APPT_DATE, hInst, NULL);
    SendMessageA(hApptDatePicker, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hApptDatePicker, DTM_SETFORMATA, 0, (LPARAM)"dd-MM-yyyy");

    hApptTimePicker = CreateWindowExA(0, DATETIMEPICK_CLASSA, "",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | DTS_TIMEFORMAT | DTS_UPDOWN,
                                      ex + 142, y, 108, 25, hwnd, (HMENU)(INT_PTR)IDC_APPT_TIME, hInst, NULL);
    SendMessageA(hApptTimePicker, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hApptTimePicker, DTM_SETFORMATA, 0, (LPARAM)"hh:mm tt");
    y += step + 10;

    createButton(hwnd, IDC_BTN_ENQUEUE, "Book Appointment",    30,  y, 172, 34);
    createButton(hwnd, IDC_BTN_DEQUEUE, "Serve Next (Dequeue)", 210, y, 172, 34);

    /* =====================================================================
     * TOP RIGHT: PATIENT RECORDS TABLE (Singly Linked List)
     * ===================================================================== */
    HWND hGrpTable = CreateWindowExA(0, "BUTTON", " Patient Records Directory (Singly Linked List) ",
                                     WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                     410, 74, 748, 360, hwnd, NULL, hInst, NULL);
    SendMessageA(hGrpTable, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    createLabel(hwnd, "Search:", 424, 101, 50, 20, hFontNormal);
    hEditSearch = createEdit(hwnd, IDC_EDIT_SEARCH, 476, 98, 224, 24, 0);
    createButton(hwnd, IDC_BTN_SEARCH,  "Search",     708, 97, 78,  26);
    createButton(hwnd, IDC_BTN_SHOWALL, "Show All",   792, 97, 84,  26);
    createButton(hwnd, IDC_BTN_SORT,    "Sort by ID", 882, 97, 122, 26);
    createButton(hwnd, IDC_BTN_EXPORT,  "Export CSV", 1010, 97, 134, 26);

    hListPatients = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                                    WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                    424, 132, 720, 288, hwnd, (HMENU)(INT_PTR)IDC_LIST_PATIENTS, hInst, NULL);
    SendMessageA(hListPatients, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hListPatients, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    addListViewColumn(hListPatients, 0, "ID",           48);
    addListViewColumn(hListPatients, 1, "Patient Name", 130);
    addListViewColumn(hListPatients, 2, "Age",          38);
    addListViewColumn(hListPatients, 3, "Gender",       58);
    addListViewColumn(hListPatients, 4, "Blood",        48);
    addListViewColumn(hListPatients, 5, "Contact",      96);
    addListViewColumn(hListPatients, 6, "Disease",      118);
    addListViewColumn(hListPatients, 7, "Treatment",    178);

    /* =====================================================================
     * BOTTOM RIGHT: LIVE APPOINTMENT QUEUE (Priority + FIFO)
     * ===================================================================== */
    HWND hGrpQueue = CreateWindowExA(0, "BUTTON", " Upcoming Appointments Queue (Emergency Priority + FIFO) ",
                                     WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
                                     410, 446, 748, 266, hwnd, NULL, hInst, NULL);
    SendMessageA(hGrpQueue, WM_SETFONT, (WPARAM)hFontBold, TRUE);

    hListQueue = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                                 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                                 424, 474, 720, 224, hwnd, (HMENU)(INT_PTR)IDC_LIST_QUEUE, hInst, NULL);
    SendMessageA(hListQueue, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
    SendMessageA(hListQueue, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    addListViewColumn(hListQueue, 0, "Appt ID",        62);
    addListViewColumn(hListQueue, 1, "Pat. ID",        54);
    addListViewColumn(hListQueue, 2, "Patient Name",   118);
    addListViewColumn(hListQueue, 3, "Doctor",         112);
    addListViewColumn(hListQueue, 4, "Specialization", 98);
    addListViewColumn(hListQueue, 5, "Date",           78);
    addListViewColumn(hListQueue, 6, "Time",           68);
    addListViewColumn(hListQueue, 7, "Priority",       72);
    addListViewColumn(hListQueue, 8, "Status",         54);
}

/* ==================== WINDOW PROCEDURE ==================== */

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            hMainWnd = hwnd;
            hFontNormal = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            hFontBold = CreateFontA(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            hFontTitle = CreateFontA(23, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            hBrushBg = CreateSolidBrush(RGB(244, 247, 250));

            buildDashboardControls(hwnd);
            loadRecordsFromFile();
            loadAppointmentsFromFile();
            setAutoNextIdInForm();
            refreshPatientTable(NULL);
            refreshQueueTable();
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            /* Top Navy Header Banner */
            RECT rcHeader = {0, 0, 1180, 62};
            HBRUSH hNavy = CreateSolidBrush(RGB(27, 54, 93));
            FillRect(hdc, &rcHeader, hNavy);
            DeleteObject(hNavy);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            HFONT oldFont = (HFONT)SelectObject(hdc, hFontTitle);
            RECT rcTitle = {20, 12, 700, 50};
            DrawTextA(hdc, "Hospital Patient Record System — DSA Dashboard", -1, &rcTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            /* Live Stats on Right Side of Header */
            SelectObject(hdc, hFontBold);
            char statsBuf[160];
            snprintf(statsBuf, sizeof(statsBuf), "Patients: %d   |   Appointments: %d   |   Undo Stack: %d",
                     totalPatients, apptQueue.count, undoCount);
            RECT rcStats = {680, 12, 1156, 50};
            DrawTextA(hdc, statsBuf, -1, &rcStats, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            SelectObject(hdc, oldFont);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdcStatic = (HDC)wParam;
            SetBkMode(hdcStatic, TRANSPARENT);
            SetTextColor(hdcStatic, RGB(31, 41, 51));
            return (LRESULT)hBrushBg;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case IDC_BTN_AUTOID:  setAutoNextIdInForm(); break;
                case IDC_BTN_ADD:     onAddPatient(); break;
                case IDC_BTN_UPDATE:  onUpdatePatient(); break;
                case IDC_BTN_DELETE:  onDeletePatient(); break;
                case IDC_BTN_UNDO:    onUndoDelete(); break;
                case IDC_BTN_CLEAR:   clearFormFields(); break;
                case IDC_BTN_SEARCH: {
                    char q[64];
                    GetWindowTextA(hEditSearch, q, sizeof(q));
                    refreshPatientTable(q);
                    break;
                }
                case IDC_BTN_SHOWALL:
                    SetWindowTextA(hEditSearch, "");
                    refreshPatientTable(NULL);
                    break;
                case IDC_BTN_SORT:    onSortPatients(); break;
                case IDC_BTN_EXPORT:  onExportCsv(); break;
                case IDC_BTN_ENQUEUE: onEnqueueAppointment(); break;
                case IDC_BTN_DEQUEUE: onDequeueAppointment(); break;
                default: break;
            }
            return 0;
        }

        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->hwndFrom == hListPatients && (nm->code == NM_CLICK || nm->code == NM_DBLCLK)) {
                LPNMITEMACTIVATE pItem = (LPNMITEMACTIVATE)lParam;
                if (pItem->iItem >= 0) {
                    char idText[32] = "";
                    LVITEMA lvi;
                    ZeroMemory(&lvi, sizeof(lvi));
                    lvi.iSubItem = 0;
                    lvi.pszText = idText;
                    lvi.cchTextMax = sizeof(idText);
                    SendMessageA(hListPatients, LVM_GETITEMTEXTA, (WPARAM)pItem->iItem, (LPARAM)&lvi);

                    int pid = atoi(idText);
                    PatientNode *node = findPatientById(pid);
                    if (node != NULL) {
                        populateFormFromPatient(&node->data);
                        if (nm->code == NM_DBLCLK) {
                            showPatientSummaryDialog(&node->data);
                        }
                    }
                }
            }
            return 0;
        }

        case WM_DESTROY:
            saveRecordsToFile();
            saveAppointmentsToFile();
            freeAllMemory();
            if (hFontNormal) DeleteObject(hFontNormal);
            if (hFontBold)   DeleteObject(hFontBold);
            if (hFontTitle)  DeleteObject(hFontTitle);
            if (hBrushBg)    DeleteObject(hBrushBg);
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

/* ==================== ENTRY POINT ==================== */

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_DATE_CLASSES;
    InitCommonControlsEx(&icc);

    WNDCLASSEXA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(244, 247, 250));
    wc.lpszClassName = "HospitalDashboardV3Class";

    if (!RegisterClassExA(&wc)) {
        MessageBoxA(NULL, "Window Registration Failed!", "Error", MB_ICONERROR | MB_OK);
        return 1;
    }

    int winW = 1180, winH = 762;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenW - winW) / 2;
    int posY = (screenH - winH) / 2;
    if (posX < 0) posX = 0;
    if (posY < 0) posY = 0;

    HWND hwnd = CreateWindowExA(
        0,
        "HospitalDashboardV3Class",
        "Hospital Patient Record System v3.0 — DSA in C (BBIT)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) {
        MessageBoxA(NULL, "Window Creation Failed!", "Error", MB_ICONERROR | MB_OK);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}

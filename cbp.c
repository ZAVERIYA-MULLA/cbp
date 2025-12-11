#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- 1. Structures and Definitions ---

// Structure to hold patient information
typedef struct PatientRecord {
    int patientID;
    char name[50];
    char vaccineType[20]; // e.g., "Moderna", "Pfizer"
    int doseNumber;      // 0 (Waiting for 1st dose), 1 (Waiting for 2nd dose), 2 (Complete)
    char status[15];     // "WAITING" or "VACCINATED"
} PatientRecord;

// Node structure for the Linked List Queue
typedef struct Node {
    PatientRecord patient;
    struct Node* next;
} Node;

// Queue structure (holds front and rear pointers)
typedef struct Queue {
    Node* front;
    Node* rear;
} Queue;

// Global file name for persistence
#define FILENAME "vaccination_records.csv"

// --- 2. Queue Operations ---

// Function to initialize the queue
void initQueue(Queue* q) {
    q->front = NULL;
    q->rear = NULL;
}

// Function to check if the queue is empty
int isEmpty(Queue* q) {
    return (q->front == NULL);
}

// Function to add a patient to the rear of the queue (enqueue)
void enqueue(Queue* q, PatientRecord newPatient) {
    // Create a new node
    Node* newNode = (Node*)malloc(sizeof(Node));
    if (newNode == NULL) {
        printf("Error: Memory allocation failed for new patient.\n");
        return;
    }

    // Copy the patient data to the new node
    newNode->patient = newPatient;
    newNode->next = NULL;

    // If the queue is empty, the new node is both front and rear
    if (isEmpty(q)) {
        q->front = newNode;
        q->rear = newNode;
    } else {
        // Otherwise, add the new node after the current rear and update rear
        q->rear->next = newNode;
        q->rear = newNode;
    }
    printf("\n[Queue] Patient %s (ID: %d) added to the waiting list.\n", newPatient.name, newPatient.patientID);
}

// Function to remove a patient from the front of the queue (dequeue)
PatientRecord dequeue(Queue* q) {
    PatientRecord dummy = {0, "", "", 0, ""}; // Dummy record for error return

    if (isEmpty(q)) {
        printf("\n[Queue] The vaccination queue is empty. No patients waiting.\n");
        return dummy;
    }

    // Store the front node and its data
    Node* temp = q->front;
    PatientRecord vaccinatedPatient = temp->patient;

    // Move the front pointer to the next node
    q->front = q->front->next;

    // If front becomes NULL, the queue is now empty, so rear must also be NULL
    if (q->front == NULL) {
        q->rear = NULL;
    }

    // Free the memory of the dequeued node
    free(temp);

    return vaccinatedPatient;
}



// --- 3. File Handling Operations ---

// Function to save the vaccination record to the file (appends to the file)
void saveRecord(PatientRecord p) {
    FILE* fp = fopen(FILENAME, "a"); // 'a' for append mode
    if (fp == NULL) {
        printf("Error: Could not open file %s for writing.\n", FILENAME);
        return;
    }

    // Format: ID,Name,VaccineType,DoseNumber,Status
    fprintf(fp, "%d,%s,%s,%d,%s\n",
            p.patientID, p.name, p.vaccineType, p.doseNumber, p.status);

    fclose(fp);
}

// Function to load WAITING patients from the file into the queue
int loadQueueFromFile(Queue* q) {
    FILE* fp = fopen(FILENAME, "r"); // 'r' for read mode
    if (fp == NULL) {
        printf("Info: No existing record file (%s) found. Starting fresh.\n", FILENAME);
        return 0; // Return 0 patients loaded
    }

    char line[200];
    int count = 0;

    // Read lines until end of file
    while (fgets(line, sizeof(line), fp)) {
        // Use strtok to parse the CSV line
        PatientRecord p;
        char* token;

        // 1. Patient ID
        token = strtok(line, ",");
        if (token) p.patientID = atoi(token);

        // 2. Name
        token = strtok(NULL, ",");
        if (token) strncpy(p.name, token, sizeof(p.name) - 1);

        // 3. Vaccine Type
        token = strtok(NULL, ",");
        if (token) strncpy(p.vaccineType, token, sizeof(p.vaccineType) - 1);

        // 4. Dose Number
        token = strtok(NULL, ",");
        if (token) p.doseNumber = atoi(token);

        // 5. Status (This is the critical part: check if patient is still waiting)
        token = strtok(NULL, "\n"); // Use '\n' as the last delimiter
        if (token) {
            // Trim potential whitespace/newline from the status
            size_t len = strlen(token);
            if (len > 0 && token[len - 1] == '\r') token[len - 1] = '\0'; // Handle Windows line endings
            strncpy(p.status, token, sizeof(p.status) - 1);
        }

        // Only enqueue the patient if their status is WAITING
        if (strcmp(p.status, "WAITING") == 0) {
            enqueue(q, p);
            count++;
        }
    }

    fclose(fp);
    return count;
}


// --- 4. Main Logic and Menu ---

void displayMenu() {
    printf("\n\n=== HealthCamp Vaccination Drive System ===\n");
    printf("1. Register New Patient (Add to Queue)\n");
    printf("2. Vaccinate Next Patient (Dequeue)\n");
    printf("3. Display Current Waiting Queue\n");
    printf("4. Exit and Save All Records\n");
    printf("-------------------------------------------\n");
    printf("Enter your choice: ");
}

// Function to simulate the vaccination process
void vaccinatePatient(Queue* q) {
    PatientRecord p = dequeue(q);
    if (p.patientID == 0) {
        return; // Queue was empty
    }

    printf("\n--- VACCINATION PROCESS ---\n");
    printf("Patient ID: %d\n", p.patientID);
    printf("Name: %s\n", p.name);
    printf("Current Dose: %d\n", p.doseNumber);

    // Update the record
    p.doseNumber++;
    printf("Enter Vaccine Type given (e.g., Pfizer, Covaxin): ");
    scanf("%19s", p.vaccineType);

    if (p.doseNumber >= 2) {
        // Assume 2 doses for full vaccination
        strcpy(p.status, "VACCINATED");
        printf(">>> %s is now FULLY VACCINATED (Dose %d).\n", p.name, p.doseNumber);
    } else {
        // Patient is vaccinated but may need another dose later
        strcpy(p.status, "VACCINATED");
        printf(">>> %s received Dose %d. Record saved.\n", p.name, p.doseNumber);
    }

    // Save the final, updated record to the file
    saveRecord(p);
}

// Function to add a new patient record
void registerPatient(Queue* q) {
    PatientRecord p;

    printf("\n--- NEW PATIENT REGISTRATION ---\n");

    // Simple auto-incrementing ID (requires manual tracking/management)
    // For simplicity, let's use a random large ID and hope for no collision.
    // In a real system, you'd load the max ID from the file.
    p.patientID = 1000 + (rand() % 9000);

    printf("Enter Patient Name: ");
    scanf(" %49[^\n]", p.name); // Read name with spaces

    // Initialize the record for the first time
    strcpy(p.vaccineType, "N/A");
    p.doseNumber = 0;
    strcpy(p.status, "WAITING"); // Set status to WAITING

    // Enqueue the new patient
    enqueue(q, p);
    
    // Save the initial WAITING record to the file
    saveRecord(p);
}

void displayQueue(Queue* q) {
    if (isEmpty(q)) {
        printf("\n[Display] No patients currently waiting in the queue.\n");
        return;
    }

    printf("\n--- CURRENT WAITING QUEUE ---\n");
    printf("%-10s | %-30s | %-10s | %-5s\n", "ID", "Name", "Dose #", "Status");
    printf("----------------------------------------------------------\n");

    Node* current = q->front;
    int position = 1;
    while (current != NULL) {
        printf("%-2d. %-7d | %-30s | %-10d | %-5s\n",
               position,
               current->patient.patientID,
               current->patient.name,
               current->patient.doseNumber,
               current->patient.status);
        current = current->next;
        position++;
    }
    printf("----------------------------------------------------------\n");
}

int main() {
    Queue patientQueue;
    initQueue(&patientQueue);

    // Load existing waiting records from the file at startup
    int loadedCount = loadQueueFromFile(&patientQueue);
    printf("\n[SYSTEM] Successfully loaded %d patient(s) into the queue from %s.\n", loadedCount, FILENAME);

    int choice;
    do {
        displayMenu();
        if (scanf("%d", &choice) != 1) {
            // Handle non-integer input
            while (getchar() != '\n');
            choice = 0;
        }

        switch (choice) {
            case 1:
                registerPatient(&patientQueue);
                break;
            case 2:
                vaccinatePatient(&patientQueue);
                break;
            case 3:
                displayQueue(&patientQueue);
                break;
            case 4:
                printf("\nExiting HealthCamp System. All records saved to %s.\n", FILENAME);
                // Note: The file logic is append-only. To truly update the file 
                // and remove WAITING records, a complete file rewrite would be needed 
                // in a more complex system. This example uses append for simplicity.
                break;
            default:
                printf("\nInvalid choice. Please enter a number between 1 and 4.\n");
        }
    } while (choice != 4);

    return 0;
}
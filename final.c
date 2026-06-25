#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <ctype.h>

#define RED "\033[1;31m"
#define GREEN "\033[1;32m"
#define YELLOW "\033[1;33m"
#define BLUE "\033[1;34m"
#define ORANGE "\033[38;5;214m"
#define CYAN "\033[1;36m"
#define RESET "\033[0m"

// Struct to store individual timestamps
struct timest {
    time_t exit;
    time_t entry;
    struct timest *next;
};

// Struct to store student details
struct student {
    char name[100];
    char roll[50];
    struct timest *time_head; // Linked list of time entries
};

// Struct for the linked list of students
struct node {
    struct student s;
    struct node *link;
};

// Function declarations
void clear_console();
void show_logs();
void add_log(const char *message);
void append(struct node **head, struct student newst);
void add_exit_time(struct student *s);
void add_entry_time(struct student *s);
void hist(struct student *s);
void writeToFile(struct node *head, const char *filename);
void loadFromFile(struct node **head, const char *filename);
void post_login(struct student *s);
void reg(struct node **head);
void delete_user(struct node **head, const char *roll_no);
int is_roll_exists(struct node *head, const char *roll);
struct student *find_student_by_roll(struct node *head, const char *roll);
void search_by_date(struct node *head, int day, int month);
void fpage(struct node **head);

void no_of_students(struct node *head) {
    int x=0;
    struct node *temp = head;
    while (temp != NULL) {
        temp = temp->link;
        x++;
    }
    printf(GREEN "Number of students registered is : %d\n" RESET,x);
}

void display_students(struct node *head) {
    if (head == NULL) {
        printf(RED "No students registered yet.\n" RESET);
        return;
    }

    printf(BLUE "+=============================================+\n" RESET);
    printf(YELLOW "|" RESET YELLOW "       List of Registered Students" RESET YELLOW"           |\n" RESET);
    printf(BLUE "+=============================================+\n" RESET);
    printf(GREEN "| %-25s | %-15s |\n", "Name", "Roll Number");
    printf(ORANGE "|---------------------------|-----------------|\n" RESET);

    struct node *temp = head;
    //printf(BLUE "\n--- List of Registered Students ---\n" RESET);
    while (temp != NULL) {
        printf(ORANGE "| " RESET "%-25s" ORANGE " | " RESET  "%-15s" ORANGE " |\n" RESET, temp->s.name, temp->s.roll);
        temp = temp->link;
    }
    printf(BLUE "+=============================================+\n" RESET);
}

// Clear screen for Linux/Windows
void clear_console() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Display activity logs
void show_logs() {
    FILE *file = fopen("activity.log", "r");
    if (file == NULL) {
        printf("No logs found.\n");
        return;
    }

    char buffer[256];
    printf("\n---- Activity Logs ----\n");
    while (fgets(buffer, sizeof(buffer), file)) {
        printf("%s", buffer);
    }
    fclose(file);
    printf("\n-----------------------\n");
}

// Append new student to linked list
void append(struct node **head, struct student newst) {
    struct node *temp = (struct node *)malloc(sizeof(struct node));
    temp->s = newst;
    temp->link = NULL;

    if (*head == NULL) {
        *head = temp;
    } else {
        struct node *ptr = *head;
        while (ptr->link) {
            ptr = ptr->link;
        }
        ptr->link = temp;
    }
}

// Add logs to activity.log
void add_log(const char *message) {
    FILE *log_file = fopen("activity.log", "a");
    if (log_file == NULL) {
        printf(RED "Error: Unable to open log file.\n" RESET);
        return;
    }
    time_t now = time(NULL);
    fprintf(log_file, "[%s] %s\n", ctime(&now), message);
    fclose(log_file);
}

// Add an exit time for a student
void add_exit_time(struct student *s) {
    struct timest *time_ptr = s->time_head;
    while (time_ptr) {
        if (time_ptr->entry == 0) {
            printf("An exit time is already recorded for %s.\n", s->name);
            return;
        }
        time_ptr = time_ptr->next;
    }

    struct timest *new_time = (struct timest *)malloc(sizeof(struct timest));
    new_time->exit = time(NULL);
    new_time->entry = 0;
    new_time->next = NULL;

    if (s->time_head == NULL) {
        s->time_head = new_time;
    } else {
        time_ptr = s->time_head;
        while (time_ptr->next) {
            time_ptr = time_ptr->next;
        }
        time_ptr->next = new_time;
    }

    printf("exit time recorded for %s at %s", s->name, ctime(&new_time->exit));
    char log_message[200];
    snprintf(log_message, sizeof(log_message), "exit recorded for student: %s", s->name);
    add_log(log_message);
}

// Add an entry time for a student
void add_entry_time(struct student *s) {
    struct timest *time_ptr = s->time_head;
    while (time_ptr != NULL && time_ptr->next != NULL) {
        time_ptr = time_ptr->next;
    }

    if (time_ptr == NULL || time_ptr->entry != 0) {
        printf("No active exit found for student %s.\n", s->name);
        return;
    }

    time_ptr->entry = time(NULL);
    printf("entry time recorded for %s at %s", s->name, ctime(&time_ptr->entry));
}

// Display history of entries and exits for a student
void hist(struct student *s) {
    struct timest *time_ptr = s->time_head;

    printf(BLUE "+=================================================================+\n" RESET);
    printf(YELLOW "                          History for %s                        \n" RESET, s->name);
    printf(BLUE "+=================================================================+\n" RESET);

    if (time_ptr == NULL) {
        printf(RED "No history recorded yet.\n" RESET);
    } else {
        printf(GREEN "| %-30s | %-30s |\n", "Exit Time", "Entry Time");
        printf(GREEN "|--------------------------------|--------------------------------|\n" RESET);
        while (time_ptr != NULL) {
            char exit_time[30], entry_time[30];
            char center_exit[31], center_entry[31];
            
            // Copy and trim ctime() output for Exit Time
            strncpy(exit_time, ctime(&time_ptr->exit), 29);
            exit_time[24] = '\0'; // Remove newline character
            
            // Copy and trim ctime() output for Entry Time if recorded
            if (time_ptr->entry != 0) {
                strncpy(entry_time, ctime(&time_ptr->entry), 29);
                entry_time[24] = '\0'; // Remove newline character
            } else {
                snprintf(entry_time, sizeof(entry_time), "Not Recorded");
            }

            int exit_pad = (30 - strlen(exit_time)) / 2;
            snprintf(center_exit, sizeof(center_exit), "%*s%s%*s",
                    exit_pad, "", exit_time, 30 - strlen(exit_time) - exit_pad, "");
            
            int entry_pad = (30 - strlen(entry_time)) / 2;
            snprintf(center_entry, sizeof(center_entry), "%*s%s%*s",
                    entry_pad, "", entry_time, 30 - strlen(entry_time) - entry_pad, "");
            
            // Print formatted row
            printf("| %-30s | %-30s |\n", center_exit, center_entry);
            time_ptr = time_ptr->next;
        }
    }
    printf(BLUE "+=================================================================+\n" RESET);
}

// Save data to login.txt
void writeToFile(struct node *head, const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        printf(RED "Error: Unable to open file for writing.\n" RESET);
        add_log("Failed to save data to login.txt");
        return;
    }

    struct node *temp = head;
    while (temp != NULL) {
        fprintf(file, "%s %s", temp->s.name, temp->s.roll);
        struct timest *time_ptr = temp->s.time_head;
        while (time_ptr != NULL) {
            fprintf(file, " %ld:%ld", time_ptr->exit, time_ptr->entry);
            time_ptr = time_ptr->next;
        }
        fprintf(file, " .\n");
        temp = temp->link;
    }

    fclose(file);
    printf("Data saved successfully to %s.\n", filename);
    add_log("Data saved to login.txt");
}

// Load data from login.txt
void loadFromFile(struct node **head, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("No previous data found. Starting fresh.\n");
        add_log("No previous data found. Started fresh.");
        return;
    }

    while (!feof(file)) {
        struct student temp_student;
        temp_student.time_head = NULL;
        struct timest *last_time = NULL;

        if (fscanf(file, "%s %s", temp_student.name, temp_student.roll) != 2) break;

        char buffer[100];
        while (fscanf(file, "%s", buffer) == 1) {
            if (strcmp(buffer, ".") == 0) break;

            long exit, entry;
            if (sscanf(buffer, "%ld:%ld", &exit, &entry) == 2 && exit > 0) {
                struct timest *new_time = (struct timest *)malloc(sizeof(struct timest));
                new_time->exit = exit;
                new_time->entry = entry;
                new_time->next = NULL;

                if (temp_student.time_head == NULL) {
                    temp_student.time_head = new_time;
                } else {
                    last_time->next = new_time;
                }
                last_time = new_time;
            }
        }

        append(head, temp_student);
    }

    fclose(file);
    printf("Data loaded successfully from %s.\n", filename);
    add_log("Data loaded from login.txt");
}
// Find a student by roll number
struct student *find_student_by_roll(struct node *head, const char *roll) {
    while (head != NULL) {
        if (strcmp(head->s.roll, roll) == 0) {
            return &head->s;
        }
        head = head->link;
    }
    return NULL;
}

// Register a new user
void reg(struct node **head) {
    struct student new_student;
    printf(YELLOW "Enter name: " RESET);
    scanf("%s", new_student.name);
    printf(YELLOW "Enter roll number: " RESET);
    scanf("%s", new_student.roll);

    if (is_roll_exists(*head, new_student.roll)) {
        printf(RED "Error: Roll number already exists.\n" RESET);
        return;
    }

    new_student.time_head = NULL;
    append(head, new_student);
    printf(CYAN "User registered successfully.\n" RESET);

    char log_message[200];
    snprintf(log_message, sizeof(log_message), "New user registered: %s (%s)", new_student.name, new_student.roll);
    add_log(log_message);
}

// Check if a roll number exists in the list
int is_roll_exists(struct node *head, const char *roll) {
    while (head != NULL) {
        if (strcmp(head->s.roll, roll) == 0) {
            return 1;
        }
        head = head->link;
    }
    return 0;
}

// Delete a user by roll number
void delete_user(struct node **head, const char *roll_no) {
    struct node *temp = *head, *prev = NULL;

    while (temp != NULL && strcmp(temp->s.roll, roll_no) != 0) {
        prev = temp;
        temp = temp->link;
    }

    if (temp == NULL) {
        printf(RED "Error: User with roll number %s not found.\n" RESET, roll_no);
        return;
    }

    if (prev == NULL) {
        *head = temp->link;
    } else {
        prev->link = temp->link;
    }

    char log_message[200];
    snprintf(log_message, sizeof(log_message), "User deleted: %s (%s)", temp->s.name, temp->s.roll);
    add_log(log_message);

    free(temp);
    printf(CYAN "User deleted successfully.\n" RESET);
}

// Post-login menu for a student
// Post-login menu for a student
void post_login(struct student *s) {
    while (1) {
        clear_console(); // Clear the console for a clean display
        printf(BLUE "+========================================+\n" RESET);
        printf(YELLOW "|           Welcome, %-20s|\n" RESET, s->name);
        printf(BLUE "+========================================+\n" RESET);
        printf(ORANGE "|" RESET "1. " GREEN "Add Exit Time" RESET                      ORANGE"                        |\n" RESET);
        printf(ORANGE "|" RESET "2. " GREEN "Add Entry Time" RESET                     ORANGE"                       |\n" RESET);
        printf(ORANGE "|" RESET "3. " GREEN "View History" RESET                       ORANGE"                         |\n" RESET);
        printf(ORANGE "|" RESET "4. " GREEN "Logout" RESET                             ORANGE"                               |\n" RESET);
        printf(BLUE "+========================================+\n" RESET);
        printf(YELLOW "Enter your choice: " RESET);

        int choice;
        
        // Validate user input
        if (scanf("%d", &choice) != 1) {
            // Clear buffer if invalid input
            while (getchar() != '\n');  
            printf(RED "Invalid input. Please enter a valid choice (1-4).\n" RESET);
            continue;
        }

        switch (choice) {
            case 1:
                add_exit_time(s);
                break;
            case 2:
                add_entry_time(s);
                break;
            case 3:
                hist(s);
                break;
            case 4:
                printf(GREEN "Logging out. Goodbye, %s!\n" RESET, s->name);
                return;
            default:
                printf(RED "Invalid choice. Try again.\n" RESET);
        }
        printf(YELLOW "\nPress Enter to continue..." RESET);
        while (getchar() != '\n');  // Clear input buffer
        getchar();  // Wait for Enter
    }
}


// Search for students by a specific date
void search_by_date(struct node *head, int day, int month) {
    struct node *temp = head;
    int found = 0;

    printf(BLUE "\n==== Students for %02d/%02d ====\n" RESET, day, month);
    while (temp != NULL) {
        struct timest *time_ptr = temp->s.time_head;
        while (time_ptr != NULL) {
            struct tm *exit_time = localtime(&time_ptr->exit);
            if (exit_time->tm_mday == day && exit_time->tm_mon + 1 == month) {
                printf(GREEN "Name: %s, Roll: %s\n" RESET, temp->s.name, temp->s.roll);
                found = 1;
                break;
            }
            time_ptr = time_ptr->next;
        }
        temp = temp->link;
    }

    if (!found) {
        printf(RED "No students found for the given date.\n" RESET);
    }
}

// Main menu
#include <stdio.h>
#include <stdlib.h>

// Assuming the necessary structures and functions are defined somewhere else

void fpage(struct node **head) {
    while (1) {
        printf(BLUE "+========================================+\n" RESET);
        printf(YELLOW "|        Welcome to IIITB MyGate         |\n" RESET);
        printf(BLUE "+========================================+\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "1. " GREEN "Login" RESET                                ORANGE"                                |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "2. " GREEN "Register a new user" RESET                  ORANGE"                  |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "3. " GREEN "Search by date" RESET                       ORANGE"                       |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "4. " GREEN "Delete a user" RESET                        ORANGE"                        |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "5. " GREEN "View Logs" RESET                            ORANGE"                            |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "6. " GREEN "Display Registered Students" RESET          ORANGE"          |\n" RESET);
        sleep(1);
        printf(ORANGE"|" RESET "7. " GREEN "Exit" RESET                                ORANGE"                                 |\n" RESET);
        sleep(1);
        printf(BLUE "+========================================+\n" RESET);
        printf(YELLOW "Enter your choice: " RESET                   );

        int choice;
        
        // Read user input for choice
        if (scanf("%d", &choice) != 1) {
            // If scanf fails (non-integer input), clear the buffer
            while (getchar() != '\n');  // Clear the buffer
            printf(RED "Invalid input. Please enter a valid choice (1-7).\n" RESET);
            continue; // Prompt the user again
        }
        printf(BLUE "+========================================+\n" RESET);

        switch (choice) {
            case 1: {
                char roll[50];
                printf(YELLOW "Enter your roll number: " RESET);
                scanf("%s", roll);
                struct student *s = find_student_by_roll(*head, roll);
                if (s != NULL) {
                    post_login(s);
                } else {
                    printf(RED "Error: Roll number not found.\n" RESET);
                }
                break;
            }
            case 2:
                reg(head);
                break;
            case 3: {
                int day, month;

                // Loop to ensure valid day input
                while (1) {
                    printf(YELLOW "Enter day (1-31): " RESET);
                    if (scanf("%d", &day) != 1) {
                        while (getchar() != '\n');  // Clear the buffer
                        printf(RED "Invalid day input. Try again.\n" RESET);
                        continue;
                    }
                    
                    if (day < 1 || day > 31) {
                        printf(RED "Date is inappropriate.\n" RESET);
                        continue; // Prompt the user again for a valid day
                    }
                    
                    break; // Exit the loop if the day is valid
                }

                // Loop to ensure valid month input
                while (1) {
                    printf(YELLOW "Enter month (1-12): " RESET);
                    if (scanf("%d", &month) != 1) {
                        while (getchar() != '\n');  // Clear the buffer
                        printf(RED "Invalid month input. Try again.\n" RESET);
                        continue;
                    }

                    if (month < 1 || month > 12) {
                        printf(RED "Month is inappropriate.\n" RESET);
                        continue; // Prompt the user again for a valid month
                    }

                    break; // Exit the loop if the month is valid
                }

                // Call the function to search by date once valid input is received
                search_by_date(*head, day, month);
                break;
            }
            case 4: {
                char roll_no[50];
                printf( YELLOW "Enter roll number to delete: " RESET);
                scanf("%s", roll_no);
                delete_user(head, roll_no);
                break;
            }
            case 5:
                show_logs();
                break;
            case 6:
                display_students(*head);
                break;
            case 7:
                writeToFile(*head, "login.txt");
                printf(GREEN "Exiting the program. Goodbye!\n" RESET);
                return;
            case 8:
                no_of_students(*head);
                break;
            default:
                printf(RED "Invalid choice. Try again.\n" RESET);
        }
    }
}

int main() {
    struct node *head = NULL;
    loadFromFile(&head, "login.txt");
    fpage(&head);
    return 0;
}
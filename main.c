#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <unistd.h>

static void pause_enter(void)
{
    char line[8];
    printf("\nPress Enter to continue...");
    (void)fgets(line, sizeof(line), stdin);
}

static int read_integer(const char *prompt, int *value)
{
    char line[64], *end;
    long parsed;
    printf("%s", prompt);
    if (!fgets(line, sizeof(line), stdin)) return 0;
    errno = 0;
    parsed = strtol(line, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') ++end;
    if (errno || end == line || *end != '\0' || parsed < -2147483647L - 1L || parsed > 2147483647L) {
        puts("Invalid number. Please enter a whole number.");
        return 0;
    }
    *value = (int)parsed;
    return 1;
}

static void log_action(const char *message)
{
    FILE *file = fopen("activity.log", "a");
    if (file) {
        fprintf(file, "%s\n", message);
        fclose(file);
    } else {
        perror("Could not write activity.log");
    }
}

static void show_memory(void)
{
    FILE *file = fopen("/proc/meminfo", "r");
    char key[64], unit[32];
    unsigned long long value, total = 0, available = 0;
    if (!file) { perror("Cannot read /proc/meminfo"); return; }
    while (fscanf(file, "%63s %llu %31s", key, &value, unit) == 3) {
        if (strcmp(key, "MemTotal:") == 0) total = value;
        else if (strcmp(key, "MemAvailable:") == 0) available = value;
    }
    fclose(file);
    if (total == 0) { puts("Memory information is unavailable."); return; }
    if (available > total) available = total;
    printf("RAM total:     %.2f GB\n", total / 1048576.0);
    printf("RAM used:      %.2f GB (%.1f%%)\n", (total - available) / 1048576.0,
           (double)(total - available) * 100.0 / (double)total);
    printf("RAM available: %.2f GB\n", available / 1048576.0);
}

static void show_cpu_load(void)
{
    FILE *file = fopen("/proc/loadavg", "r");
    double one, five, fifteen;
    if (!file) { perror("Cannot read /proc/loadavg"); return; }
    if (fscanf(file, "%lf %lf %lf", &one, &five, &fifteen) == 3)
        printf("Load average (1, 5, 15 min): %.2f, %.2f, %.2f\n", one, five, fifteen);
    else
        puts("CPU load information is unavailable.");
    fclose(file);
}

static int is_numeric(const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    if (!*p) return 0;
    while (*p) { if (*p < '0' || *p > '9') return 0; ++p; }
    return 1;
}

static void list_processes(void)
{
    DIR *directory = opendir("/proc");
    struct dirent *entry;
    int count = 0;
    if (!directory) { perror("Cannot open /proc"); return; }
    printf("\n%-8s %-8s %-8s %s\n", "PID", "UID", "NICE", "PROCESS");
    while ((entry = readdir(directory)) != NULL) {
        char path[256], name[256] = "?", line[512];
        int pid, nice_value = 0;
        unsigned int uid = 0;
        FILE *file;
        if (!is_numeric(entry->d_name)) continue;
        pid = atoi(entry->d_name);
        if (snprintf(path, sizeof(path), "/proc/%d/status", pid) >= (int)sizeof(path)) continue;
        file = fopen(path, "r");
        if (!file) continue;
        while (fgets(line, sizeof(line), file)) {
            if (strncmp(line, "Name:", 5) == 0) sscanf(line + 5, "%255s", name);
            else if (strncmp(line, "Uid:", 4) == 0) sscanf(line + 4, "%u", &uid);
        }
        fclose(file);
        errno = 0;
        {
            int result = getpriority(PRIO_PROCESS, (id_t)pid);
            if (errno == 0) nice_value = result;
        }
        printf("%-8d %-8u %-8d %s\n", pid, uid, nice_value, name);
        ++count;
    }
    closedir(directory);
    printf("\nProcesses displayed: %d\n", count);
}

static void terminate_process(void)
{
    int pid;
    char message[128];
    if (!read_integer("Enter PID to terminate: ", &pid)) return;
    if (pid <= 1 || pid == (int)getpid()) { puts("This PID is protected or invalid."); return; }
    if (kill((pid_t)pid, SIGTERM) == 0) {
        printf("SIGTERM sent to PID %d.\n", pid);
        snprintf(message, sizeof(message), "Sent SIGTERM to PID %d", pid);
        log_action(message);
    } else perror("Could not terminate process");
}

static void change_priority(void)
{
    int pid, nice_value;
    char message[128];
    if (!read_integer("Enter PID: ", &pid) || pid <= 1) { puts("Invalid PID."); return; }
    if (!read_integer("Enter new nice value (-20 to 19): ", &nice_value)) return;
    if (nice_value < -20 || nice_value > 19) { puts("Nice value must be between -20 and 19."); return; }
    if (setpriority(PRIO_PROCESS, (id_t)pid, nice_value) == 0) {
        printf("Priority updated for PID %d.\n", pid);
        snprintf(message, sizeof(message), "Changed priority of PID %d to %d", pid, nice_value);
        log_action(message);
    } else perror("Could not change priority (check process permissions)");
}

static void view_log(void)
{
    FILE *file = fopen("activity.log", "r");
    char line[256];
    if (!file) { puts("No activity recorded yet."); return; }
    while (fgets(line, sizeof(line), file)) fputs(line, stdout);
    fclose(file);
}

int main(void)
{
    char choice[32];
    for (;;) {
        int option;
        printf("\n========================================\n"
               "          SMART PROCESS MANAGER\n"
               "========================================\n"
               "1. System dashboard (CPU load and RAM)\n"
               "2. List running processes\n"
               "3. Terminate a process (PID)\n"
               "4. Change process priority\n"
               "5. View activity log\n"
               "0. Exit\n"
               "Choose an option: ");
        if (!fgets(choice, sizeof(choice), stdin)) break;
        option = atoi(choice);
        switch (option) {
            case 1: puts("\n========== SYSTEM DASHBOARD =========="); show_cpu_load(); show_memory(); pause_enter(); break;
            case 2: list_processes(); pause_enter(); break;
            case 3: terminate_process(); pause_enter(); break;
            case 4: change_priority(); pause_enter(); break;
            case 5: view_log(); pause_enter(); break;
            case 0: puts("Exiting Smart Process Manager."); return 0;
            default: puts("Invalid option. Please choose 0 to 5."); pause_enter(); break;
        }
    }
    return 0;
}

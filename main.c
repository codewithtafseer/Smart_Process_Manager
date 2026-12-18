#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <unistd.h>
#include <time.h>

#define LOG_FILE "spm_activity.log"

static void log_action(const char *action) {
    FILE *f = fopen(LOG_FILE, "a");
    if (!f) return;
    time_t now = time(NULL);
    char *stamp = ctime(&now);
    if (stamp) {
        stamp[strcspn(stamp, "\n")] = '\0';
        fprintf(f, "[%s] %s\n", stamp, action);
    }
    fclose(f);
}

static void show_memory(void) {
    FILE *f = fopen("/proc/meminfo", "r");
    char line[256];
    long total = 0, available = 0, free_kb = 0;
    if (!f) { perror("Cannot read /proc/meminfo"); return; }
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "MemTotal: %ld kB", &total) == 1) continue;
        if (sscanf(line, "MemAvailable: %ld kB", &available) == 1) continue;
        if (sscanf(line, "MemFree: %ld kB", &free_kb) == 1) continue;
    }
    fclose(f);
    if (!available) available = free_kb;
    if (total > 0) {
        printf("\nRAM total: %.2f MB\n", total / 1024.0);
        printf("RAM available: %.2f MB\n", available / 1024.0);
        printf("RAM used: %.2f MB (approx.)\n", (total - available) / 1024.0);
    } else {
        puts("RAM information unavailable.");
    }
}

static void show_cpu(void) {
    FILE *f = fopen("/proc/loadavg", "r");
    double a, b, c;
    if (!f) { perror("Cannot read CPU load"); return; }
    if (fscanf(f, "%lf %lf %lf", &a, &b, &c) == 3)
        printf("\nSystem load average (1, 5, 15 min): %.2f, %.2f, %.2f\n", a, b, c);
    else
        puts("CPU load information unavailable.");
    fclose(f);
}

static int is_numeric(const char *s) {
    if (!s || !*s) return 0;
    while (*s) { if (!isdigit((unsigned char)*s)) return 0; ++s; }
    return 1;
}

static void list_processes(void) {
    DIR *d = opendir("/proc");
    struct dirent *ent;
    if (!d) { perror("Cannot open /proc"); return; }
    printf("\n%-8s %-8s %-8s %s\n", "PID", "OWNER", "NICE", "PROCESS");
    printf("------------------------------------------------------------\n");
    while ((ent = readdir(d)) != NULL) {
        if (!is_numeric(ent->d_name)) continue;
        char path[256], name[256] = "?";
        int pid = atoi(ent->d_name), niceval = 0;
        snprintf(path, sizeof(path), "/proc/%d/comm", pid);
        FILE *f = fopen(path, "r");
        if (f) { if (fgets(name, sizeof(name), f)) name[strcspn(name, "\n")] = '\0'; fclose(f); }
        errno = 0;
        niceval = getpriority(PRIO_PROCESS, (id_t)pid);
        if (errno != 0) niceval = 0;
        printf("%-8d %-8s %-8d %s\n", pid, "-", niceval, name);
    }
    closedir(d);
}

static int read_pid(const char *prompt, pid_t *pid) {
    char buf[64], *end;
    long value;
    printf("%s", prompt);
    if (!fgets(buf, sizeof(buf), stdin)) return 0;
    value = strtol(buf, &end, 10);
    if (end == buf || value <= 0 || value > 2147483647L) {
        puts("Invalid PID.");
        return 0;
    }
    *pid = (pid_t)value;
    return 1;
}

static void terminate_process(void) {
    pid_t pid;
    char msg[128];
    if (!read_pid("Enter PID to terminate: ", &pid)) return;
    if (kill(pid, SIGTERM) == 0) {
        printf("SIGTERM sent to process %ld.\n", (long)pid);
        snprintf(msg, sizeof(msg), "Sent SIGTERM to PID %ld", (long)pid);
        log_action(msg);
    } else {
        printf("Could not terminate PID %ld: %s\n", (long)pid, strerror(errno));
    }
}

static void change_priority(void) {
    pid_t pid;
    char buf[64], *end;
    long value;
    if (!read_pid("Enter PID: ", &pid)) return;
    printf("Enter nice value (-20 to 19): ");
    if (!fgets(buf, sizeof(buf), stdin)) return;
    value = strtol(buf, &end, 10);
    if (end == buf || value < -20 || value > 19) {
        puts("Invalid nice value. Use -20 to 19.");
        return;
    }
    if (setpriority(PRIO_PROCESS, (id_t)pid, (int)value) == 0) {
        printf("Priority updated for PID %ld.\n", (long)pid);
        char msg[128];
        snprintf(msg, sizeof(msg), "Changed nice value of PID %ld to %ld", (long)pid, value);
        log_action(msg);
    } else {
        printf("Could not change priority: %s\n", strerror(errno));
        puts("Changing to a higher priority may require root privileges.");
    }
}

static void show_menu(void) {
    puts("\n======================================");
    puts("       SMART PROCESS MANAGER");
    puts("======================================");
    puts("1. Show CPU load");
    puts("2. Show RAM usage");
    puts("3. List processes");
    puts("4. Terminate a process (SIGTERM)");
    puts("5. Change process priority");
    puts("6. View activity log");
    puts("0. Exit");
    printf("Select option: ");
}

static void view_log(void) {
    FILE *f = fopen(LOG_FILE, "r");
    char line[512];
    if (!f) { puts("No activity log yet."); return; }
    puts("\n--- Activity Log ---");
    while (fgets(line, sizeof(line), f)) fputs(line, stdout);
    fclose(f);
}

int main(void) {
    char choice[32];
    for (;;) {
        show_menu();
        if (!fgets(choice, sizeof(choice), stdin)) break;
        switch (atoi(choice)) {
            case 1: show_cpu(); break;
            case 2: show_memory(); break;
            case 3: list_processes(); break;
            case 4: terminate_process(); break;
            case 5: change_priority(); break;
            case 6: view_log(); break;
            case 0: puts("Exiting Smart Process Manager."); return 0;
            default: puts("Invalid option. Try again."); break;
        }
        printf("\nPress Enter to continue...");
        fgets(choice, sizeof(choice), stdin);
    }
    return 0;
}

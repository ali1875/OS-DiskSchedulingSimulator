#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_REQUESTS 1000

typedef struct {
    int order[MAX_REQUESTS + 3];
    int count;
    long long total_movement;
} Result;

void copy_requests(int source[], int n, int destination[]) {
    for (int i = 0; i < n; i++) destination[i] = source[i];
}

void sort_ascending(int a[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (a[j] > a[j + 1]) {
                int temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
            }
        }
    }
}

void add_position(Result *r, int position) {
    if (r->count < MAX_REQUESTS + 3) {
        r->order[r->count++] = position;
    }
}

void calculate_movement(Result *r) {
    r->total_movement = 0;
    for (int i = 1; i < r->count; i++) {
        int difference = r->order[i] - r->order[i - 1];
        if (difference < 0) difference = -difference;
        r->total_movement += difference;
    }
}

Result run_fcfs(int requests[], int n, int head) {
    Result r = {0};
    add_position(&r, head);
    for (int i = 0; i < n; i++) add_position(&r, requests[i]);
    calculate_movement(&r);
    return r;
}

Result run_sstf(int requests[], int n, int head) {
    Result r = {0};
    int visited[MAX_REQUESTS] = {0};
    int current = head;

    add_position(&r, head);

    for (int step = 0; step < n; step++) {
        int nearest = -1;
        int minimum_distance = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (!visited[i]) {
                int distance = requests[i] - current;
                if (distance < 0) distance = -distance;

                if (distance < minimum_distance) {
                    minimum_distance = distance;
                    nearest = i;
                }
            }
        }

        visited[nearest] = 1;
        current = requests[nearest];
        add_position(&r, current);
    }

    calculate_movement(&r);
    return r;
}

/* direction: 1 = right/up, -1 = left/down */
Result run_scan(int requests[], int n, int head, int disk_max, int direction) {
    Result r = {0};
    int sorted[MAX_REQUESTS];
    int left[MAX_REQUESTS], right[MAX_REQUESTS];
    int left_count = 0, right_count = 0;

    copy_requests(requests, n, sorted);
    sort_ascending(sorted, n);

    for (int i = 0; i < n; i++) {
        if (sorted[i] < head) left[left_count++] = sorted[i];
        else if (sorted[i] > head) right[right_count++] = sorted[i];
        else add_position(&r, head);
    }

    /* Avoid duplicating the initial head when a request is at that track. */
    if (r.count == 0) add_position(&r, head);
    else {
        r.count = 1;
        r.order[0] = head;
    }

    if (direction == 1) {
        for (int i = 0; i < right_count; i++) add_position(&r, right[i]);
        if (r.order[r.count - 1] != disk_max) add_position(&r, disk_max);
        for (int i = left_count - 1; i >= 0; i--) add_position(&r, left[i]);
    } else {
        for (int i = left_count - 1; i >= 0; i--) add_position(&r, left[i]);
        if (r.order[r.count - 1] != 0) add_position(&r, 0);
        for (int i = 0; i < right_count; i++) add_position(&r, right[i]);
    }

    calculate_movement(&r);
    return r;
}

Result run_cscan(int requests[], int n, int head, int disk_max, int direction) {
    Result r = {0};
    int sorted[MAX_REQUESTS];
    int left[MAX_REQUESTS], right[MAX_REQUESTS];
    int left_count = 0, right_count = 0;

    copy_requests(requests, n, sorted);
    sort_ascending(sorted, n);

    for (int i = 0; i < n; i++) {
        if (sorted[i] < head) left[left_count++] = sorted[i];
        else if (sorted[i] > head) right[right_count++] = sorted[i];
    }

    add_position(&r, head);

    if (direction == 1) {
        for (int i = 0; i < right_count; i++) add_position(&r, right[i]);
        if (r.order[r.count - 1] != disk_max) add_position(&r, disk_max);

        /* Circular return to track 0 is counted as head movement. */
        if (left_count > 0) add_position(&r, 0);
        for (int i = 0; i < left_count; i++) add_position(&r, left[i]);
    } else {
        for (int i = left_count - 1; i >= 0; i--) add_position(&r, left[i]);
        if (r.order[r.count - 1] != 0) add_position(&r, 0);

        /* Circular return to the last track is counted as head movement. */
        if (right_count > 0) add_position(&r, disk_max);
        for (int i = right_count - 1; i >= 0; i--) add_position(&r, right[i]);
    }

    calculate_movement(&r);
    return r;
}

void display_result(const char *name, Result r, int request_count) {
    printf("\n========== %s ==========\n", name);
    printf("Head path: ");
    for (int i = 0; i < r.count; i++) {
        printf("%d", r.order[i]);
        if (i < r.count - 1) printf(" -> ");
    }

    printf("\n\nStep-by-step movement:\n");
    for (int i = 1; i < r.count; i++) {
        int movement = r.order[i] - r.order[i - 1];
        if (movement < 0) movement = -movement;
        printf("%3d -> %3d : %d tracks\n",
               r.order[i - 1], r.order[i], movement);
    }

    printf("\nTotal head movement: %lld tracks\n", r.total_movement);
    if (request_count > 0) {
        printf("Average seek per request: %.2f tracks\n",
               (double)r.total_movement / request_count);
    } else {
        printf("Average seek per request: 0.00 tracks\n");
    }
}

void display_bar(const char *name, long long value, long long maximum) {
    int width = 40;
    int bars = (maximum == 0) ? 0 : (int)((double)value / maximum * width);
    printf("%-7s | ", name);
    for (int i = 0; i < bars; i++) printf("#");
    printf(" %lld\n", value);
}

int main(void) {
    int disk_size, head, n, direction;
    int requests[MAX_REQUESTS];

    printf("========================================\n");
    printf("       DISK SCHEDULING SIMULATOR\n");
    printf("========================================\n");

    printf("Enter number of tracks on disk (default 200): ");
    {
        int scan_result = scanf("%d", &disk_size);
        if (scan_result == EOF) {
            disk_size = 200;
        } else if (scan_result != 1) {
            int next = getchar();
            if (next == '\n' || next == EOF) {
                disk_size = 200;
            } else {
                if (next != EOF) ungetc(next, stdin);
                printf("Invalid disk size.\n");
                return 1;
            }
        } else if (disk_size <= 0) {
            printf("Invalid disk size.\n");
            return 1;
        }
    }

    int disk_max = disk_size - 1;

    printf("Enter initial head position (0-%d): ", disk_max);
    if (scanf("%d", &head) != 1 || head < 0 || head > disk_max) {
        printf("Invalid head position.\n");
        return 1;
    }

    printf("Enter number of disk requests (0-%d): ", MAX_REQUESTS);
    if (scanf("%d", &n) != 1 || n < 0 || n > MAX_REQUESTS) {
        printf("Invalid number of requests.\n");
        return 1;
    }

    printf("Enter the request queue:\n");
    for (int i = 0; i < n; i++) {
        printf("Request %d: ", i + 1);
        if (scanf("%d", &requests[i]) != 1 ||
            requests[i] < 0 || requests[i] > disk_max) {
            printf("Invalid request. Tracks must be between 0 and %d.\n", disk_max);
            return 1;
        }
    }

    printf("\nChoose initial direction for SCAN and C-SCAN:\n");
    printf("1. Right / toward higher-numbered tracks\n");
    printf("2. Left / toward lower-numbered tracks\n");
    printf("Choice: ");
    if (scanf("%d", &direction) != 1 || (direction != 1 && direction != 2)) {
        printf("Invalid direction.\n");
        return 1;
    }
    direction = (direction == 1) ? 1 : -1;

    Result fcfs = run_fcfs(requests, n, head);
    Result sstf = run_sstf(requests, n, head);
    Result scan = run_scan(requests, n, head, disk_max, direction);
    Result cscan = run_cscan(requests, n, head, disk_max, direction);

    display_result("FCFS", fcfs, n);
    display_result("SSTF", sstf, n);
    display_result("SCAN", scan, n);
    display_result("C-SCAN", cscan, n);

    printf("\n========== COMPARISON ==========\n");
    printf("%-10s %20s\n", "Algorithm", "Total movement");
    printf("--------------------------------\n");
    printf("%-10s %20lld\n", "FCFS", fcfs.total_movement);
    printf("%-10s %20lld\n", "SSTF", sstf.total_movement);
    printf("%-10s %20lld\n", "SCAN", scan.total_movement);
    printf("%-10s %20lld\n", "C-SCAN", cscan.total_movement);

    long long maximum = fcfs.total_movement;
    if (sstf.total_movement > maximum) maximum = sstf.total_movement;
    if (scan.total_movement > maximum) maximum = scan.total_movement;
    if (cscan.total_movement > maximum) maximum = cscan.total_movement;

    printf("\nHead movement chart (shorter is better):\n");
    display_bar("FCFS", fcfs.total_movement, maximum);
    display_bar("SSTF", sstf.total_movement, maximum);
    display_bar("SCAN", scan.total_movement, maximum);
    display_bar("C-SCAN", cscan.total_movement, maximum);

    long long best = fcfs.total_movement;
    const char *best_name = "FCFS";
    if (sstf.total_movement < best) {
        best = sstf.total_movement;
        best_name = "SSTF";
    }
    if (scan.total_movement < best) {
        best = scan.total_movement;
        best_name = "SCAN";
    }
    if (cscan.total_movement < best) {
        best = cscan.total_movement;
        best_name = "C-SCAN";
    }

    printf("\nRecommended algorithm for this input: %s\n", best_name);
    printf("Lowest total head movement: %lld tracks\n", best);
    printf("\nNote: C-SCAN includes the circular return movement,\n");
    printf("as specified in the project proposal.\n");

    return 0;
}

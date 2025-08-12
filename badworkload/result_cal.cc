#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NUM_WORKLOADS 3
#define NUM_ALGORITHMS 4
#define NUM_EXPERIMENTS 10

typedef struct {
    double hit_ratio_sum;
    double hit_ratio_square_sum;
    double read_io_sum;
    double write_io_sum;
    int count;
} AlgorithmStats;

void process_line(char *line, AlgorithmStats stats[NUM_WORKLOADS][NUM_ALGORITHMS], int workload_index, FILE *file) {
    int alg;
    double hit_ratio, read_io, write_io;
    
    if (sscanf(line, "Algorithm: %d", &alg) == 1) {
        while (fgets(line, 256, file)) {
            if (sscanf(line, "Hit Ratio: %lf", &hit_ratio) == 1) {
                stats[workload_index][alg-1].hit_ratio_sum += hit_ratio;
                stats[workload_index][alg-1].hit_ratio_square_sum += hit_ratio * hit_ratio;
            }
            if (sscanf(line, "Read IO: %lf", &read_io) == 1) {
                stats[workload_index][alg-1].read_io_sum += read_io;
            }
            if (sscanf(line, "Write IO: %lf", &write_io) == 1) {
                stats[workload_index][alg-1].write_io_sum += write_io;
                stats[workload_index][alg-1].count++;
                break;
            }
        }
    }
}

double calculate_standard_error(double sum, double square_sum, int count) {
    if (count <= 1) return 0.0;
    double mean = sum / count;
    double variance = (square_sum - (sum * sum) / count) / (count - 1);
    double standard_deviation = sqrt(variance);
    return standard_deviation;
}

int main() {
    FILE *file = fopen("workload3.txt", "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    char line[256];
    AlgorithmStats stats[NUM_WORKLOADS][NUM_ALGORITHMS] = {0}; 
    int current_workload = -1;

    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, "new configuration r=50")) {
            current_workload = 0;
        } else if (strstr(line, "new configuration r=90")) {
            current_workload = 1;
        } else if (strstr(line, "new configuration r=10")) {
            current_workload = 2;
        }

        if (current_workload != -1) {
            process_line(line, stats, current_workload, file);
        }
    }

    fclose(file);

    for (int j = 0; j < NUM_ALGORITHMS; j++) {
        printf("  Algorithm %d: \n", j+1);
        printf("    Average Hit Ratio: ");
        for (int i = 0; i < NUM_WORKLOADS; i++) {
            if (stats[i][j].count > 0) {
                double avg_hit_ratio = stats[i][j].hit_ratio_sum / stats[i][j].count;
                printf("%.5f, ", avg_hit_ratio);
            }
        }
        printf("\n");

        printf("    Average Hit Ratio SD: ");
        for (int i = 0; i < NUM_WORKLOADS; i++) {
            if (stats[i][j].count > 0) {
                double hit_ratio_sd = calculate_standard_error(stats[i][j].hit_ratio_sum, stats[i][j].hit_ratio_square_sum, stats[i][j].count);
                printf("%.5f, ", hit_ratio_sd);
            }
        }
        printf("\n");

        printf("    Average Read IO/Write IO:");
        for (int i = 0; i < NUM_WORKLOADS; i++) {
            if (stats[i][j].count > 0) {
                printf("\"%d/%d\", ", (int)(stats[i][j].read_io_sum / stats[i][j].count), (int)(stats[i][j].write_io_sum / stats[i][j].count));
            }
        }
        printf("\n");
    }

    return 0;
}

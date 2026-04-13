#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {
    int num_tests = 500;
    if (argc > 1) num_tests = atoi(argv[1]);
    if (num_tests < 1) num_tests = 500;

    srand((unsigned)time(NULL));

    for (int i = 1; i <= num_tests; i++) {
        char filename[64];
        sprintf(filename, "tests/test%d.txt", i);
        FILE *fp = fopen(filename, "w");
        if (!fp) {
            fprintf(stderr, "Error creating %s\n", filename);
            continue;
        }

        int n = rand() % 11 + 5;  /* 5 to 15 processes */
        fprintf(fp, "%d\n", n);

        for (int j = 0; j < n; j++) {
            int at = rand() % 21;       /* 0–20 arrival time */
            int bt = rand() % 20 + 1;   /* 1–20 burst time */
            int pr = rand() % 10 + 1;   /* 1–10 priority */
            fprintf(fp, "%d %d %d\n", at, bt, pr);
        }
        fclose(fp);
    }

    printf("Generated %d test cases in tests/\n", num_tests);
    return 0;
}
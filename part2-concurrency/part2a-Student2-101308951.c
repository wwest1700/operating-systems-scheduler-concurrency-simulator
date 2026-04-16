#include <semaphore.h>
#include <fcntl.h>   
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>

#define MAX_QUESTIONS 5
#define RUBRIC_LINE_LEN 64

typedef struct {
    char rubric_lines[MAX_QUESTIONS][RUBRIC_LINE_LEN]; 
    int current_student;                               
    int question_marked[MAX_QUESTIONS];                
    int current_exam_index;                            
    int done;                                          
} SharedData;


static char *g_rubric_path = NULL;
static char **g_exam_files = NULL;
static int g_num_exams = 0;
static int g_exam_base_index = 0; 


int rand_int(int min, int max) {
    return min + rand() % (max - min + 1);
}


void sleep_ms_range(int min_ms, int max_ms) {
    int ms = rand_int(min_ms, max_ms);
    usleep(ms * 1000); 
}


void load_rubric_from_file(SharedData *shm) {
    FILE *f = fopen(g_rubric_path, "r");
    if (!f) {
        perror("fopen rubric");
        exit(1);
    }

    printf("[SYSTEM] Loading rubric from %s\n", g_rubric_path);

    for (int i = 0; i < MAX_QUESTIONS; i++) {
        if (!fgets(shm->rubric_lines[i], RUBRIC_LINE_LEN, f)) {
            
            snprintf(shm->rubric_lines[i], RUBRIC_LINE_LEN,
                     "%d, X\n", i + 1);
        }
        
        shm->rubric_lines[i][RUBRIC_LINE_LEN - 1] = '\0';
    }

    fclose(f);
}


void save_rubric_to_file(SharedData *shm) {
    FILE *f = fopen(g_rubric_path, "w");
    if (!f) {
        perror("fopen rubric for write");
        return; 
    }

    printf("[SYSTEM] Saving rubric to %s\n", g_rubric_path);

    for (int i = 0; i < MAX_QUESTIONS; i++) {
        fputs(shm->rubric_lines[i], f);
    }

    fclose(f);
}


int load_exam_from_file(SharedData *shm, int exam_index) {
    if (exam_index >= g_num_exams) {
        printf("[SYSTEM] No more exam files to load.\n");
        shm->current_student = 0;
        return 0;
    }

    const char *filename = g_exam_files[exam_index];
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "[SYSTEM] Could not open exam file %s\n", filename);
        shm->current_student = 0;
        return 0;
    }

    int student = 0;
    if (fscanf(f, "%d", &student) != 1) {
        fprintf(stderr, "[SYSTEM] Could not read student number from %s\n", filename);
        fclose(f);
        shm->current_student = 0;
        return 0;
    }
    fclose(f);

    shm->current_student = student;
    for (int i = 0; i < MAX_QUESTIONS; i++) {
        shm->question_marked[i] = 0;
    }
    shm->current_exam_index = exam_index;

    printf("[SYSTEM] Loaded exam %d: file=%s, student=%04d\n",
           exam_index, filename, student);

    if (student == 9999) {
        printf("[SYSTEM] Sentinel exam (student 9999) loaded. "
               "After finishing this exam, TAs will stop.\n");
    }

    return 1;
}


void ta_process(int ta_id, SharedData *shm) {
    srand(time(NULL) ^ (getpid() << 16));

    printf("[TA %d] Started (PID=%d)\n", ta_id, getpid());

    while (1) {
        if (shm->done) {
            printf("[TA %d] Detected done flag. Exiting.\n", ta_id);
            break;
        }

        int student = shm->current_student;
        if (student == 0) {
            
            usleep(200 * 1000);
            continue;
        }

        printf("[TA %d] Working on student %04d (exam index %d)\n",
               ta_id, student, shm->current_exam_index);

        
        for (int q = 0; q < MAX_QUESTIONS; q++) {
            printf("[TA %d] Checking rubric for question %d for student %04d\n",
                   ta_id, q + 1, student);

            
            sleep_ms_range(500, 1000);

            
            int change = (rand_int(1, 4) == 1);
            if (change) {
                char *line = shm->rubric_lines[q];
                char *comma = strchr(line, ',');
                if (comma && comma[1] == ' ' && comma[2] != '\0') {
                    char old_char = comma[2];
                    comma[2] = comma[2] + 1; 
                    printf("[TA %d] *** Modified rubric line %d: '%c' -> '%c'\n",
                           ta_id, q + 1, old_char, comma[2]);
                    save_rubric_to_file(shm);
                } else {
                    printf("[TA %d] Could not modify rubric line %d (format unexpected)\n",
                           ta_id, q + 1);
                }
            }
        }

        
        for (int q = 0; q < MAX_QUESTIONS; q++) {
            
            if (!shm->question_marked[q]) {
                printf("[TA %d] Marking question %d for student %04d\n",
                       ta_id, q + 1, student);

                shm->question_marked[q] = 1; 

                
                sleep_ms_range(1000, 2000);

                printf("[TA %d] Finished question %d for student %04d\n",
                       ta_id, q + 1, student);
            }
        }

        
        int all_marked = 1;
        for (int q = 0; q < MAX_QUESTIONS; q++) {
            if (!shm->question_marked[q]) {
                all_marked = 0;
                break;
            }
        }

        if (all_marked) {
            printf("[TA %d] All questions for student %04d appear marked.\n",
                   ta_id, student);

            
            if (student == 9999) {
                printf("[TA %d] Sentinel student 9999 exam completed. Setting done flag.\n",
                       ta_id);
                shm->done = 1;
                break;
            }

            
            if (ta_id == 0) {
                int next_index = shm->current_exam_index + 1;
                printf("[TA %d] Requesting next exam (index %d)\n",
                       ta_id, next_index);

                if (!load_exam_from_file(shm, next_index)) {
                    printf("[TA %d] No more exams. Setting done flag.\n", ta_id);
                    shm->done = 1;
                    break;
                }
            }

            
            usleep(300 * 1000);
        }

        
        usleep(100 * 1000);
    }

    printf("[TA %d] Exiting.\n", ta_id);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr,
                "Usage: %s <num_TAs> <rubric_file> <exam1> [exam2 ...]\n",
                argv[0]);
        return 1;
    }

    int num_TAs = atoi(argv[1]);
    if (num_TAs < 2) {
        fprintf(stderr, "Error: num_TAs must be >= 2\n");
        return 1;
    }

    g_rubric_path = argv[2];
    g_exam_files = &argv[3];
    g_exam_base_index = 3;
    g_num_exams = argc - g_exam_base_index;

    printf("[MAIN] num_TAs = %d\n", num_TAs);
    printf("[MAIN] Rubric file: %s\n", g_rubric_path);
    printf("[MAIN] Number of exam files: %d\n", g_num_exams);

    
    key_t key = ftok(".", 'R');
    if (key == -1) {
        perror("ftok");
        return 1;
    }

    int shmid = shmget(key, sizeof(SharedData), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        return 1;
    }

    SharedData *shm = (SharedData *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) {
        perror("shmat");
        return 1;
    }

    
    memset(shm, 0, sizeof(SharedData));
    load_rubric_from_file(shm);
    shm->done = 0;
    shm->current_exam_index = 0;

    if (!load_exam_from_file(shm, 0)) {
        fprintf(stderr, "[MAIN] Failed to load first exam. Exiting.\n");
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);
        return 1;
    }

   
    for (int i = 0; i < num_TAs; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            exit(1);
        } else if (pid == 0) {
            
            ta_process(i, shm);
            shmdt(shm);
            exit(0);
        }
    }

    
    for (int i = 0; i < num_TAs; i++) {
        wait(NULL);
    }

    printf("[MAIN] All TAs have finished. Cleaning up shared memory.\n");

    
    shmdt(shm);
    shmctl(shmid, IPC_RMID, NULL);

    printf("[MAIN] Done.\n");
    return 0;
}
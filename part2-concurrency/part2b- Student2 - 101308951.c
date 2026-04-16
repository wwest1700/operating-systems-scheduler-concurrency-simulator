#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <semaphore.h>
#include <fcntl.h>  

#define MAX_QUESTIONS 5
#define RUBRIC_LINE_LEN 64


sem_t *sem_rubric   = NULL;
sem_t *sem_questions = NULL;
sem_t *sem_loadexam  = NULL;
sem_t *sem_print     = NULL;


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


int rand_int(int min, int max) {
    return min + rand() % (max - min + 1);
}

void sleep_ms_range(int min_ms, int max_ms) {
    int ms = rand_int(min_ms, max_ms);
    usleep(ms * 1000);
}


void safe_printf(const char *fmt, ...) {
    sem_wait(sem_print);
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    fflush(stdout);
    sem_post(sem_print);
}


void load_rubric_from_file(SharedData *shm) {
    FILE *f = fopen(g_rubric_path, "r");
    if (!f) {
        perror("fopen rubric");
        exit(1);
    }

    safe_printf("[SYSTEM] Loading rubric from %s\n", g_rubric_path);

    for (int i = 0; i < MAX_QUESTIONS; i++) {
        if (!fgets(shm->rubric_lines[i], RUBRIC_LINE_LEN, f)) {
            snprintf(shm->rubric_lines[i], RUBRIC_LINE_LEN, "%d, X\n", i + 1);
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

    safe_printf("[SYSTEM] Saving rubric to %s\n", g_rubric_path);

    for (int i = 0; i < MAX_QUESTIONS; i++) {
        fputs(shm->rubric_lines[i], f);
    }

    fclose(f);
}


int load_exam_from_file(SharedData *shm, int exam_index) {
    if (exam_index >= g_num_exams) {
        safe_printf("[SYSTEM] No more exam files to load.\n");
        shm->current_student = 0;
        return 0;
    }

    const char *filename = g_exam_files[exam_index];
    FILE *f = fopen(filename, "r");
    if (!f) {
        safe_printf("[SYSTEM] Could not open exam file %s\n", filename);
        shm->current_student = 0;
        return 0;
    }

    int student = 0;
    fscanf(f, "%d", &student);
    fclose(f);

    shm->current_student = student;
    for (int i = 0; i < MAX_QUESTIONS; i++)
        shm->question_marked[i] = 0;

    shm->current_exam_index = exam_index;

    safe_printf("[SYSTEM] Loaded exam %d: file=%s, student=%04d\n",
                exam_index, filename, student);

    if (student == 9999)
        safe_printf("[SYSTEM] Sentinel exam loaded.\n");

    return 1;
}


int all_questions_marked(SharedData *shm) {
    int result = 1;

    sem_wait(sem_questions);
    for (int i = 0; i < MAX_QUESTIONS; i++) {
        if (!shm->question_marked[i]) {
            result = 0;
            break;
        }
    }
    sem_post(sem_questions);

    return result;
}


void ta_process(int ta_id, SharedData *shm) {
    srand(time(NULL) ^ (getpid() << 16));

    safe_printf("[TA %d] Started (PID=%d)\n", ta_id, getpid());

    while (1) {

        if (shm->done) {
            safe_printf("[TA %d] Done flag detected. Exiting.\n", ta_id);
            break;
        }

        int student = shm->current_student;
        if (student == 0) {
            usleep(200000);
            continue;
        }

        safe_printf("[TA %d] Working on student %04d (exam %d)\n",
                     ta_id, student, shm->current_exam_index);

        
        for (int q = 0; q < MAX_QUESTIONS; q++) {
            safe_printf("[TA %d] Checking rubric for Q%d\n", ta_id, q + 1);

            sleep_ms_range(500, 1000);

            int change = (rand_int(1, 4) == 1);
            if (change) {
                sem_wait(sem_rubric);

                char *line = shm->rubric_lines[q];
                char *comma = strchr(line, ',');
                if (comma && comma[2] != '\0') {
                    char old = comma[2];
                    comma[2]++;
                    safe_printf("[TA %d] Modified rubric Q%d '%c'->'%c'\n",
                                 ta_id, q + 1, old, comma[2]);
                    save_rubric_to_file(shm);
                }

                sem_post(sem_rubric);
            }
        }

        
        for (int q = 0; q < MAX_QUESTIONS; q++) {
            int should_mark = 0;

            sem_wait(sem_questions);
            if (!shm->question_marked[q]) {
                shm->question_marked[q] = 1;
                should_mark = 1;
            }
            sem_post(sem_questions);

            if (should_mark) {
                safe_printf("[TA %d] Marking Q%d\n", ta_id, q + 1);
                sleep_ms_range(1000, 2000);
                safe_printf("[TA %d] Finished Q%d\n", ta_id, q + 1);
            }
        }

        if (all_questions_marked(shm)) {

            safe_printf("[TA %d] All questions marked for %04d\n",
                        ta_id, student);

            if (student == 9999) {
                safe_printf("[TA %d] Sentinel reached. Setting done.\n", ta_id);
                shm->done = 1;
                break;
            }

            sem_wait(sem_loadexam);

            if (!shm->done) {
                int next = shm->current_exam_index + 1;
                safe_printf("[TA %d] Loading next exam %d\n", ta_id, next);

                if (!load_exam_from_file(shm, next)) {
                    safe_printf("[TA %d] No more exams. Done.\n", ta_id);
                    shm->done = 1;
                }
            }

            sem_post(sem_loadexam);
        }

        usleep(100000);
    }

    safe_printf("[TA %d] Exiting.\n", ta_id);
}


int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <num_TAs> <rubric> <exam1> [...]\n", argv[0]);
        return 1;
    }

    int num_TAs = atoi(argv[1]);
    if (num_TAs < 2) {
        fprintf(stderr, "Need >= 2 TAs\n");
        return 1;
    }

    g_rubric_path = argv[2];
    g_exam_files = &argv[3];
    g_num_exams = argc - 3;

    printf("[MAIN] num_TAs=%d\n", num_TAs);

    
    key_t key = ftok(".", 'R');
    int shmid = shmget(key, sizeof(SharedData), IPC_CREAT | 0666);
    SharedData *shm = shmat(shmid, NULL, 0);

    memset(shm, 0, sizeof(SharedData));

    
    sem_unlink("/rubric_sem");
    sem_unlink("/questions_sem");
    sem_unlink("/loadexam_sem");
    sem_unlink("/print_sem");

    
    sem_rubric   = sem_open("/rubric_sem",    O_CREAT, 0666, 1);
    sem_questions = sem_open("/questions_sem", O_CREAT, 0666, 1);
    sem_loadexam  = sem_open("/loadexam_sem",  O_CREAT, 0666, 1);
    sem_print     = sem_open("/print_sem",     O_CREAT, 0666, 1);

    if (!sem_rubric || !sem_questions || !sem_loadexam || !sem_print) {
        perror("sem_open");
        exit(1);
    }

    load_rubric_from_file(shm);
    load_exam_from_file(shm, 0);

    
    for (int i = 0; i < num_TAs; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            ta_process(i, shm);
            shmdt(shm);
            exit(0);
        }
    }

    
    for (int i = 0; i < num_TAs; i++)
        wait(NULL);

    printf("[MAIN] Cleaning up...\n");

    
    sem_close(sem_rubric);
    sem_close(sem_questions);
    sem_close(sem_loadexam);
    sem_close(sem_print);

    sem_unlink("/rubric_sem");
    sem_unlink("/questions_sem");
    sem_unlink("/loadexam_sem");
    sem_unlink("/print_sem");

    
    shmdt(shm);
    shmctl(shmid, IPC_RMID, NULL);

    printf("[MAIN] Done.\n");
    return 0;
}
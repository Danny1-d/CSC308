
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define NUM_THREADS        6   /* Total threads to launch           */
#define MAX_SIMULTANEOUS   3   /* Counting semaphore: allow 3 at once */
#define INCREMENT_COUNT    100000

/* ── Shared counters ── */
long counter_mutex = 0;
long counter_sem   = 0;

/* ── Synchronisation primitives ── */
pthread_mutex_t mutex_lock;
sem_t           binary_sem;    /* Binary semaphore  (init = 1) */
sem_t           counting_sem;  /* Counting semaphore (init = 3) */

/* ══════════════════════════════════════════
 *  PART A: Protect counter using MUTEX
 * ══════════════════════════════════════════ */
void *thread_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex_lock);
        counter_mutex++;
        pthread_mutex_unlock(&mutex_lock);
    }
    return NULL;
}

/* ══════════════════════════════════════════
 *  PART B: Protect counter using SEMAPHORE
 * ══════════════════════════════════════════ */
void *thread_sem(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        sem_wait(&binary_sem);    /* P() - decrement, block if 0 */
        counter_sem++;
        sem_post(&binary_sem);    /* V() - increment, wake waiter */
    }
    return NULL;
}

/* ══════════════════════════════════════════
 *  PART C: Counting semaphore (resource pool)
 *  Allows MAX_SIMULTANEOUS threads at once
 * ══════════════════════════════════════════ */
int active_count = 0;   /* Track how many are in the "resource" zone */
pthread_mutex_t count_lock = PTHREAD_MUTEX_INITIALIZER;

void *thread_counting(void *arg) {
    int id = *((int *)arg);

    sem_wait(&counting_sem);       /* Acquire one of the 3 "slots"  */

    /* ── Inside the critical resource zone ── */
    pthread_mutex_lock(&count_lock);
    active_count++;
    printf("  Thread %d ENTERED  | Active: %d/%d\n", id, active_count, MAX_SIMULTANEOUS);
    pthread_mutex_unlock(&count_lock);

    sleep(1);   /* Simulate using the resource */

    pthread_mutex_lock(&count_lock);
    active_count--;
    printf("  Thread %d EXITED   | Active: %d/%d\n", id, active_count, MAX_SIMULTANEOUS);
    pthread_mutex_unlock(&count_lock);

    sem_post(&counting_sem);       /* Release the slot              */
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];
    int       thread_ids[NUM_THREADS];
    long      expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("==============================================\n");
    printf("  Practical 3: Semaphore vs Mutex Comparison  \n");
    printf("==============================================\n\n");

    /* ── Initialise ── */
    pthread_mutex_init(&mutex_lock, NULL);
    sem_init(&binary_sem,   0, 1);                /* Binary:   max 1 thread  */
    sem_init(&counting_sem, 0, MAX_SIMULTANEOUS); /* Counting: max 3 threads */

    /* ══ TEST A: MUTEX ══ */
    printf("--- Part A: Counter protected by MUTEX ---\n");
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, thread_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    printf("Expected : %ld\n", expected);
    printf("Got      : %ld  %s\n\n", counter_mutex,
           counter_mutex == expected ? "✓ Correct" : "✗ Race condition!");

    /* ══ TEST B: BINARY SEMAPHORE ══ */
    printf("--- Part B: Counter protected by BINARY SEMAPHORE ---\n");
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, thread_sem, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    printf("Expected : %ld\n", expected);
    printf("Got      : %ld  %s\n\n", counter_sem,
           counter_sem == expected ? "✓ Correct" : "✗ Race condition!");

    /* ══ TEST C: COUNTING SEMAPHORE (Resource Pool) ══ */
    printf("--- Part C: COUNTING SEMAPHORE (max %d threads simultaneously) ---\n",
           MAX_SIMULTANEOUS);
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        pthread_create(&threads[i], NULL, thread_counting, &thread_ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    /* ── Clean up ── */
    pthread_mutex_destroy(&mutex_lock);
    sem_destroy(&binary_sem);
    sem_destroy(&counting_sem);

    printf("\n==============================================\n");
    printf("Key Takeaway:\n");
    printf("  Mutex         → binary (0 or 1), simpler, ownership-based\n");
    printf("  Binary Sem    → binary (0 or 1), no ownership, more flexible\n");
    printf("  Counting Sem  → 0..N, ideal for resource pools\n");
    printf("\nDiscussion: Use counting semaphore when multiple instances\n");
    printf("of a resource exist (e.g. 3 DB connections, 5 printers).\n");
    printf("==============================================\n");

    return 0;
}

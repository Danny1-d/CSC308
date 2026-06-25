
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 5
#define INCREMENT_COUNT 100000

/* Shared counter and mutex */
long counter_with_mutex    = 0;
long counter_without_mutex = 0;
pthread_mutex_t lock;          /* The mutex lock variable */

/* Thread function WITH mutex protection */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&lock);    /* LOCK: only one thread enters at a time */
        counter_with_mutex++;
        pthread_mutex_unlock(&lock);  /* UNLOCK: next thread can now enter */
    }
    return NULL;
}

/* ── Thread function WITHOUT mutex (unsafe / race condition) ── */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        counter_without_mutex++;      /* No protection → race condition! */
    }
    return NULL;
}

int main() {
    pthread_t threads[NUM_THREADS];
    long expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("========================================\n");
    printf("  Practical 1: Mutex Lock Demonstration \n");
    printf("========================================\n");
    printf("Threads        : %d\n", NUM_THREADS);
    printf("Increments each: %d\n", INCREMENT_COUNT);
    printf("Expected total : %ld\n\n", expected);

    /* ── Step 1: Initialize the mutex ── */
    pthread_mutex_init(&lock, NULL);

    /* ══ TEST 1: WITH MUTEX ══ */
    printf("--- Running WITH mutex ---\n");
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Final counter (with mutex)   : %ld\n", counter_with_mutex);
    printf("Correct?                     : %s\n\n",
           counter_with_mutex == expected ? "YES ✓" : "NO ✗");

    /* ══ TEST 2: WITHOUT MUTEX ══ */
    printf("--- Running WITHOUT mutex ---\n");
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_without_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("Final counter (without mutex): %ld\n", counter_without_mutex);
    printf("Correct?                     : %s\n\n",
           counter_without_mutex == expected ? "YES ✓" : "NO ✗ (race condition!)");

    /* ── Step 5: Destroy the mutex ── */
    pthread_mutex_destroy(&lock);

    printf("========================================\n");
    printf("Key Functions Used:\n");
    printf("  pthread_mutex_init()    - initialise mutex\n");
    printf("  pthread_mutex_lock()    - acquire lock\n");
    printf("  pthread_mutex_unlock()  - release lock\n");
    printf("  pthread_mutex_destroy() - clean up\n");
    printf("========================================\n");

    return 0;
}

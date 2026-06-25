
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>   /* for sleep() */

#define BUFFER_SIZE  5   /* Circular buffer capacity (N) */
#define ITEMS_TOTAL  10  /* Total items to produce */

/* ── Circular buffer ── */
int   buffer[BUFFER_SIZE];
int   in  = 0;   /* Next slot to write into */
int   out = 0;   /* Next slot to read from  */

/* ── Three semaphores as per the slide ── */
sem_t mutex_sem;  /* Binary semaphore: mutual exclusion on buffer  (init = 1) */
sem_t empty_sem;  /* Counting semaphore: empty slots available     (init = N) */
sem_t full_sem;   /* Counting semaphore: filled slots available    (init = 0) */

/* ── Producer thread ── */
void *producer(void *arg) {
    for (int item = 1; item <= ITEMS_TOTAL; item++) {

        /* simulate production time */
        sleep(1);

        sem_wait(&empty_sem);          /* Wait for an empty slot     */
        sem_wait(&mutex_sem);          /* Enter critical section     */

        /* ── Produce: put item into buffer ── */
        buffer[in] = item;
        printf("[PRODUCER] Produced item %2d → buffer[%d]  ", item, in);
        in = (in + 1) % BUFFER_SIZE;  /* Advance circular pointer   */

        /* Show buffer status */
        printf("Buffer: [");
        for (int i = 0; i < BUFFER_SIZE; i++)
            printf("%2d", buffer[i]);
        printf(" ]\n");

        sem_post(&mutex_sem);          /* Leave critical section     */
        sem_post(&full_sem);           /* Signal: one more full slot */
    }
    return NULL;
}

/* ── Consumer thread ── */
void *consumer(void *arg) {
    for (int i = 0; i < ITEMS_TOTAL; i++) {

        sem_wait(&full_sem);           /* Wait for a filled slot     */
        sem_wait(&mutex_sem);          /* Enter critical section     */

        /* ── Consume: take item from buffer ── */
        int item = buffer[out];
        buffer[out] = 0;               /* Clear the slot visually    */
        printf("[CONSUMER] Consumed item %2d ← buffer[%d]  ", item, out);
        out = (out + 1) % BUFFER_SIZE;

        /* Show buffer status */
        printf("Buffer: [");
        for (int i = 0; i < BUFFER_SIZE; i++)
            printf("%2d", buffer[i]);
        printf(" ]\n");

        sem_post(&mutex_sem);          /* Leave critical section     */
        sem_post(&empty_sem);          /* Signal: one more empty slot*/

        /* simulate consumption time (slightly slower) */
        sleep(2);
    }
    return NULL;
}

int main() {
    pthread_t prod_thread, cons_thread;

    printf("============================================\n");
    printf("  Practical 2: Producer-Consumer Simulation \n");
    printf("============================================\n");
    printf("Buffer size : %d slots\n", BUFFER_SIZE);
    printf("Items total : %d\n\n", ITEMS_TOTAL);

    /* ── Step 1: Initialize semaphores ── */
    sem_init(&mutex_sem, 0, 1);           /* mutex    starts at 1 (unlocked) */
    sem_init(&empty_sem, 0, BUFFER_SIZE); /* empty    starts at N            */
    sem_init(&full_sem,  0, 0);           /* full     starts at 0            */

    /* ── Step 2 & 3: Create producer and consumer threads ── */
    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    /* Wait for both to finish */
    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    /* ── Destroy semaphores ── */
    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\n============================================\n");
    printf("Key Functions Used:\n");
    printf("  sem_init()    - initialise semaphore\n");
    printf("  sem_wait()    - decrement (P operation / wait)\n");
    printf("  sem_post()    - increment (V operation / signal)\n");
    printf("  sem_destroy() - clean up\n");
    printf("============================================\n");

    return 0;
}

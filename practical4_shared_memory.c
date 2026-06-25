
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>   /* CreateFileMapping, MapViewOfFile, CreateMutex */

#define SHM_NAME   "CSC308_SharedMemory"   /* Named shared memory object */
#define MUTEX_NAME "CSC308_Mutex"          /* Named mutex for sync        */
#define SHM_SIZE   1024                    /* Size in bytes               */

int main() {
    printf("==============================================\n");
    printf("  Practical 4: Shared Memory Programming     \n");
    printf("  (Windows: CreateFileMapping / MapViewOfFile)\n");
    printf("==============================================\n\n");

    /* Step 1: Create a named shared memory segment */
    HANDLE hMapFile = CreateFileMapping(
        INVALID_HANDLE_VALUE,   /* Use paging file (no real file needed) */
        NULL,                   /* Default security                       */
        PAGE_READWRITE,         /* Read + write access                    */
        0,                      /* High-order DWORD of size               */
        SHM_SIZE,               /* Low-order DWORD of size                */
        SHM_NAME                /* Name so other processes can find it    */
    );

    if (hMapFile == NULL) {
        printf("CreateFileMapping failed: %lu\n", GetLastError());
        return 1;
    }
    printf("[MAIN]   Shared memory segment created (%d bytes)\n", SHM_SIZE);

    /* ── Step 2: Attach (map) shared memory into this process ── */
    char *shm_ptr = (char *)MapViewOfFile(
        hMapFile,               /* Handle from CreateFileMapping */
        FILE_MAP_ALL_ACCESS,    /* Read + write                  */
        0, 0,                   /* Offset (start from beginning) */
        SHM_SIZE
    );

    if (shm_ptr == NULL) {
        printf("MapViewOfFile failed: %lu\n", GetLastError());
        CloseHandle(hMapFile);
        return 1;
    }
    printf("[MAIN]   Shared memory attached to address space\n\n");

    /* ── Create a named mutex for synchronisation ── */
    HANDLE hMutex = CreateMutex(NULL, FALSE, MUTEX_NAME);

    /* ══════════════════════════════════════
     *  Simulate PARENT process: WRITE
     * ══════════════════════════════════════ */
    printf("[PARENT] Acquiring mutex before writing...\n");
    WaitForSingleObject(hMutex, INFINITE);   /* Lock */

    /* ── Step 3: Write data into shared memory ── */
    const char *message = "Hello from Parent via Shared Memory!";
    strncpy(shm_ptr, message, SHM_SIZE - 1);
    printf("[PARENT] Wrote to shared memory: \"%s\"\n", shm_ptr);

    ReleaseMutex(hMutex);                    /* Unlock */
    printf("[PARENT] Mutex released\n\n");

    /* ══════════════════════════════════════
     *  Simulate CHILD process: READ
     * ══════════════════════════════════════ */
    printf("[CHILD]  Acquiring mutex before reading...\n");
    WaitForSingleObject(hMutex, INFINITE);   /* Lock */

    /* ── Step 3: Read data from shared memory ── */
    printf("[CHILD]  Read from shared memory: \"%s\"\n", shm_ptr);

    ReleaseMutex(hMutex);                    /* Unlock */
    printf("[CHILD]  Mutex released\n\n");

    /* ── Step 5: Detach and clean up ── */
    UnmapViewOfFile(shm_ptr);                /* Equivalent to shmdt()         */
    CloseHandle(hMapFile);                   /* Equivalent to shmctl(IPC_RMID) */
    CloseHandle(hMutex);
    printf("[MAIN]   Shared memory detached and removed\n");

    printf("\n==============================================\n");
    printf("Windows API       ->  Linux Equivalent:\n");
    printf("  CreateFileMapping  ->  shmget()\n");
    printf("  MapViewOfFile      ->  shmat()\n");
    printf("  UnmapViewOfFile    ->  shmdt()\n");
    printf("  CloseHandle        ->  shmctl(IPC_RMID)\n");
    printf("  CreateMutex        ->  sem_open()\n");
    printf("\nApplications: Database servers, Web servers,\n");
    printf("Scientific computing, Real-time systems\n");
    printf("==============================================\n");

    return 0;
}
/*
Implement a program where multiple worker processes update counters in shared memory and a master process aggregates results.
*/
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define FTOK_PATH   "shmfile"   // key file
#define FTOK_PROJID 65
#define NUM_WORKERS 4
#define ITERATIONS  1000

typedef struct{
     int count[NUM_WORKERS];
}Payload;

void die(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

int main(int argc,char **argv)
{
    FILE *f = fopen(FTOK_PATH,"ab");
    if(!f)
    {
        die("open");
    }
   fclose(f);

   key_t key = ftok(FTOK_PATH,FTOK_PROJID);
   if(key == (key_t)-1) die("ftok");

   int shmid = shmget(key,sizeof(Payload),IPC_CREAT|0666);
   if(shmid == -1) die("shmget");

   Payload *payload = shmat(shmid,NULL,0);
   if(payload == (void *)-1) die("shmat");

   //initialise count
   for(int i=0;i<NUM_WORKERS;i++)
   {
    payload->count[i] = 0;
   }

    printf("Master starting %d workers...\n", NUM_WORKERS);

    //fork workers

    for(int i = 0;i<NUM_WORKERS;i++)
    {
        pid_t pid = fork();
        if(pid<0) die("fork");
        if(pid == 0)
        {
            for(int j = 0;j<ITERATIONS;j++)
            {
                payload->count[i]++;
            }
            printf("Worker %d Done.\n",i);
            shmdt(payload);
            exit(1);
        }
    }

    //wait for all workers
    for(int i = 0;i<NUM_WORKERS;i++)
    {
        wait(NULL);
    }

    long total = 0;
     for (int i = 0; i < NUM_WORKERS; i++) {
        printf("Master Worker %d counter = %d\n", i, payload->count[i]);
        total += payload->count[i];
    }
    printf("Master Total = %ld (expected %ld)\n", total, (long)NUM_WORKERS * ITERATIONS);

    
    if (shmdt(payload) == -1) die("shmdt");
    if (shmctl(shmid, IPC_RMID, NULL) == -1) die("shmctl");

    printf("Master Cleaned up shared memory.\n");
    return 0;

    }

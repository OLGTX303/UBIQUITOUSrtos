#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define NTHREADS 4
#define ITERATIONS 250000
static volatile uint64_t shared_samples;
static pthread_mutex_t samples_lock;
static int protect;
static void *writer(void *arg){(void)arg;for(unsigned i=0;i<ITERATIONS;i++){if(protect)pthread_mutex_lock(&samples_lock);shared_samples++;if(protect)pthread_mutex_unlock(&samples_lock);}return NULL;}
int main(int argc,char **argv){protect=(argc>1&&strcmp(argv[1],"resolved")==0);shared_samples=0;pthread_mutex_init(&samples_lock,NULL);pthread_t t[NTHREADS];for(int i=0;i<NTHREADS;i++)pthread_create(&t[i],NULL,writer,NULL);for(int i=0;i<NTHREADS;i++)pthread_join(t[i],NULL);uint64_t expected=(uint64_t)NTHREADS*ITERATIONS;printf("RACE_DEMO mode=%s expected=%llu observed=%llu result=%s\n",protect?"mutex-protected":"baseline unsynchronized",(unsigned long long)expected,(unsigned long long)shared_samples,shared_samples==expected?"PASS":"LOST UPDATES");pthread_mutex_destroy(&samples_lock);return shared_samples==expected?0:2;}

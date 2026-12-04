#define _QNX_SOURCE 1
#include <pthread.h>
#include <sys/neutrino.h>
#include <stdint.h>
#include <sched.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
static pthread_mutex_t shared_lock,gate_lock;static pthread_cond_t gate_cond;static int low_holds_lock,high_ready;
static void stamp(struct timespec *t){clock_gettime(CLOCK_MONOTONIC,t);}
static double elapsed_ms(struct timespec a,struct timespec b){return (b.tv_sec-a.tv_sec)*1000.0+(b.tv_nsec-a.tv_nsec)/1000000.0;}
static void pin_cpu0(const char *name){int rc=ThreadCtl(_NTO_TCTL_RUNMASK,(void *)(uintptr_t)1);if(rc==-1)printf("%s: CPU affinity pin failed (%s)\n",name,strerror(errno));}
static void set_fifo(int priority,const char *name){pin_cpu0(name);struct sched_param p;p.sched_priority=priority;int rc=pthread_setschedparam(pthread_self(),SCHED_FIFO,&p);if(rc)printf("%s: SCHED_FIFO priority %d unavailable (%s); host/guest policy may limit this demonstration\n",name,priority,strerror(rc));}
static void *low_task(void *arg){(void)arg;set_fifo(10,"low");pthread_mutex_lock(&shared_lock);pthread_mutex_lock(&gate_lock);low_holds_lock=1;pthread_cond_signal(&gate_cond);pthread_mutex_unlock(&gate_lock);puts("LOW: acquired shared lock; CPU-bound critical section (600 ms)");fflush(stdout);struct timespec begin,now;stamp(&begin);volatile unsigned long work=0;do{for(int i=0;i<10000;i++)work=work*1664525u+1013904223u;stamp(&now);}while(elapsed_ms(begin,now)<600.0);(void)work;pthread_mutex_unlock(&shared_lock);puts("LOW: released shared lock");return NULL;}
static void *high_task(void *arg){int fifo=*(int*)arg;struct timespec delay={0,80000000};nanosleep(&delay,NULL);set_fifo(30,"controller");pthread_mutex_lock(&gate_lock);high_ready=1;pthread_cond_signal(&gate_cond);pthread_mutex_unlock(&gate_lock);struct timespec a,b;stamp(&a);pthread_mutex_lock(&shared_lock);stamp(&b);printf("CONTROLLER: waited %.3f ms for shared lock (%s run)\n",elapsed_ms(a,b),fifo?"SCHED_FIFO requested":"default policy");pthread_mutex_unlock(&shared_lock);return NULL;}
static void *medium_task(void *arg){(void)arg;struct timespec delay={0,110000000};nanosleep(&delay,NULL);set_fifo(20,"medium");struct timespec start,now;stamp(&start);volatile unsigned long x=0;do{for(int i=0;i<10000;i++)x=x*1664525u+1013904223u;stamp(&now);}while(elapsed_ms(start,now)<800.0);(void)x;puts("MEDIUM: CPU-load burst completed");return NULL;}
int main(int argc,char **argv){int inherit=(argc>1&&strcmp(argv[1],"inherit")==0);pthread_mutexattr_t ma;pthread_mutexattr_init(&ma);pthread_mutexattr_setprotocol(&ma,inherit?PTHREAD_PRIO_INHERIT:PTHREAD_PRIO_NONE);pthread_mutex_init(&shared_lock,&ma);pthread_mutexattr_destroy(&ma);pthread_mutex_init(&gate_lock,NULL);pthread_cond_init(&gate_cond,NULL);pthread_t low,high,medium;int fifo=1;printf("PRIORITY_INVERSION mode=%s; low=10 medium=20 controller=30\n",inherit?"PTHREAD_PRIO_INHERIT":"baseline PTHREAD_PRIO_NONE");pthread_create(&low,NULL,low_task,&fifo);pthread_mutex_lock(&gate_lock);while(!low_holds_lock)pthread_cond_wait(&gate_cond,&gate_lock);pthread_mutex_unlock(&gate_lock);pthread_create(&high,NULL,high_task,&fifo);pthread_mutex_lock(&gate_lock);while(!high_ready)pthread_cond_wait(&gate_cond,&gate_lock);pthread_mutex_unlock(&gate_lock);pthread_create(&medium,NULL,medium_task,&fifo);pthread_join(low,NULL);pthread_join(high,NULL);pthread_join(medium,NULL);pthread_cond_destroy(&gate_cond);pthread_mutex_destroy(&gate_lock);pthread_mutex_destroy(&shared_lock);return 0;}







#define _QNX_SOURCE 1
#include "common.h"
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <signal.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <math.h>
int main(void){
    int coid=-1;for(int n=0;n<30&&coid<0;n++){coid=name_open(BROKER_NAME,0);if(coid<0)sleep(1);}if(coid<0){perror("name_open broker");return 1;}
    sigset_t set;sigemptyset(&set);sigaddset(&set,SIGALRM);pthread_sigmask(SIG_BLOCK,&set,NULL);
    struct sigevent ev;memset(&ev,0,sizeof ev);ev.sigev_notify=SIGEV_SIGNAL;ev.sigev_signo=SIGALRM;timer_t tid;
    if(timer_create(CLOCK_MONOTONIC,&ev,&tid)==-1){perror("timer_create");return 1;}
    struct itimerspec its;memset(&its,0,sizeof its);its.it_value.tv_nsec=100000000;its.it_interval.tv_nsec=100000000;
    if(timer_settime(tid,0,&its,NULL)==-1){perror("timer_settime");return 1;}
    puts("SENSOR_READY timer=100ms anchors=4");fflush(stdout);
    const double ax[ANCHORS]={0,10,0,10},ay[ANCHORS]={0,0,10,10};
    for(uint32_t seq=1;seq<=MAX_FRAMES;seq++){
      int sig=0;sigwait(&set,&sig);double x=1.0+0.08*(seq%40),y=2.0+0.4*sin(seq*0.12);
      RangeMsg m;memset(&m,0,sizeof m);m.type=MSG_RANGE;m.token=AUTH_TOKEN;m.seq=seq;m.truth_x=x;m.truth_y=y;
      for(int i=0;i<ANCHORS;i++){double dx=x-ax[i],dy=y-ay[i];m.range[i]=sqrt(dx*dx+dy*dy)+0.008*((int)(seq*(i+3)%7)-3);}
      if(seq%5==0){m.range[2]+=0.9;m.nlos_mask=(1u<<2);}
      m.checksum=range_checksum(&m);PositionReply out;if(MsgSend(coid,&m,sizeof m,&out,sizeof out)==-1){perror("range MsgSend");break;}
      printf("SENSOR seq=%u truth=(%.3f,%.3f)\n",seq,x,y);fflush(stdout);
    }
    struct {int type;uint32_t token,seq;} stop={MSG_STOP,0,MAX_FRAMES};MsgSend(coid,&stop,sizeof stop,NULL,0);timer_delete(tid);name_close(coid);return 0;
}



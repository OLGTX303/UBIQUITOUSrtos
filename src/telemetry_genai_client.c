#define _QNX_SOURCE 1
#include "common.h"
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <stdio.h>
#include <unistd.h>
int main(void){int coid=-1;for(int i=0;i<30&&coid<0;i++){coid=name_open(BROKER_NAME,0);if(coid<0)sleep(1);}if(coid<0){perror("name_open broker");return 1;}for(unsigned i=1;i<=8;i++){TelemetryMsg m={MSG_TELEMETRY,i,(i*3)%7};Ack a;if(MsgSend(coid,&m,sizeof m,&a,sizeof a)==-1){perror("telemetry MsgSend");break;}printf("{\"kind\":\"telemetry\",\"seq\":%u,\"queue_depth\":%u}\n",i,m.queue_depth);fflush(stdout);usleep(500000);}name_close(coid);return 0;}

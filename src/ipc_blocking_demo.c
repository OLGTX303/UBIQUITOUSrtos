#define _QNX_SOURCE 1
#include <sys/neutrino.h>
#include <sys/netmgr.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define FRAMES 5
#define DEADLINE_MS 100.0
typedef struct{int type;uint32_t seq;int resolved;} Request;
typedef struct{int ok;} Reply;
static int chid,mode_resolved;static pthread_t deferred[FRAMES];static uint32_t deferred_seq[FRAMES];
static double ms(struct timespec a,struct timespec b){return (b.tv_sec-a.tv_sec)*1000.0+(b.tv_nsec-a.tv_nsec)/1000000.0;}
static void *slow_telemetry(void *p){uint32_t seq=*(uint32_t*)p;struct timespec d={0,150000000};nanosleep(&d,NULL);printf("DEFERRED telemetry complete seq=%u\n",seq);return NULL;}
static void *server(void *unused){(void)unused;for(int i=0;i<FRAMES;i++){Request req;int id=MsgReceive(chid,&req,sizeof req,NULL);if(id<0)break;if(id==0)continue;Reply reply={1};if(!mode_resolved){struct timespec d={0,150000000};nanosleep(&d,NULL);}MsgReply(id,EOK,&reply,sizeof reply);if(mode_resolved){deferred_seq[i]=req.seq;pthread_create(&deferred[i],NULL,slow_telemetry,&deferred_seq[i]);}}return NULL;}
int main(int argc,char **argv){mode_resolved=argc>1&&argv[1][0]=='r';chid=ChannelCreate(0);if(chid<0){perror("ChannelCreate");return 1;}pthread_t st;pthread_create(&st,NULL,server,NULL);struct timespec init={0,20000000};nanosleep(&init,NULL);int coid=ConnectAttach(ND_LOCAL_NODE,getpid(),chid,_NTO_SIDE_CHANNEL,0);if(coid<0){perror("ConnectAttach");return 1;}double max=0;int misses=0;printf("IPC_BLOCKING mode=%s period=100ms deadline=100ms\n",mode_resolved?"reply-first/defer-analytics":"baseline/synchronous analytics");for(uint32_t i=1;i<=FRAMES;i++){Request q={1,i,mode_resolved};Reply r;struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);if(MsgSend(coid,&q,sizeof q,&r,sizeof r)==-1){perror("MsgSend");break;}clock_gettime(CLOCK_MONOTONIC,&b);double elapsed=ms(a,b);if(elapsed>max)max=elapsed;if(elapsed>DEADLINE_MS)misses++;printf("CLIENT seq=%u MsgSend_wait=%.3fms deadline=%s\n",i,elapsed,elapsed>DEADLINE_MS?"MISS":"met");}pthread_join(st,NULL);for(int i=0;i<FRAMES;i++)if(mode_resolved)pthread_join(deferred[i],NULL);printf("IPC_SUMMARY max_wait=%.3fms deadline_misses=%d/%d\n",max,misses,FRAMES);ConnectDetach(coid);ChannelDestroy(chid);return 0;}

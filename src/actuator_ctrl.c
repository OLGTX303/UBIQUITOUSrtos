#define _QNX_SOURCE 1
#include "common.h"
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <pthread.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sched.h>
static pthread_mutex_t state_lock;static double last_x,last_y;static uint32_t last_seq;static int stopping;static struct timespec last_update;
static void set_controller_priority(void){struct sched_param sp;sp.sched_priority=sched_get_priority_max(SCHED_FIFO);int rc=pthread_setschedparam(pthread_self(),SCHED_FIFO,&sp);if(rc)printf("CONTROLLER_PRIORITY: SCHED_FIFO unavailable (%s); using inherited policy\\n",strerror(rc));else printf("CONTROLLER_PRIORITY: SCHED_FIFO priority=%d\\n",sp.sched_priority);}
static long age_ms(struct timespec a,struct timespec b){return (b.tv_sec-a.tv_sec)*1000+(b.tv_nsec-a.tv_nsec)/1000000;}
static void *watchdog(void *unused){(void)unused;int reported=0;for(;;){struct timespec pause={0,100000000},now;nanosleep(&pause,NULL);clock_gettime(CLOCK_MONOTONIC,&now);pthread_mutex_lock(&state_lock);int stop=stopping;long age=age_ms(last_update,now);uint32_t seq=last_seq;pthread_mutex_unlock(&state_lock);if(stop)break;if(seq>0&&age>300){if(!reported){printf("WATCHDOG: sensor stream stale (%ld ms); safe state retained\n",age);fflush(stdout);reported=1;}}else reported=0;}return NULL;}
int main(void){name_attach_t *a=name_attach(NULL,ACTUATOR_NAME,0);if(!a){perror("name_attach actuator");return 1;}pthread_mutexattr_t ma;pthread_mutexattr_init(&ma);pthread_mutexattr_setprotocol(&ma,PTHREAD_PRIO_INHERIT);pthread_mutex_init(&state_lock,&ma);pthread_mutexattr_destroy(&ma);clock_gettime(CLOCK_MONOTONIC,&last_update);pthread_t wd;pthread_create(&wd,NULL,watchdog,NULL);set_controller_priority();puts("ACTUATOR_READY watchdog=300ms mutex=PRIO_INHERIT");fflush(stdout);
 for(;;){ControlMsg m;int rcvid=MsgReceive(a->chid,&m,sizeof m,NULL);if(rcvid<0){perror("MsgReceive actuator");break;}if(rcvid==0)continue;Ack ack={1};if(m.type==MSG_CONTROL_STOP){pthread_mutex_lock(&state_lock);stopping=1;pthread_mutex_unlock(&state_lock);MsgReply(rcvid,EOK,&ack,sizeof ack);break;}if(m.type==MSG_CONTROL){pthread_mutex_lock(&state_lock);last_seq=m.seq;last_x=m.x;last_y=m.y;clock_gettime(CLOCK_MONOTONIC,&last_update);pthread_mutex_unlock(&state_lock);int safe=(m.x<0.0||m.x>10.0||m.y<0.0||m.y>10.0);printf("CONTROL seq=%u position=(%.3f,%.3f) action=%s\n",m.seq,m.x,m.y,safe?"SAFE_STOP":"TRACK");fflush(stdout);MsgReply(rcvid,EOK,&ack,sizeof ack);continue;}MsgError(rcvid,EINVAL);}
 pthread_join(wd,NULL);name_detach(a,0);puts("ACTUATOR_STOPPED");return 0;}


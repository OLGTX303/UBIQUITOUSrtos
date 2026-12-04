#define _QNX_SOURCE 1
#include "common.h"
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <time.h>
static double pos_error(double x,double y,double tx,double ty){double dx=x-tx,dy=y-ty;return sqrt(dx*dx+dy*dy);}
int main(void){
 name_attach_t *a=name_attach(NULL,BROKER_NAME,0);if(!a){perror("name_attach broker");return 1;}
 int act=name_open(ACTUATOR_NAME,0);if(act<0)perror("name_open actuator");FILE *csv=fopen("uwb_results.csv","w");if(csv)fprintf(csv,"seq,nlos_mask,raw_error_m,corrected_error_m,processing_us\n");
 double sum_raw=0,sum_fixed=0,max_us=0;unsigned n=0;puts("BROKER_READY greenhouse_broker");fflush(stdout);
 for(;;){union{RangeMsg range;TelemetryMsg telemetry;struct{int type;}header;}u;memset(&u,0,sizeof u);struct _msg_info info;int rcvid=MsgReceive(a->chid,&u,sizeof u,&info);if(rcvid<0){perror("MsgReceive");break;}if(rcvid==0)continue;
  if(u.header.type==MSG_STOP){if(act>=0){ControlMsg c={MSG_CONTROL_STOP,u.range.seq,0,0,1};Ack ack;MsgSend(act,&c,sizeof c,&ack,sizeof ack);name_close(act);}MsgReply(rcvid,EOK,NULL,0);break;}
  if(u.header.type==MSG_RANGE){RangeMsg *m=&u.range;struct timespec t0,t1;clock_gettime(CLOCK_MONOTONIC,&t0);PositionReply out;memset(&out,0,sizeof out);out.type=MSG_RANGE;out.seq=m->seq;out.truth_x=m->truth_x;out.truth_y=m->truth_y;
   if(m->token!=AUTH_TOKEN||m->checksum!=range_checksum(m)){MsgReply(rcvid,EPERM,NULL,0);continue;}
   estimate_xy(m->range,-1,&out.raw_x,&out.raw_y);int omitted=-1;for(int i=0;i<ANCHORS;i++)if(m->nlos_mask&(1u<<i)){omitted=i;break;}
   if(omitted>=0&&estimate_xy(m->range,omitted,&out.fixed_x,&out.fixed_y)==0)out.outlier_rejected=1;else{out.fixed_x=out.raw_x;out.fixed_y=out.raw_y;}
   clock_gettime(CLOCK_MONOTONIC,&t1);double us=(t1.tv_sec-t0.tv_sec)*1000000.0+(t1.tv_nsec-t0.tv_nsec)/1000.0;if(us>max_us)max_us=us;
   double er=pos_error(out.raw_x,out.raw_y,m->truth_x,m->truth_y),ef=pos_error(out.fixed_x,out.fixed_y,m->truth_x,m->truth_y);sum_raw+=er*er;sum_fixed+=ef*ef;n++;
   if(csv){fprintf(csv,"%u,%u,%.6f,%.6f,%.3f\n",m->seq,m->nlos_mask,er,ef,us);fflush(csv);}
   if(act>=0){ControlMsg c={MSG_CONTROL,m->seq,out.fixed_x,out.fixed_y,0};Ack ack;if(MsgSend(act,&c,sizeof c,&ack,sizeof ack)==-1)perror("control MsgSend");}
   printf("seq=%u raw=(%.3f,%.3f) corrected=(%.3f,%.3f) truth=(%.3f,%.3f) nlos=%d raw_err=%.3fm fixed_err=%.3fm\n",m->seq,out.raw_x,out.raw_y,out.fixed_x,out.fixed_y,m->truth_x,m->truth_y,out.outlier_rejected,er,ef);fflush(stdout);MsgReply(rcvid,EOK,&out,sizeof out);continue;
  }
  if(u.header.type==MSG_TELEMETRY){printf("TELEMETRY seq=%u q=%u\n",u.telemetry.seq,u.telemetry.queue_depth);fflush(stdout);Ack ack={1};MsgReply(rcvid,EOK,&ack,sizeof ack);continue;}
  MsgError(rcvid,EINVAL);
 }
 if(csv){fclose(csv);}  if(n){printf("SUMMARY frames=%u raw_RMSE=%.4fm corrected_RMSE=%.4fm broker_max_processing=%.3fus\n",n,sqrt(sum_raw/n),sqrt(sum_fixed/n),max_us);}
 name_detach(a,0);puts("BROKER_STOPPED");return 0;
}



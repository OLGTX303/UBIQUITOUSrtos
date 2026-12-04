#include "common.h"
#include <string.h>
uint32_t range_checksum(const RangeMsg *m) {
    uint32_t h = 2166136261u;
    h = (h ^ m->token) * 16777619u; h = (h ^ m->seq) * 16777619u; h = (h ^ m->nlos_mask) * 16777619u;
    for (int i=0;i<ANCHORS;i++) { uint64_t bits; memcpy(&bits,&m->range[i],sizeof bits); h=(h^(uint32_t)bits)*16777619u; h=(h^(uint32_t)(bits>>32))*16777619u; }
    return h;
}
int estimate_xy(const double r[ANCHORS], int omit, double *x, double *y) {
    const double ax[ANCHORS]={0,10,0,10}, ay[ANCHORS]={0,0,10,10};
    int ref=-1; for(int i=0;i<ANCHORS;i++) if(i!=omit){ref=i;break;}
    if(ref<0)return -1;
    double a=0,b=0,c=0,d=0,e=0; int n=0;
    for(int i=0;i<ANCHORS;i++) { if(i==omit || i==ref)continue;
        double u=2*(ax[i]-ax[ref]), v=2*(ay[i]-ay[ref]);
        double z=r[ref]*r[ref]-r[i]*r[i]+ax[i]*ax[i]+ay[i]*ay[i]-ax[ref]*ax[ref]-ay[ref]*ay[ref];
        a+=u*u; b+=u*v; c+=v*v; d+=u*z; e+=v*z; n++;
    }
    double det=a*c-b*b; if(n<2 || det<1e-9)return -1;
    *x=(d*c-b*e)/det; *y=(a*e-b*d)/det; return 0;
}


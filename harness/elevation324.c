/* Synthetic vehicle poses for the production multi-axis pitch test.
   Build with gcc -I. harness/elevation324.c -o elevation324 -lm */
#include <assert.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define TUR_CAND_MAX 5
typedef struct {int index,row,local;}TurPath;
typedef struct {int dummy;}VehicleInfo;
struct {int nc;struct {TurPath path;}cand[5];} S;
static float sample[5][3],head[5][3];
static int missing;
static int tur_matrix(uint32_t veh,const TurPath *path,const VehicleInfo *vi,float *m){
 if(path->index==missing)return 0;
 for(int j=0;j<3;j++){int i=4*((j+2)%3);m[i]=head[path->index][j];m[i+1]=sample[path->index][j];}
 return 1;
}
static void rel_of(float *f,int local,const VehicleInfo *vi,float *yaw,float *p){*yaw=f[0];*p=f[1];}
#include "runtime/elevation.inc"
static int run(int axis,float sign,int mode){
 float response=0;TurPath path={0};VehicleInfo v={0};S.nc=5;
 int ok=0;float pulse[]={0,0,.074f,-.015f};
 memset(head,0,sizeof head);
 for(int i=0;i<4;i++){
  memset(sample,0,sizeof sample);missing=-1;
  for(int j=0;j<S.nc;j++)S.cand[j].path.index=j;
  sample[1][0]=.24f*i; /* faster unrelated part */
  sample[2][2]=pulse[i]*2;head[2][2]=i*.35f;
  sample[3][1]=i==1?.09f:pulse[i]; /* unstable baseline */
  if(mode==1 && i==2)missing=4;
  if(mode==2 && i==3)head[4][axis]=.4f;
  sample[4][axis]=mode==3?0:pulse[i]*sign;
  ok=tur_elevation(1,&v,i,1,&path,&response);
  if(i!=3)assert(!ok);
 }
 if(ok)assert(path.index==4 && path.row==axis && response==sign);
 return ok;
}
int main(void){
 for(int i=0;i<3;i++){
  assert(run(i,1,0));assert(run(i,-1,0));
  assert(!run(i,1,1));assert(!run(i,1,2));assert(!run(i,1,3));
 }
 puts("PASS 15 elevation cases");
}

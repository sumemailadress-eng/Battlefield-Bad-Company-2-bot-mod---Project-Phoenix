"""Run production pass planning and MG policy against controlled road layouts."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parent.parent
s=(root/'runtime/bots.c').read_text()
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)
 (p/'plan.inc').write_text(s[s.index('static int veh_bypass_plan('):s.index('static float convoy_gap(')])
 (p/'tests.c').write_text(r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#define MAX_BOTS 4
#define VK_GROUND 1
#define BS_ALIVE 1
#define VR_DRIVER 1
typedef struct {int kind;unsigned entity;char *name;float pos[3],heading;}VehicleInfo;
typedef struct {int team,used,state,vehRole,bypassN,bypassI,bypassSide,passBlocked;
 unsigned vehicle,trafEnt;float bypass[3][3],laneSide,passBest;
 double bypassUntil,bypassTryAt,passProbe,passHeld,trafAt;}Bot;
Bot g_bots[4];VehicleInfo block={1,12,"T90",{0,0,18}};
int occupied,unsteady,wall;
float edge=30,limit=60;
#define name_has(a,b) strstr(a,b)
#define veh_armoured(n) 1
#define veh_size(n,w,l) (*(w)=2,*(l)=3.8f)
#define veh_info(e) (&block)
#define world_vehicle_read(id,o) (*(o)=block,1)
#define lane_has_vehicle(a,b,w,s,i) occupied
#define rn_leg(team,a,b) ((b)[2]<limit)
#define navg_drive_line_ok(a,b) (fabsf((b)[0])<=edge)
#define tracks_supported(a,b,w) (!unsteady)
#define body_clear(a,b,w,o,r) (!wall || (b)[0]<=0)
#define route_point_at(b,a,d,c) ((c)[0]=(c)[1]=0,(c)[2]=(d))
#define dist2d(a,b) hypotf((a)[0]-(b)[0],(a)[2]-(b)[2])
#define heading_to(a,b) 0
#include "runtime/mg325.inc"
#include "runtime/convoy325.inc"
#include "plan.inc"
int main(void){
 VehicleInfo v={1,11,"ABRAMS",{0}};Bot *b=g_bots;
 b->team=1;b->vehicle=11;b->trafEnt=12;b->used=b->state=b->vehRole=1;
 #define PLAN veh_bypass_plan(b,&v,2,block.pos,2,3.8,18)
 assert(PLAN==1);wall=1;assert(PLAN==-1);wall=0;
 edge=5;assert(PLAN==-1);edge=4;assert(!PLAN);edge=30;
 limit=24;assert(!PLAN);limit=60;unsteady=1;assert(!PLAN);unsteady=0;
 occupied=1;assert(!PLAN);occupied=0;assert(PLAN==-1);
 b->bypassUntil=20;g_bots[1].team=1;assert(pass_claimed(g_bots+1,12,10));
 assert(!pass_claimed(g_bots+1,12,21));assert(pass_clear(b,&v,1,0,2));
 /* Exercise every leg for a stopped tank, then put the leader into the merge. */
 for(int j=0;j<3;j++){
    b->bypassI=j;b->passProbe=0;
    float x0=v.pos[0],z0=v.pos[2],dx=b->bypass[j][0]-x0,dz=b->bypass[j][2]-z0;
    for(int k=1;k<=10;k++){
        v.pos[0]=x0+dx*k*.1f;v.pos[2]=z0+dz*k*.1f;
        b->passProbe=0;
        if(!pass_clear(b,&v,1,atan2f(dx,dz),3)){fprintf(stderr,"leg %d step %d pos %.1f %.1f\n",j,k,v.pos[0],v.pos[2]);return 1;}
        assert(fabsf(v.pos[0])>=4 || fabsf(v.pos[2]-18)>7.6f);
    }
 }
 block.pos[2]=v.pos[2]+4;b->passProbe=0;
 assert(!pass_clear(b,&v,1.5,0,2));
 block.pos[2]=18;b->passHeld=0;
 occupied=1;assert(!pass_clear(b,&v,2,0,2));assert(!pass_clear(b,&v,4,0,2));assert(!b->bypassN);
 assert(pass_delay(1,1,1)<4 && pass_radius(1,0)<2);
 assert(armour_mg(&v,1) && armour_mg(&block,1) && !armour_mg(&v,0));
 assert(mg_height(v.name)>mg_height(block.name));
 assert(mg_priority(46,46,1,0,0)<mg_priority(40,40,0,0,0));
 assert(!mg_delay(35) && mg_scan(0)<.1);
 double end=0;assert(mg_burst(1,&end,50));assert(!mg_burst(2.27,&end,50));assert(mg_burst(2.32,&end,50));
 puts("PASS tank passing, shoulder width, route limits, moving traffic, MG threat priority and burst timing");
}
''')
 subprocess.run(['gcc','-I',str(root),str(p/'tests.c'),'-lm','-o',str(p/'tests.exe')],check=True)
 subprocess.run([str(p/'tests.exe')],check=True)

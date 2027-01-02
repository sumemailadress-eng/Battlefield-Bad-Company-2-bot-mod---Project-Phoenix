#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
enum{MAX_BOTS=6,VK_HELI=1,VK_GROUND,VR_PASSENGER,BS_ALIVE,VR_NONE=0,EQ_IDLE=0,HS_GROUND=0,CHAT_AIRCREW=0,BC2_EiaThrottle=0};
typedef struct {int team,transformValid,health;float position[3];} BC2ObservedPlayer;
typedef struct {int isObj,armed,owner;char *name;float pos[3];} CapturePoint;
typedef struct {int kind,seats;char *name;unsigned entity;float pos[3],up[3];}VehicleInfo;
typedef struct {
 float path[48];int pastEnd;double vehParkAt,extendCheck;int used,state,seat,vehRole,team,crewBoard,armStart,reviveP,repairVeh,swimHave,visible,eqState,ridePlayer,aFlag,rushSlot,pathLen,viaOn,owOn,holding,hState;
 unsigned vehicle,soldier,player,tTgtRef;
 double pushCheck,pushRetry,pushUntil,vehSince,vehEnterUntil,vehCheckAt,pathAt,exitBlockUntil,rushUntilJob,nextChat,hStateAt,vehProgressAt,nextShell;
 float levels[1],pos[3],tTarget[3];char *name;
}Bot;
Bot g_bots[MAX_BOTS];
struct{int cpCount,humans[4],levelSerial;CapturePoint cps[2];struct{int count;BC2ObservedPlayer players[3];}obs;}g_world;
struct{int helicopters,botChat;}g_cfg={1,1};
unsigned seats[4],ctl[10];
int chat,terrain,ally,occupied;
#define rt_log(...) ((void)0)
#define eng_vehicle_occupant(c,s) seats[s]
#define eng_player_controlled(p) ctl[p]
#define player_team(p) 1
#define name_has(a,b) (strstr(a,b)!=NULL)
#define is_attack_helicopter(n) name_has(n,"APACHE")
#define live_gun_target(...) 1
#define blast_clear(...) 1
#define bot_chat(b,t,e,s) (chat++,b->nextChat=t+45)
float dist3(const float*a,const float*b){return hypotf(hypotf(a[0]-b[0],a[2]-b[2]),a[1]-b[1]);}
#define dist2d dist3
int eng_ray(float*a,float*e,float*p,float*n){
 memcpy(p,a,12);n[0]=n[2]=0;n[1]=1;
 if(terrain==6 || terrain==7){n[1]=0;return terrain==7 || a[1]<1;}
 if(terrain>=4){n[1]=0;n[2]=a[2]<e[2]?-1:1;p[2]=a[2]<e[2]?49:terrain==4?49.3f:51;return 1;}
 p[1]=terrain==1?.45f*a[2]:terrain==2?(a[2]>.1f?.43f:0):0;
 return terrain!=3 || a[0]<.4f;
}
#include "runtime/aircrew.inc"
#include "runtime/terrain323.inc"
#include "runtime/armour323.inc"
#define friendly_crossing(...) ally
#define veh_size(name,w,l) (*(w)=2,*(l)=3)
#define rn_leg(...) 1
#define navg_drive_line_ok(...) 1
#define veh_other_near(...) occupied
#define tracks_supported(...) 1
#define MAX_PATH_PTS 16
#define heading_to(a,b) atan2f((b)[0]-(a)[0],(b)[2]-(a)[2])
#define navg_ground_at(...) 0
#define body_clear(...) 1
#include "runtime/push323.inc"
int main(){
 VehicleInfo v={VK_HELI,5,"BLACK HAWK",99};
 assert(air_guns(&v)==2 && air_gun(&v,2) && !air_gun(&v,3));
 v.name="HUEYV";assert(air_guns(&v)==2);
 v.name="MI24";assert(air_guns(&v)==1);
 v.name="APACHE";assert(air_guns(&v)==1);
 v.name="UH60";g_world.humans[1]=1;
 for(int i=0;i<3;i++){
  g_bots[i]=(Bot){.used=1,.team=1,.state=BS_ALIVE,.player=i+1,.soldier=i+5};
  ctl[i+1]=i+5;
 }
 Bot *b=g_bots;
 assert(wait_aircrew(b,&v,10,0,1,0,0) && chat==1);
 assert(g_bots[1].seat==1 && g_bots[2].seat==2);
 seats[1]=2;ctl[2]=99;
 assert(wait_aircrew(b,&v,11,1,1,0,0) && chat==1);
 seats[2]=3;ctl[3]=99;
 assert(!wait_aircrew(b,&v,12,2,1,0,0));
 seats[1]=seats[2]=0;
 assert(wait_aircrew(b,&v,30,0,1,0,0));
 assert(!wait_aircrew(b,&v,44.1,14.1,1,0,0));
 g_world.obs.count=1;g_world.obs.players[0]=(BC2ObservedPlayer){2,1,100};
 assert(!wait_aircrew(b,&v,60,0,1,0,0));
 assert(armour_spacing(1,.5f,42)==0 && armour_spacing(1,0,42)==28 && armour_spacing(0,0,42)==55);
 terrain=1;assert(rolling_ground(0,.8,0,1,0,.68));
 terrain=2;assert(!rolling_ground(0,.8,0,1,0,.68));
 terrain=3;assert(!rolling_ground(0,.8,0,1,0,.68));
 CoverShot cs={.seen=9,.ref=4,.last={0,0,50}};
 b->tTgtRef=4;b->tTarget[2]=50;
 terrain=4;assert(cover_face(&cs,&v,b,10));assert(!cover_face(&cs,&v,b,11));
 terrain=5;assert(!cover_face(&cs,&v,b,10));
 v.kind=VK_GROUND;v.pos[2]=4;g_world.levelSerial=1;bots_vehicle_lost(&v,15);v.pos[2]=0;
 terrain=7;assert(!debris_push(b,&v,0,16));
 terrain=6;ally=1;assert(!debris_push(b,&v,0,17));ally=0;
 occupied=1;assert(!debris_push(b,&v,0,18));occupied=0;
 assert(debris_push(b,&v,0,19));assert(!debris_push(b,&v,0,21.5));
 g_world.levelSerial++;assert(!debris_push(b,&v,0,31));
 CapturePoint cp={.isObj=1,.owner=2,.pos={0,0,45}};
 b->pathLen=2;b->path[5]=10;
 assert(extend_road(b,&v,&cp,32) && b->pathLen==3 && b->path[8]==22);
 occupied=1;assert(!extend_road(b,&v,&cp,35));
 puts("PASS road continuation, blocked exit");
 puts("PASS debris low/high, friendly, live hull, timeout, level reset");
 puts("PASS crew assignments, threat, timeout, spacing, slopes, step, missing ground, thin/thick cover, expiry");
}

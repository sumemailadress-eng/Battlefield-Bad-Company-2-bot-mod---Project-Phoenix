/* Narrow stand-off to the actual lane on an attacking run. */
static float armour_spacing(int push,float angle,float range){
    float side=fabsf(sinf(angle))*range;
    if(fabsf(angle)>=1.0f || side>(push?7.f:18.f))return 0;
    return push?28.f:55.f;
}
typedef struct {
    unsigned level,veh,ref;
    double seen,next;
    float last[3],wall[3];
    int breach;
} CoverShot;
static CoverShot coverShots[MAX_BOTS];
/* Material is unknown. Probe both faces only on loss of a fresh sighting.
   Aim at the obstruction on the last sight line, never track through it. */
static int cover_face(CoverShot *s,const VehicleInfo *v,Bot *b,double now){
    if(!s->ref || s->ref!=b->tTgtRef || now-s->seen>1.35 || now<s->next ||
       now<b->nextShell || !live_gun_target(b,v,450) || dist3(s->last,b->tTarget)>4)return 0;
    float a[3],end[3],n[3],back[3],m[3];
    for(int j=0;j<3;j++)a[j]=v->pos[j]+v->up[j]*2.4f;
    float d=dist3(a,s->last);
    if(d<23 || d>135)return 0;
    for(int j=0;j<3;j++){
        float u=(s->last[j]-a[j])/d;
        a[j]+=5.5f*u;end[j]=s->last[j]+u*2.5f;
    }
    if(!eng_ray(a,end,s->wall,n) || fabsf(n[1])>.32f ||
       dist3(s->wall,s->last)>2 || dist3(s->wall,b->tTarget)>3.5f ||
       !eng_ray(end,a,back,m) || dist3(back,s->wall)>.65f ||
       n[0]*m[0]+n[1]*m[1]+n[2]*m[2]>-.75f)return 0;
    return blast_clear(b,s->wall);
}
typedef struct { unsigned level; double at; float p[3]; } LostHull;
static LostHull debris[32];
void bots_vehicle_lost(const VehicleInfo *v,double now){
    static unsigned cursor;
    if(v->kind!=VK_GROUND)return;
    LostHull *h=&debris[cursor++%32];
    h->level=g_world.levelSerial;h->at=now;memcpy(h->p,v->pos,12);
}

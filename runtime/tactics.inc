/* Per-life tactical state. Firing inputs are evidence of pressure, not
   projectile callbacks. A near pass never grants vision or a new target. */
static int near_line(const float *eye,const float *dir,const float *chest,float *nearest)
{
    float norm=0,t=0;
    for(int k=0;k<3;k++){norm+=dir[k]*dir[k];t+=(chest[k]-eye[k])*dir[k];}
    if(norm<0.8f || norm>1.2f || t<6 || t>115) return 0;
    for(int k=0;k<3;k++) nearest[k]=eye[k]+dir[k]*t/norm;
    return dist3(nearest,chest)<1.75f;
}
static void incoming_fire(Bot *b,double now)
{
    Tactics *a=&b->tac;
    if(now<a->nextScan) return;
    a->nextScan=now+randr(0.11f,0.16f);
    if(now-a->lastVolley>0.65) a->pressure=0;
    float chest[3]={b->pos[0],b->pos[1]+eye_height(b)-0.25f,b->pos[2]};
    for(int i=0;i<g_world.obs.count;i++){
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if(!p->soldierValid || !p->transformValid || p->health<=0 || p->entry ||
           p->team<1 || (int)p->team>nteams() || (int)p->team==b->team) continue;
        Bot *shooter=p->isAI?bot_of_player(p->pointer):NULL;
        if(shooter){
            if(shooter->eqState!=EQ_IDLE || !shooter->lastShotAt || now-shooter->lastShotAt>0.11 ||
               shooter->lastShotAt<=a->lastVolley) continue;
        } else if(!p->inputValid || bc2_observed_action(p,BC2_EiaFire)<0.5f) continue;
        float eye[3]={p->position[0],p->position[1]+(shooter?eye_height(shooter):1.55f),p->position[2]};
        float dir[3],nearPt[3];
        if(shooter){
            float h=heading_from_yaw(shooter->yaw),pit=shooter->pitch*g_cfg.pitchSign;
            dir[0]=sinf(h)*cosf(pit);dir[1]=sinf(pit);dir[2]=cosf(h)*cosf(pit);
        } else memcpy(dir,p->forward,12);
        if(!near_line(eye,dir,chest,nearPt) || !los_clear(eye,nearPt,0.45f)) continue;
        a->lastVolley=now;
        if(a->pressure<5) ++a->pressure;
        if(a->pressure>=(b->personality==CAREFUL?1:2)){
            a->incoming=heading_to(b->pos,eye);
            if(now>=a->pressuredUntil) b->coverCheckAt=now;
            a->pressuredUntil=now+(b->personality==PUSHER?0.65:1.05);
            if(now>=a->duckAgain){
                a->duckUntil=now+(b->personality==PUSHER?0.32:0.58);
                a->duckAgain=now+randr(2.6f,4.0f);
                if(g_cfg.verbose) rt_log("pressure: %s reacted to nearby fire",b->name);
            }
        }
        break;
    }
}
static void note_position(Bot *b,double now)
{
    Tactics *a=&b->tac;
    if(!b->target || now-b->lastVisible>1.3){a->anchorId=0;return;}
    if(b->visible && (a->anchorId!=b->target || dist3(a->anchor,b->lastContact)>3.0f)){
        a->anchorId=b->target; a->anchorAt=now;
        memcpy(a->anchor,b->lastContact,12);
    }
}
static int teammate(const Bot *b,const Bot *o)
{
    return o!=b && o->used && o->team==b->team && o->state==BS_ALIVE &&
           o->fireteam==b->fireteam && o->aFlag==b->aFlag && !o->vehRole;
}
/* A supporting shooter stays on the existing contact. Other members
   advance on their own routes. Rotate only between eligible shooters. */
static int bound_role(Bot *b,double now)
{
    Bot *watch[ MAX_BOTS ]; int n=0,available=0;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(o!=b && (!teammate(b,o) || dist3(b->pos,o->pos)>24)) continue;
        if(o->tac.availableUntil<now || o->tac.pressuredUntil>now ||
           o->tac.flankUntil>now || o->tac.escortUntil>now || o->reloadUntil>now) continue;
        ++available;
        if(!o->visible || !o->target || now-o->lastVisible>0.35 ||
           now-o->targetSince<0.35 || now-o->engageSince>10 || !o->lineOpen) continue;
        int j=n++;
        if(o->personality==SUPPORT && j){watch[j]=watch[0];j=0;}
        watch[j]=o;
    }
    if(available<2 || !n) return FREE_MOVE;
    int phase=(int)(now/2.35)+b->fireteam;
    if(n==1 && phase%3==2) return FREE_MOVE;
    return watch[phase%n]==b ? BOUND_WATCH : BOUND_MOVE;
}
static int flank_position(Bot *b,double now,float range)
{
    Tactics *a=&b->tac;
    if(!b->visible || !a->anchorId || range<20 || range>85 || now<a->flankAgain ||
       now-a->anchorAt<(b->personality==PUSHER?2.1:3.5)) return 0;
    a->flankAgain=now+3;
    int left=0,right=0,support=0;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(!teammate(b,o) || dist3(b->pos,o->pos)>34) continue;
        if(o->tac.flankUntil>now && o->tac.flankEnemy==b->target){
            if(o->tac.side<0) left++; else right++;
        } else if(o->visible && o->target==b->target && now-o->lastVisible<0.5 && now>o->reloadUntil) support++;
    }
    if(!support || (left && right) || (b->personality==SUPPORT && support<2)) return 0;
    float h=heading_to(b->pos,b->lastContact),best=1e6f;
    int chosen=0;
    for(int side=-1;side<=1;side+=2){
        if(side<0?left:right) continue;
        float off=fminf(14,range*0.37f)*side;
        float wish[3]={b->pos[0]+sinf(h)*7+cosf(h)*off,b->pos[1],b->pos[2]+cosf(h)*7-sinf(h)*off},p[3];
        if(!navg_snap(wish,p) || dist2d(p,wish)>3 || fabsf(p[1]-b->pos[1])>3 ||
           !navg_direct_foot(b->pos,p) || occupied_cover(b,p,now)) continue;
        float eye[3]={p[0],p[1]+1.55f,p[2]},enemy[3]={b->lastContact[0],b->lastContact[1]+b->sightHeight,b->lastContact[2]};
        if(!los_clear(eye,enemy,0.45f) || friendly_in_line(b,eye,enemy)) continue;
        float score=learn_danger(p)+0.05f*dist2d(p,b->goal)+rt_randf();
        if(score<best){best=score;chosen=side;memcpy(a->sidePoint,p,12);}
    }
    if(!chosen) return 0;
    a->side=chosen;a->flankEnemy=b->target;a->flankFlag=b->aFlag;
    a->flankUntil=now+5.5;a->flankAgain=now+14;
    return 1;
}
static int escort_lane(Bot *b,double now)
{
    Tactics *a=&b->tac;
    if(now<a->nextEscort) return a->escortUntil>now;
    a->nextEscort=now+0.30;
    a->escortUntil=0;
    float best=30;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *tank=&g_bots[i];
        const Tactics *v=&tank->tac;
        if(!tank->used || tank->state!=BS_ALIVE || tank->team!=b->team || tank->vehRole!=VR_DRIVER ||
           !tank->vehicle || !v->driverReady || now-v->driverAt>0.2 || v->tankSpeed<0.6f ||
           v->tankSpeed>6.8f || now<tank->reverseUntil || now<tank->escUntil || tank->aFlag!=b->aFlag ||
           fabsf(b->pos[1]-tank->pos[1])>2.8f || dist2d(b->pos,tank->pos)>21) continue;
        float dx=sinf(v->tankHeading),dz=cosf(v->tankHeading);
        float x=b->pos[0]-tank->pos[0],z=b->pos[2]-tank->pos[2],back=-x*dx-z*dz;
        float lateral=x*dz-z*dx;
        if(back<6 || fabsf(lateral)>7 || fabsf(wrap_pi(heading_to(tank->pos,b->goal)-v->tankHeading))>0.85f) continue;
        int side=lateral>=0?1:-1,used=0;
        for(int k=0;k<MAX_BOTS;k++){
            Bot *o=&g_bots[k];
            if(o!=b && o->used && o->state==BS_ALIVE && o->tac.escort==tank->vehicle &&
               o->tac.escortUntil>now && o->tac.side==side) used=1;
        }
        if(used) continue;
        float wish[3]={tank->pos[0]-dx*8.0f+dz*side*2.1f,tank->pos[1],tank->pos[2]-dz*8.0f-dx*side*2.1f},p[3];
        if(!navg_snap(wish,p) || dist2d(wish,p)>1.25f || fabsf(p[1]-b->pos[1])>2.5f ||
           dist2d(p,tank->pos)<6.8f || !line_clear(b->pos,p)) continue;
        float score=back+fabsf(lateral)+(a->escort==tank->vehicle?0:2);
        if(score>=best) continue;
        best=score; a->escort=tank->vehicle;a->side=side;
        memcpy(a->trail,p,12); a->escortUntil=now+0.37;a->lastEscort=now;
    }
    return a->escortUntil>now;
}
static int squad_move(Bot *b,double now,int enabled,float range,const float **dest)
{
    Tactics *a=&b->tac;
    int role=FREE_MOVE;
    if(!enabled || now<a->pressuredUntil || b->stuckCount>=2 || now<b->reloadUntil){
        a->availableUntil=a->flankUntil=a->escortUntil=0;
    } else {
        a->availableUntil=now+0.15;
        if(a->flankFlag!=b->aFlag || a->flankEnemy!=b->target || dist2d(a->sidePoint,b->pos)<2 ||
           now-b->lastVisible>1.3) a->flankUntil=0;
        if(a->flankUntil>now || flank_position(b,now,range)){
            role=FLANK;*dest=a->sidePoint;a->escortUntil=0;
        } else if(escort_lane(b,now)){
            role=ESCORT;*dest=a->trail;
        } else role=bound_role(b,now);
    }
    if(role!=a->role){
        if(role==FLANK || role==ESCORT || a->role==FLANK || a->role==ESCORT){
            b->pathLen=0;b->pathPending=0;b->pathAt=0;b->rtOn=0;cancel_foot_entry(b);
        }
        if(g_cfg.verbose && role) rt_log("squad: %s %s",b->name,
            role==FLANK?"flanks":role==ESCORT?"follows armour":role==BOUND_MOVE?"advances":"covers");
        a->role=role;
    }
    return role;
}

static int clear_rear(Bot *b,double now,float *heading)
{
    if(!b->tac.escort || now-b->tac.lastEscort>1.8) return 0;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(!o->used || o->state!=BS_ALIVE || o->team!=b->team || o->vehicle!=b->tac.escort ||
           o->vehRole!=VR_DRIVER || now-o->tac.driverAt>1.9 || dist3(o->pos,b->pos)>12) continue;
        float h=o->tac.tankHeading,x=b->pos[0]-o->pos[0],z=b->pos[2]-o->pos[2];
        float back=-x*sinf(h)-z*cosf(h),side=x*cosf(h)-z*sinf(h);
        if(back<0 || fabsf(side)>4 || (now>=o->reverseUntil && now>=o->escUntil &&
           o->tac.tankSpeed>=-0.25f && back>5.5f)) return 0;
        *heading=h+(side<0?-1.95f:1.95f);
        return walk_heading(b->pos,*heading,2.2f)?1:-1;
    }
    return 0;
}

static int blast_clear(Bot *b,const float *impact)
{
    if(dist3(b->pos,impact)<16) return 0;
    for(int i=0;i<g_world.obs.count;i++){
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if((int)p->team==b->team && p->transformValid && dist3(p->position,impact)<8) return 0;
    }
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(o->used && o->team==b->team && o->state==BS_ALIVE && dist3(o->pos,impact)<8) return 0;
    }
    return 1;
}
/* A wall near a recently seen soldier is a candidate. Surface normals
   identify upright faces, not the destructibility of the material. */
static int impact_point(const float *eye,const float *end,float *point)
{
    float normal[3];
    if(!eng_ray(eye,end,point,normal)) return 0;
    return fabsf(normal[1])<0.6f && dist3(point,end)<3.5f ? 1 : -1;
}
static void plan_gl(Bot *b,double now,float range)
{
    Tactics *a=&b->tac;
    if(!g_cfg.equipment || b->cls!=CLS_ASSAULT || !b->hasGL || b->rockets<=0 ||
       range<21 || range>78 || now<b->glAt || now<a->breachAgain || !b->target ||
       a->anchorId!=b->target || now-a->anchorAt<1.25 || now-b->lastVisible>0.7) return;
    a->breachAgain=now+0.4;
    float eye[3]={b->pos[0],b->pos[1]+eye_height(b),b->pos[2]};
    memcpy(a->threat,b->lastContact,12);a->threat[1]+=b->visible?0.55f:1.15f;
    int wall=impact_point(eye,a->threat,a->impact);
    if(wall<0) return;
    if(!wall){
        if(!b->visible || !b->lineOpen || now-a->anchorAt<2.0) return;
        memcpy(a->impact,a->threat,12);
    }
    if(!blast_clear(b,a->impact) || friendly_in_line(b,eye,a->impact)) return;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=&g_bots[i];
        if(teammate(b,o) && o->tac.breach && dist3(o->tac.impact,a->impact)<8) return;
    }
    if(!eq_start(b,now,BC2_EiaGrenadeLauncher,0.15,0,0,BC2_EiaSwitchPrimaryWeapon)) return;
    a->breach=wall?1:2;a->breachEnemy=b->target;b->burstUntil=0;b->glAt=now+randr(18,32);
    if(g_cfg.verbose) rt_log("40mm: %s selects %s",b->name,wall?"cover":"direct");
}
static void guard_gl(Bot *b,double now,int cancel,float yawErr,float pitchErr)
{
    Tactics *a=&b->tac;
    if(!a->breach) return;
    if((b->eqState!=EQ_SELECTING && b->eqState!=EQ_USING) || b->eqExpectedData!=b->launcherData){
        a->breach=0;return;
    }
    float eye[3]={b->pos[0],b->pos[1]+eye_height(b),b->pos[2]},pt[3];
    if(!cancel && b->target==a->breachEnemy && now-b->lastVisible<1.8 &&
       (a->breach==1 || b->visible) && dist3(a->threat,b->lastContact)<2.6f &&
       blast_clear(b,a->impact) && !friendly_in_line(b,eye,a->impact)){
        if(b->eqState==EQ_SELECTING) return;
        int wall=impact_point(eye,a->threat,pt);
        if(yawErr<0.025f && pitchErr<0.025f &&
           (a->breach==1 ? wall==1 && dist3(pt,a->impact)<1.2f : wall==0)) return;
    }
    b->levels[BC2_EiaFire]=0;b->eqState=EQ_RETURNING;b->eqAt=now;
    eng_soldier_set_weapon(b->soldier,b->combatSlot);
    a->breach=0;b->glAt=now+4;
}

#ifdef PHX_HARNESS
/* Standalone fixture, before map or roster creation. */
int tactics_regression(void)
{
    float eye[3]={0,1,0},dir[3]={0,0,1},chest[3]={1,1,30},pt[3];
    if(!near_line(eye,dir,chest,pt) || pt[2]!=30) return 1;
    chest[0]=3;
    if(near_line(eye,dir,chest,pt)) return 2;
    chest[0]=0;chest[2]=-30;
    if(near_line(eye,dir,chest,pt)) return 3;
    for(int i=0;i<2;i++){
        Bot *o=&g_bots[i];
        o->used=o->team=o->visible=o->lineOpen=1;o->state=BS_ALIVE;
        o->target=42;o->targetSince=o->engageSince=3;o->tac.availableUntil=10;
        o->lastVisible=4.95;
    }
    Bot *a=&g_bots[0],*b=&g_bots[1];
    if(bound_role(a,5)!=BOUND_WATCH || bound_role(b,5)!=BOUND_MOVE) return 4;
    a->lastVisible=b->lastVisible=7.1;
    if(bound_role(b,7.2)!=BOUND_WATCH || bound_role(a,7.2)!=BOUND_MOVE) return 5;
    b->reloadUntil=8;
    if(bound_role(a,7.2)!=FREE_MOVE) return 6;
    if(!blast_clear(a,pt)) return 7;
    b->pos[2]=25;
    if(blast_clear(a,pt)) return 8;
    b->team=2;
    if(!blast_clear(a,pt)) return 9;
    return 0;
}
#endif

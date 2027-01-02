/* Shared by all modes, including Vietnam. Do not count troop benches as guns. */
static int air_guns(const VehicleInfo *v){
    if(!v || v->kind!=VK_HELI || v->seats<2)return 0;
    int twin=name_has(v->name,"BLACK HAWK")||name_has(v->name,"BLACKHAWK")||
        name_has(v->name,"AH60")||name_has(v->name,"UH60")||name_has(v->name,"UH-60")||
        name_has(v->name,"HUEY")||name_has(v->name,"UH1")||name_has(v->name,"UH-1");
    if(twin)return v->seats>=3?2:1;
    return is_attack_helicopter(v->name)||name_has(v->name,"MI24")||
           name_has(v->name,"MI-24")||name_has(v->name,"HIND");
}
static int air_gun(const VehicleInfo *v,int seat){return seat>0 && seat<=air_guns(v);}
typedef struct {
    uint32_t craft,pilot;
    unsigned level;
    double begin,until,next;
    int waiting,called,airborne;
} Muster;
static Muster muster[MAX_BOTS];
static Bot *approaching_gun(uint32_t craft,int seat,double now){
    for(int i=0;i<MAX_BOTS;i++){
        Bot *g=&g_bots[i];
        if(g->used && g->state==BS_ALIVE && g->vehicle==craft && g->seat==seat &&
           g->vehRole==VR_PASSENGER && !g->vehSince && now<g->vehEnterUntil)return g;
    }
    return NULL;
}
static void release_walkers(uint32_t craft,int seat,double now){
    Bot *g=approaching_gun(craft,seat,now);
    if(!g || eng_vehicle_occupant(craft,seat)==g->player)return;
    g->vehicle=0;g->vehRole=VR_NONE;g->seat=-1;g->vehEnterUntil=0;
    g->vehCheckAt=now+3;g->pathLen=0;g->pathAt=0;
}
static int pad_threat(Bot *b,const VehicleInfo *v){
    for(int i=0;i<g_world.obs.count;i++){
        const BC2ObservedPlayer *p=&g_world.obs.players[i];
        if(p->team>0 && (int)p->team!=b->team && p->transformValid && p->health>0 &&
           dist3(p->position,v->pos)<55)return 1;
    }
    return 0;
}
static void recruit_gun(Bot *pilot,const VehicleInfo *v,int seat,double now,double until){
    if(approaching_gun(v->entity,seat,now))return;
    float best=fminf(42,(float)(until-now)*4.f);
    Bot *pick=NULL;
    for(int i=0;i<MAX_BOTS;i++){
        Bot *o=g_bots+i;
        if(!o->used || o==pilot || o->state!=BS_ALIVE || o->team!=pilot->team ||
           !o->soldier || !o->player || o->vehRole || o->vehicle || o->crewBoard ||
           o->armStart || o->reviveP || o->repairVeh || o->swimHave || o->visible ||
           o->eqState!=EQ_IDLE || o->ridePlayer || now<o->exitBlockUntil)continue;
        if(o->aFlag>=0 && o->aFlag<g_world.cpCount){
            CapturePoint *cp=&g_world.cps[o->aFlag];
            if(cp->isObj && (cp->armed || dist2d(o->pos,cp->pos)<60 ||
               (o->rushUntilJob>now && o->rushSlot<=2)))continue;
        }
        float d=dist3(o->pos,v->pos);
        if(d>=best || fabsf(o->pos[1]-v->pos[1])>6 ||
           eng_player_controlled(o->player)!=o->soldier)continue;
        pick=o;best=d;
    }
    if(!pick)return;
    pick->vehRole=VR_PASSENGER;pick->vehicle=v->entity;pick->seat=seat;
    pick->vehSince=0;pick->vehEnterUntil=until;pick->pathLen=0;pick->pathAt=0;
    pick->viaOn=pick->owOn=pick->holding=0;
    rt_log("aircrew: %s called %s to %s gun %d (%.1f m)",pilot->name,pick->name,v->name,seat,best);
}
static int wait_aircrew(Bot *b,const VehicleInfo *v,double now,double inFor,float agl,float speed,float tilt){
    int guns=air_guns(v);if(!guns || !g_cfg.helicopters)return 0;
    Muster *m=muster+(b-g_bots);
    int grounded=agl>=-.3f && agl<2.6f && speed<2.5f && tilt<.45f;
    if(m->craft!=v->entity || m->pilot!=b->player || m->level!=g_world.levelSerial ||
       fabs(m->begin-(now-inFor))>.05){
        *m=(Muster){.craft=v->entity,.pilot=b->player,.level=g_world.levelSerial,.begin=now-inFor};
        if(grounded && inFor<2){m->until=now+14;m->waiting=1;}
    }
    if(agl>8)m->airborne=1;
    if(!m->waiting && grounded && m->airborne && b->hState==HS_GROUND){
        m->airborne=0;m->waiting=1;m->until=now+9;m->next=0;m->called=0;
    }
    if(!m->waiting)return 0;
    int filled=0;
    for(int s=1;s<=guns;s++){
        uint32_t p=eng_vehicle_occupant(v->entity,s);
        if(p && eng_player_controlled(p)==v->entity && player_team(p)==b->team)filled++;
    }
    if(!grounded || now>=m->until || filled==guns || pad_threat(b,v)){
        for(int s=1;s<=guns;s++)release_walkers(v->entity,s,now);
        rt_log("aircrew: %s departing %d/%d guns occupied (%s)",v->name,filled,guns,
            filled==guns?"crewed":!grounded?"moving":now>=m->until?"timeout":"threat");
        m->waiting=0;b->hStateAt=0;b->vehProgressAt=now;return 0;
    }
    if(now>=m->next){
        m->next=now+.6;
        if(!m->called && now+2<m->until && g_cfg.botChat && g_world.humans[b->team]){
            double previous=b->nextChat;
            bot_chat(b,now,CHAT_AIRCREW,NULL);
            m->called=b->nextChat>previous;
        }
        for(int s=1;s<=guns;s++){
            if(!eng_vehicle_occupant(v->entity,s))recruit_gun(b,v,s,now,m->until);
            else release_walkers(v->entity,s,now);
        }
    }
    b->levels[BC2_EiaThrottle]=0;b->vehProgressAt=now;return 1;
}

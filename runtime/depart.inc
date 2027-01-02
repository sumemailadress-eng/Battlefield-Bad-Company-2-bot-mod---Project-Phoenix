/* Clear a roofed parking bay on the original hull axis. Do not pivot
   toward the road until the tail has passed the shelter opening. */
typedef struct {
    uint32_t entity;
    int phase,open;
    float start[3],hd,clearAt,best;
    double probe,progress,wait;
} Bay;
static Bay bays[MAX_BOTS];

static int bay_roof(const float *p){
    float a[]={p[0],p[1]+2.7f,p[2]},z[]={p[0],p[1]+8,p[2]},h[3],n[3];
    return eng_ray(a,z,h,n);
}
static int bay_lane(Bot *b,const VehicleInfo *v,float hd,float w,float l){
    float x=sinf(hd),z=cosf(hd);
    /* Start outside the hull. Rays through the vehicle itself can report
       the engine deck as the floor or a track as a wall. */
    float a[]={v->pos[0]+(l+.08f)*x,v->pos[1],v->pos[2]+(l+.08f)*z};
    float end[]={a[0]+x*3.5f,a[1],a[2]+z*3.5f};
    if(!rn_leg(b->team,v->pos,end))return -1;
    if(veh_other_near(a,v->entity,w+.5f)||veh_other_near(end,v->entity,w+.5f))return 0;
    if(!tracks_supported(a,end,w*.79f))return -2;
    for(int i=-8;i<=8;i++){
        float off=w*i/8.f;
        float p[]={a[0]+off*z,a[1]+.75f,a[2]-off*x};
        float q[]={end[0]+off*z,end[1]+.75f,end[2]-off*x},h[3],n[3];
        if(eng_ray(p,q,h,n)&&n[1]<.6f)return -3;
    }
    return 1;
}
static int bay_exit(Bot *b,const VehicleInfo *v,double now){
    Bay *s=bays+(b-g_bots);
    if(s->entity!=v->entity){
        memset(s,0,sizeof *s);s->entity=v->entity;
        if(!bay_roof(v->pos))return 0;
        const DriveCalib *c=calib_for(v->data,0);
        s->hd=v->heading+(c && c->fwdSign<0?PI:0);
        memcpy(s->start,v->pos,12);s->phase=1;s->progress=now;
        b->escUntil=b->reverseUntil=b->wiggleUntil=0;
        rt_log("shelter: %s straight departure at %.1f %.1f heading %.2f",v->name,v->pos[0],v->pos[2],s->hd);
    }
    if(!s->phase)return 0;
    float w,l;veh_size(v->name,&w,&l);
    float d=(v->pos[0]-s->start[0])*sinf(s->hd)+(v->pos[2]-s->start[2])*cosf(s->hd);
    if(d>s->best+.45f){s->progress=now;s->best=d;}
    if((s->open && d>=s->clearAt) || d>=24){
        s->phase=0;b->pathLen=b->pathIdx=b->pathStrict=b->pathPending=0;
        nav_cancel_path((int)(b-g_bots)+64);
        memcpy(b->pathFrom,v->pos,12);memcpy(b->hPrevPos,v->pos,12);
        b->pathAt=b->pinCheck=b->tankStillAt=0;b->vehProgressAt=now;
        rt_log("shelter: %s cleared %.1f m, rejoining road",v->name,d);
        return 0;
    }
    int lane=1;
    if(now>=s->probe){
        s->probe=now+.16;
        if(bay_roof(v->pos))s->open=0;
        else if(!s->open){s->open=1;s->clearAt=fmaxf(2*l+1,d+l+1);}
        lane=bay_lane(b,v,v->heading,w,l);
    }
    if(!lane || gate_wait(b,v,now) || friendly_crossing(b,v,v->heading,4,w,l,0)){
        s->probe=0;s->progress=now;
        if(!s->wait)s->wait=now;
        if(now-s->wait>12)s->phase=0;
        veh_hold(b,calib_for(v->data,0));return 1;
    }
    s->wait=0;
    if(lane<0 || now-s->progress>3 || fabsf(wrap_pi(v->heading-s->hd))>.35f){
        rt_log("shelter: %s cannot continue at %.1f m (lane %d), normal recovery",v->name,d,lane);
        s->phase=0;return 0;
    }
    b->levels[BC2_EiaThrottle]=fabsf(b->vFwd)<4?.72f:0;
    b->levels[BC2_EiaHandBrake]=0;
    b->levels[BC2_EiaYaw]=b->levels[BC2_EiaBrake]=0;
    b->vehProgressAt=now;memcpy(b->hPrevPos,v->pos,12);
    return 1;
}

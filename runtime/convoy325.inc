/* Shared ground traffic, no team or map-specific waypoints. */
static int pass_claimed(Bot *b,uint32_t blocker,double now){
    for(int j=0;j<MAX_BOTS;j++){
        Bot *o=&g_bots[j];
        if(o!=b && o->used && o->team==b->team && o->state==BS_ALIVE &&
           o->vehRole==VR_DRIVER && o->vehicle && o->bypassN && o->trafEnt==blocker &&
           now<o->bypassUntil)return 1;
    }
    return 0;
}
static float pass_radius(int armour,int last){
    return last?5.f:armour?1.65f:3.5f;
}
static float pass_delay(int armour,int crewed,int hq){
    if(!crewed)return armour?.65f:1.f;
    return armour?(hq?3.f:1.45f):(hq?24.f:3.f);
}
/* Keep a yielding tank out of another driver's passing lane. */
static int pass_clear(Bot *b,const VehicleInfo *v,double now,float hd,float speed){
    if(!b->bypassN || b->bypassI>=b->bypassN || now>=b->bypassUntil)return 1;
    if(now<b->passProbe)return !b->passBlocked;
    b->passProbe=now+.19;
    float w,l;veh_size(v->name,&w,&l);
    const float *to=b->bypass[b->bypassI];
    int blocked=!rn_leg(b->team,v->pos,to) ||
        lane_has_vehicle(v->pos,to,w,v->entity,b->trafEnt);
    VehicleInfo other;
    if(!blocked && b->trafEnt && world_vehicle_read(b->trafEnt,&other)){
        /* A moving leader invalidates the old merge point. Do not steer
           back onto the centreline while still next to it. */
        float dx=other.pos[0]-v->pos[0],dz=other.pos[2]-v->pos[2];
        float ahead=dx*sinf(hd)+dz*cosf(hd),side=fabsf(dx*cosf(hd)-dz*sinf(hd));
        const VehicleInfo *known=veh_info(b->trafEnt);
        float ow=2,ol=3.8f;
        if(known)veh_size(known->name,&ow,&ol);
        /* The hull turns toward the lane during the merge. Test rear
           clearance along the passing lane, not that changing heading. */
        float laneX=b->bypass[1][0]-b->bypass[0][0];
        float laneZ=b->bypass[1][2]-b->bypass[0][2];
        float laneLen=hypotf(laneX,laneZ);
        float longitudinal=laneLen>1?(dx*laneX+dz*laneZ)/laneLen:ahead;
        if(fabsf(v->pos[1]-other.pos[1])<4 &&
           ((ahead>0 && ahead<l+ol+fmaxf(1,speed*.6f) && side<w+ow+.25f) ||
            (b->bypassI==2 && longitudinal>-(l+ol) && longitudinal<l+ol+5)))blocked=1;
    }
    b->passBlocked=blocked;
    if(!blocked)b->passHeld=0;
    else if(!b->passHeld)b->passHeld=now;
    else if(now-b->passHeld>1.6){
        b->bypassN=0;b->trafAt=0;b->bypassTryAt=now+.5;b->passHeld=0;
    }
    return !blocked;
}

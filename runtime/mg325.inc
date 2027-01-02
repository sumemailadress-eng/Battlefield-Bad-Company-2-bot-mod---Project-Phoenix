/* Shared by both teams and all ground armour variants with a gunner seat. */
static int armour_mg(const VehicleInfo *v,int seat){
    return v && seat==1 && v->kind==VK_GROUND && veh_armoured(v->name);
}
static float mg_height(const char *name){
    /* Stock child transforms, turret through gunner tree and barrel. */
    if(name_has(name,"M1A2") || name_has(name,"ABRAMS"))return 3.40f;
    if(name_has(name,"T90") || name_has(name,"T-90"))return 3.07f;
    return 2.4f;
}
static float mg_priority(float score,float range,int at,int firing,int held){
    if(at || firing)score*=.56f;
    if(range<45)score*=.72f;
    if(held)score*=.78f;
    return score;
}
static double mg_scan(int held){return held?.14:.085;}
static double mg_delay(float range){return range<=75?0:.055;}
static int mg_burst(double now,double *end,float range){
    if(now>*end+.055)*end=now+(range<90?1.25:.72);
    return now<*end;
}

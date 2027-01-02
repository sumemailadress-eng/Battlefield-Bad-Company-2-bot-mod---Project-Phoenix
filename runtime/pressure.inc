/* Keep a reserve for the second crate, vehicle crews and support duties. */
static int assault_slots(int fullRush,int foot,int live)
{
    if(!fullRush || !live)return 2;
    int n=(foot*4+5*live-1)/(5*live);
    return n<2?2:n>6?6:n;
}
static float assault_pause(float range,int blocking)
{
    if(range<8)return .55f;
    if(blocking || range<20)return .35f;
    return .10f;
}
static int tank_departure(double still,int assault,int blocked,int occupied)
{
    return !blocked && !occupied && still>=(assault?4.0:6.0);
}

static float launcher_score(float distance,int rocket,int tank,int armour,int current)
{
    /* Separate tiers exceed the maximum launcher range. */
    return (current?0.85f:1.f)*distance+(rocket?(tank?0:armour?350:700):0);
}
static double gun_scan(int tank,int locked){return tank?(locked?.21:.11):.33;}
static double shot_delay(int tank,float distance){return distance<=45?0:tank?.065:.12;}

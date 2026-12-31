/* PHX1. Sparse 8 x 4 x 8 m cells. Costs only, never override reachability. */
typedef struct { int x,y,z,used; float risk[3]; } PredictionCell;
static PredictionCell field[8192];
static int fieldReady;
static PredictionCell *field_slot(int x,int y,int z)
{
    unsigned i=((unsigned)x*73856093u ^ (unsigned)y*19349663u ^ (unsigned)z*83492791u)&8191u;
    while(field[i].used && (field[i].x!=x || field[i].y!=y || field[i].z!=z))
        i=(i+1)&8191u;
    return &field[i];
}
static float predicted(float x,float y,float z,int kind)
{
    if(!fieldReady || !(fabsf(x)<100000 && fabsf(y)<100000 && fabsf(z)<100000)) return 0;
    PredictionCell *c=field_slot((int)floorf(x/8),(int)floorf(y/4),(int)floorf(z/8));
    return c->used ? c->risk[kind] : 0;
}
static int read_field(FILE *f,const char *key)
{
    char line[200],id[48],extra; int count;
    fieldReady=0;
    if(!f || !fgets(line,sizeof line,f) || sscanf(line,"PHX1 %47s %d %c",id,&count,&extra)!=2 ||
       strcmp(id,key) || count<1 || count>4096) return 0;
    memset(field,0,sizeof field);
    for(int i=0;i<count;i++){
        PredictionCell c={0};
        if(!fgets(line,sizeof line,f) || sscanf(line,"%d %d %d %f %f %f %c",&c.x,&c.y,&c.z,
                 &c.risk[0],&c.risk[1],&c.risk[2],&extra)!=6) return 0;
        for(int j=0;j<3;j++) if(!(c.risk[j]>=0 && c.risk[j]<=1.15f)) return 0;
        PredictionCell *slot=field_slot(c.x,c.y,c.z);
        if(slot->used) return 0;
        c.used=1; *slot=c;
    }
    if(fgets(line,sizeof line,f) || ferror(f)) return 0;
    fieldReady=count;
    return count;
}
static void load_field(void)
{
    char path[1200];
    FILE *f=file_path(".predict",path,sizeof path)?fopen(path,"r"):NULL;
    int count=read_field(f,g_key);
    if(f) fclose(f);
    nav_set_prediction(count ? predicted : NULL);
    rt_log("predict: %s, %d cells",g_key,count);
}
static float segment_risk(const float *a,const float *b,float len,int kind)
{
    if(!fieldReady || !(len>0)) return 0;
    int n=(int)fminf(64,ceilf(len/4));
    float sum=0;
    for(int i=0;i<n;i++){
        float t=(i+.5f)/n;
        sum+=predicted(a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1]),a[2]+t*(b[2]-a[2]),kind);
    }
    return sum/n;
}

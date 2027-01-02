/* A coarse 80 cm sample can mistake a rounded crater lip for a vertical
   step. Check the middle and both wheel lines, including the far side. */
static int rolling_ground(float x,float z,float sx,float sz,float prev,float hw){
    float y[3]={prev,prev,prev};
    for(int k=-2;k<=2;k++){
        for(int i=0;i<3;i++){
            float lateral=(i-1)*hw*.78f;
            float a[3]={x+k*.4f*sx+lateral*sz,y[i]+1.2f,z+k*.4f*sz-lateral*sx};
            float e[3]={a[0],y[i]-1.2f,a[2]},p[3],n[3];
            if(!eng_ray(a,e,p,n) || n[1]<.80f ||
               fabsf(p[1]-y[i])>(k==-2?.36f:.26f))return 0;
            y[i]=p[1];
        }
        if(fabsf(y[0]-y[2])>.65f*hw || fabsf(y[1]-.5f*(y[0]+y[2]))>.22f)return 0;
    }
    return 1;
}

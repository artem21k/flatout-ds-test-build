/* V12: Desert Town visual and layout corrections. Included after drawGantry(), all renderer helpers are available.
   Uses existing DS texture slots. World props are generated once, then culled.
   Coarse collisions are local oriented boxes, not a per-triangle physics mesh. */
#pragma once
#define DT_MAXOBJ 400
#define DT_MESA 0
#define DT_STORE 1
#define DT_WARE 2
#define DT_FENCE 3
#define DT_RAIL 4
#define DT_POLE 5
#define DT_SIGN 6
#define DT_CRATE 7
#define DT_BARREL 8
#define DT_CACTUS 9
#define DT_TOWER 10
#define DT_ARCH 11
#define DT_BILLBOARD 12
#define DT_SHED 13
#define DT_TRUCK 14
#define DT_ROCK 15
#define DT_MESH 16
#define DT_TIRE 17
#define DT_PARKED 18
#define DT_GASPUMP 19
#define DT_GASCANOPY 20

typedef struct {
    float x,z,y,nx,nz,hx,hz,h;
    float homeX,homeZ;
    int ix,iz,nnx,nnz,tx,ty,tz,ihx,ihz,ih;
    unsigned char type,side,variant,broken,solid,fragile;
    int brokenAt;
} DTObject;
typedef struct {short p[4][5];unsigned char tex,r,g,b;} DtQuad;
#define DT_QUAD_MAX 1770
typedef struct { int tx,ty,tz; short v[12]; short u0,u1,vb,vt; unsigned char r,g,b; } FQ;
/* Only one track can be active. dtBuild / fmBuild refill the chosen member. */
typedef struct {short p[4][3];unsigned char tile,light;} XQuad;
static union {
 FQ farm[3540];
 struct { DtQuad q[DT_QUAD_MAX];DTObject obj[DT_MAXOBJ];float o[DT_BRANCHES][MAXPTS],x[DT_BRANCHES][MAXPTS],z[DT_BRANCHES][MAXPTS];short sh[MAXPTS][8][3]; } dt;
 struct { XQuad q[5800];unsigned short first[MAXPTS+1]; } ex;
} routeCache;
#define dtQuads routeCache.dt.q
#define dtObj routeCache.dt.obj
#define dtBranchO routeCache.dt.o
#define dtBranchX routeCache.dt.x
#define dtBranchZ routeCache.dt.z
#define dtShoulderV routeCache.dt.sh
static int dtN,dtTexOn;
static int dtPole[48],dtNPole;
static unsigned char dtDirtSeg[MAXPTS],dtRoadVis[MAXPTS],dtBranchMask[MAXPTS];



#define DT_GRID 24
static short dtGridHead[DT_GRID*DT_GRID],dtGridNext[DT_MAXOBJ];
static int dtCell(int x){return (x+6144)/512;}

/* No allocation of another VRAM texture; replace the 64x64 road tile in place,
   restore the original when entering another map. */
static void dtRoadTexture(int active)
{
    u32 old;
    if(dtTexOn==active) return;
    if(texDefs[TX_ROAD_SAND].w!=64 || texDefs[TX_ROAD_SAND].h!=64) return;
    old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
    DC_FlushRange(active?dtAsphalt:texDefs[TX_ROAD_SAND].data,8192);
    dmaCopy(active?dtAsphalt:texDefs[TX_ROAD_SAND].data,glGetTexturePointer(texId[TX_ROAD_SAND]),8192);
    const int ids[]={TX_GRASS,TX_ROAD_DIRT,TX_DIRT,TX_SAND};
    const unsigned short *tiles[]={dtFront,dtRidge,dtVista,dtTrail};
    for(int k=0;k<4;k++){
        int id=ids[k];
        const void *src=active?tiles[k]:texDefs[id].data;
        DC_FlushRange(src,8192);
        dmaCopy(src,glGetTexturePointer(texId[id]),8192);
    }
    vramRestorePrimaryBanks(old); dtTexOn=active; curTex=-1;
}
static int dtIndex(float f){ int i=(int)(f*npts+0.5f); while(i>=npts)i-=npts; while(i<0)i+=npts; return i; }
static float dtLocal(int i,float x,float z,float *lat,float *base){
    int j=(i+1)%npts;float dx=roadX[j]-roadX[i],dz=roadZ[j]-roadZ[i];
    float t=((x-roadX[i])*dx+(z-roadZ[i])*dz)/seg2[i];
    if(t>1.0f){i=j;j=(i+1)%npts;}else if(t<0){j=i;i=(i+npts-1)%npts;}
    dx=roadX[j]-roadX[i];dz=roadZ[j]-roadZ[i];
    t=dtClamp01(((x-roadX[i])*dx+(z-roadZ[i])*dz)/seg2[i]);
    float nx=nrmX[i]+t*(nrmX[j]-nrmX[i]);
    float nz=nrmZ[i]+t*(nrmZ[j]-nrmZ[i]);
    *lat=((x-roadX[i]-dx*t)*nx+(z-roadZ[i]-dz*t)*nz)/fmaxf(.5f,nx*nx+nz*nz);
    *base=roadH[i]+(roadH[j]-roadH[i])*t;
    return (i+t)/npts;
}
static float dtStationDistance2(int i,float x,float z,float best){
    unsigned mask=dtBranchMask[i];int k;
    for(k=0;mask&&k<DT_BRANCHES;k++)if(mask&(1<<k)){
        float dx=dtBranchX[k][i]-x,dz=dtBranchZ[k][i]-z,v=dx*dx+dz*dz+3.24f;
        if(v<best)best=v;
    }return best;
}
static int dtNearBranch(int i){return dtBranchMask[i]||dtBranchMask[(i+1)%npts]||dtBranchMask[(i+npts-1)%npts];}
/* Shared foot and shoulder of the sandstone cut. */
static float dtToe(int i,int side,float d){
    float f=(float)i/npts;
    if(!dtCliff(f))return 0;
    float q=d-dtCliffOff(f,side);
    if(q<=-3.4f)return 0;
    return .14f*dtCliffTop(f,side)*dtClamp01(1+q/3.4f);
}
static float dtSurface(int i,float x,float z){
    if(i>204&&i<305&&fabsf(x-roadX[i])+fabsf(z-roadZ[i])<6.5f&&roadH[i]==roadH[i+1]&&roadH[i]==roadH[i-1])return roadH[i];
    float lat,y,f=dtLocal(i,x,z,&lat,&y),out=dtBaseY(f,y,lat);int k;
    /* The ramp surface is also the collision surface, with a short side slope. */
    if(fabsf(lat)>6.8f&&dtCliff(f)){
        float pos=f*npts;int a=(int)pos,side=lat>0?1:-1;
        float t=pos-a;
        out+=(1-t)*dtToe(a%npts,side,fabsf(lat))+t*dtToe((a+1)%npts,side,fabsf(lat));
    }
    if(!dtNearBranch(i))return out;
    for(k=0;k<DT_BRANCHES;k++){
        float t=f*npts;int n=(int)t;if(n>=npts)n=npts-1;t-=n;int j=(n+1)%npts;
        if(!( (dtBranchMask[n]|dtBranchMask[j])&(1<<k)))continue;
        float off=dtBranchO[k][n]+(dtBranchO[k][j]-dtBranchO[k][n])*t;
        float startLift=dtBranchLift(k,(float)n/npts),lift=startLift+(dtBranchLift(k,(float)j/npts)-startLift)*t,dist=fabsf(lat-off),half=k==4?1.65f:k==1?2.5f:4.0f;
        if(fabsf(off)>2 && lift>0 && fabsf(lat)>HALFW && dist<half+(k==4?.27f:1.5f)){float edge=k==4?.27f:1.5f,a=dtClamp01((half+edge-dist)/edge);out=fmaxf(out,dtBaseY(f,y,lat)+lift*a);}
    }return out;
}
static int dtRampLip(int i,float x,float z){
    float lat,y,f=dtLocal(i,x,z,&lat,&y);int k;for(k=0;k<DT_BRANCHES;k++){
        float off=dtBranchOff(k,f);if(fabsf(off)>5 && fabsf(lat-off)<((k==1||k==4)?3.0f:4.5f) && dtBranchLift(k,f-.003f)>0.3f && dtBranchLift(k,f+.003f)<dtBranchLift(k,f-.003f))return 1;
    }return 0;
}
static float dtSegmentDist2(float x,float z,float ax,float az,float bx,float bz){
    float dx=bx-ax,dz=bz-az,den=dx*dx+dz*dz,t=den>.0001f?dtClamp01(((x-ax)*dx+(z-az)*dz)/den):0.0f;
    dx=x-ax-dx*t;dz=z-az-dz*t;return dx*dx+dz*dz;
}
static float dtLaneDistance2(int i,float x,float z){
    int d,k;float best=1.0e20f;
    for(d=-2;d<=2;d++){
        int n=(i+npts+d)%npts,j=(n+1)%npts;
        float v=dtSegmentDist2(x,z,roadX[n],roadZ[n],roadX[j],roadZ[j]);if(v<best)best=v;
        for(k=0;k<DT_BRANCHES;k++){
            if(!((dtBranchMask[n]|dtBranchMask[j])&(1<<k)))continue;
            v=dtSegmentDist2(x,z,dtBranchX[k][n],dtBranchZ[k][n],dtBranchX[k][j],dtBranchZ[k][j]);
            /* Branches have 4m half-width, main road 6m. */
            v+=3.24f;if(v<best)best=v;
        }
    }return best;
}
static float dtGroundNear(float x,float z)
{
    int k,j,i,best=0; float bd=1.0e20f;
    for(k=0;k<npts;k+=7){float dx=x-roadX[k],dz=z-roadZ[k],d=dx*dx+dz*dz;if(d<bd){bd=d;best=k;}}
    j=best;
    for(k=-7;k<=7;k++){i=(j+k+npts)%npts;{float dx=x-roadX[i],dz=z-roadZ[i],d=dx*dx+dz*dz;if(d<bd){bd=d;best=i;}}}
    if(bd>65.0f*65.0f)return 0.0f;
    return dtSurface(best,x,z);
}
/* Avoid putting a wall or building on an unrelated branch of the loop. */
static int dtClear(float x,float z,float nx,float nz,float hx,float hz)
{
    int j; for(j=0;j<npts;j+=2){
        float dx=roadX[j]-x,dz=roadZ[j]-z;
        float a=dx*nx+dz*nz,b=dx*nz-dz*nx;
        if(fabsf(a)<hx+HALFW+1.2f && fabsf(b)<hz+HALFW+1.2f) return 0;
        for(int k=0;k<DT_BRANCHES;k++){float off=dtBranchOff(k,(float)j/npts);if(fabsf(off)<1)continue;
            dx=roadX[j]+off*nrmX[j]-x;dz=roadZ[j]+off*nrmZ[j]-z;
            a=dx*nx+dz*nz;b=dx*nz-dz*nx;
            if(fabsf(a)<hx+5.2f && fabsf(b)<hz+5.2f)return 0;
        }
    } return 1;
}
static void dtAdd(float f,int side,float off,float hx,float hz,float h,int type,int variant,int solid,int fragile)
{
    int i=dtIndex(f); float nx=nrmX[i],nz=nrmZ[i],x=roadX[i]+nx*off*side,z=roadZ[i]+nz*off*side;
    DTObject *o;
    if(dtN>=DT_MAXOBJ)return;
    if(type==DT_RAIL||(type==DT_FENCE&&variant!=19))fragile=0;
    if(solid && !fragile && type!=DT_GASCANOPY && !(type==DT_TRUCK && variant==1) && !dtClear(x,z,nx,nz,hx,hz))return;
    o=&dtObj[dtN++]; memset(o,0,sizeof(*o));
    o->x=x;o->z=z;o->homeX=x;o->homeZ=z;o->nx=nx;o->nz=nz;o->hx=hx;o->hz=hz;o->h=h;
    o->y=(type==DT_TRUCK&&variant==1)?roadH[i]:dtSurface(i,x,z);o->ix=(int)(x*16);o->iz=(int)(z*16);o->nnx=(int)(nx*4096);o->nnz=(int)(nz*4096);
    o->tx=floattof32(x);o->ty=floattof32(o->y);o->tz=floattof32(z);
    o->type=type;o->side=(side>0);o->variant=variant;o->solid=solid;o->fragile=fragile;
    o->ihx=(int)(hx*1024);o->ihz=(int)(hz*1024);o->ih=(int)(h*1024);
    {int cx=dtCell(o->ix),cz=dtCell(o->iz),id=dtN-1;dtGridNext[id]=-1;
     if(cx>=0&&cx<DT_GRID&&cz>=0&&cz<DT_GRID){int cell=cz*DT_GRID+cx;dtGridNext[id]=dtGridHead[cell];dtGridHead[cell]=(short)id;}}
}
static short dtCentres[MAXPTS][2];
static int dtNearest(int prev,float x,float z,float *out){
    int px=x*32,pz=z*32,best=prev;unsigned minimum=~0u;
    for(int j=-3;j<=6;j++){
        int n=prev+j;
        if(n<0)n+=npts;
        if(n>=npts)n-=npts;
        int dx=px-dtCentres[n][0],dz=pz-dtCentres[n][1];
        unsigned d=(unsigned)dx*dx+(unsigned)dz*dz;
        if(d<minimum){minimum=d;best=n;}
    }
    float bd=minimum*(1.f/1024);
    if(minimum>4096){
        for(int j=-3;j<=6;j++){
            int n=prev+j;
            if(n<0)n+=npts;
            if(n>=npts)n-=npts;
            if(!dtBranchMask[n])continue;
            float d=dtStationDistance2(n,x,z,bd);
            if(d<bd){bd=d;best=n;}
        }
    }
    *out=bd;return best;
}
static void dtPrepareStrips(void);
static void dtBuild(void)
{
    int k,i; dtN=0;dtNPole=0;
    for(i=0;i<DT_GRID*DT_GRID;i++)dtGridHead[i]=-1;
    for(i=0;i<npts;i++){
        dtCentres[i][0]=roadX[i]*32;dtCentres[i][1]=roadZ[i]*32;dtBranchMask[i]=0;
        for(k=0;k<DT_BRANCHES;k++){
            float f=(float)i/npts,a=dtBranchOff(k,f);dtBranchO[k][i]=a;
            dtBranchX[k][i]=roadX[i]+nrmX[i]*a;dtBranchZ[k][i]=roadZ[i]+nrmZ[i]*a;
            if(fabsf(a)>.05f)dtBranchMask[i]|=1<<k;
        }
    }
    for(i=0;i<npts;i++){
        int j=(i+1)%npts,sd,v;float cx=(roadX[i]+roadX[j])*.5f,cz=(roadZ[i]+roadZ[j])*.5f;
        dtDirtSeg[i]=(unsigned char)dtDirt((float)i/npts);
        for(sd=0;sd<2;sd++)for(v=0;v<4;v++){
            int n=(v<2)?i:j,outer=(v==1||v==2),q=sd*4+v;
            float off=(outer?(dtCliff((float)n/npts)?dtCliffOff((float)n/npts,sd?1:-1)+3.0f:((n>npts*69/100&&n<npts*85/100)?44.0f:29.0f)):HALFW)*(sd?1.0f:-1.0f);
            dtShoulderV[i][q][0]=(short)((roadX[n]+nrmX[n]*off-cx)*512);
            dtShoulderV[i][q][1]=(short)((dtBaseY((float)n/npts,roadH[n],off)-.065f)*512);
            dtShoulderV[i][q][2]=(short)((roadZ[n]+nrmZ[n]*off-cz)*512);
        }
    }
    dtPrepareStrips();
    /* Repeated sandstone escarpments: outside the hairpin, the descent, the dirt canyon,
       and behind both industrial areas. No random scatter on the racing line. */
    for(k=0;k<48;k++){
        float f=(float)k/48.0f; int town=f>=0.55f&&f<0.85f;
        int side=(k&1)?1:-1; float off=town?48.0f:30.0f+(k%4)*2.0f;
        if((f>.075f&&f<.25f)||(f>.88f&&f<.95f)||(dtCliff(f)&&k%3==0))continue;
        dtAdd(f,side,off,9.0f+(k%3)*2.0f,11.0f+(k%4)*1.8f,13.0f+(k%5)*3.0f,DT_MESA,k,1,0);
        if(!town && (k%3)!=1)dtAdd(f,-side,off+3.0f,10.0f,12.0f,16.0f+(k%4)*3.0f,DT_MESA,k+7,1,0);
        if(!town && (k%4)==1)dtAdd(f,side,off+13.0f,5.5f,6.0f,25.0f,DT_MESA,k+13,1,0);
    }
    /* A low rock arch over the dirt road: the support piers are solid; the lintel
       is rendered above the cars, no invisible wall across the track. */
    dtAdd(.525f,-1,11.5f,3.0f,5.0f,11.0f,DT_MESA,41,1,0);
    dtAdd(.525f, 1,11.5f,3.0f,5.0f,11.0f,DT_MESA,42,1,0);
    dtAdd(.525f, 1,0.0f,13.0f,4.3f,4.0f,DT_ARCH,5,0,0);
    /* Roadside structures: west entrance market and shops; north warehouses;
       eastern narrow alley and industrial block, as in the reference. */
    for(k=0;k<16;k++){
        float f=.553f+.017f*k; int side=(k&1)?1:-1;
        int type=(k>=8)?DT_WARE:DT_STORE;
        if((k<3 && k!=0)||(k>=4&&k<=7)||k>=11)continue;
        dtAdd(f,side,(f>.69f&&side<0)?44.0f:15.5f+(k%3)*1.3f,5.0f+(k%2)*1.5f,9.0f,6.3f+(k%3)*1.2f,type,k,1,0);
        if(k%3!=1 && (k<4||k>8))dtAdd(f,-side,(f>.69f&&side>0)?46.0f:17.5f,6.0f,9.5f,8.0f,type,k+17,1,0);
    }
    for(k=0;k<6;k++){
        float f=.735f+k*.019f;
        dtAdd(f,1,13.5f,4.4f,12.0f,8.0f+(k%3)*1.4f,DT_WARE,30+k,1,0);
        dtAdd(f,-1,46.5f,5.1f,11.5f,9.0f+(k%2)*1.5f,DT_WARE,40+k,1,0);
        
    }
    /* Narrow buildings between the through lane and the pair of side streets. */
    for(k=0;k<7;k++){
        float f=.614f+k*.011f;
        dtAdd(f,k%2?1:-1,14.7f,4.6f,7.4f,5.2f+k%3,DT_STORE,k+80,1,0);
    }
    for(k=0;k<5;k++){
        float f=.746f+k*.012f;
        dtAdd(f,-1,10.9f,3.1f,8.7f,7.3f,DT_WARE,k+91,1,0);
    }
    dtAdd(.556f,1,20,3.0f,3.0f,16.0f,DT_TOWER,0,1,0);
    dtAdd(.715f,-1,21,3.0f,3.0f,14.0f,DT_TOWER,1,1,0);
    dtAdd(.690f,1,22,6.0f,13.0f,10.0f,DT_WARE,22,1,0);
    dtAdd(.820f,1,14,4.8f,8.0f,8.5f,DT_WARE,25,1,0);
    dtAdd(.471f,1,13.0f,4.0f,4.8f,3.0f,DT_SHED,5,1,0);
    /* Rock spines divide the two routes through the wash. */
    for(k=0;k<6;k++)dtAdd(.423f+.008f*k,1,12.8f,3.2f,5.5f,2.8f+(k%3)*1.1f,DT_ROCK,k+63,1,0);
    /* Junkyard entrance in the video: loose tyres, chain-link panels and boxes. */
    for(k=0;k<7;k++){
        float f=.400f+k*.009f;
        dtAdd(f,-1,8.0f,.20f,2.0f,1.8f,DT_MESH,k,1,1);
        dtAdd(f,1,7.4f+(k%2),.65f,.65f,.35f,DT_TIRE,k,1,1);
    }
    for(k=0;k<6;k++)dtAdd(.752f+k*.011f,(k&1)?1:-1,7.6f,.18f,1.8f,1.65f,DT_MESH,k,1,1);
    dtAdd(.589f,1,11.0f,1.25f,3.8f,2.4f,DT_TRUCK,1,1,0);
    dtAdd(.806f,-1,8.4f,1.1f,3.0f,2.2f,DT_TRUCK,2,1,0);
    for(k=0;k<5;k++)dtAdd(.741f+k*.016f,1,8.0f+(k%2)*1.1f,1.0f,2.2f,1.35f,DT_PARKED,k,1,1);
    /* Fence lies across the optional left path, not the main road. */
    dtAdd(.741f,-1,20.0f,3.6f,.22f,1.7f,DT_FENCE,19,1,1);
    /* The open canopy only collides at its columns. */
    dtAdd(.908f,1,19.0f,5.0f,7.0f,5.1f,DT_GASCANOPY,0,1,0);
    for(k=0;k<3;k++)dtAdd(.904f+.004f*k,1,18.0f,.50f,.40f,1.75f,DT_GASPUMP,k,1,1);
    dtAdd(.884f,-1,13,1.0f,4.0f,4.8f,DT_BILLBOARD,2,1,1);
    /* Permanent steel perimeter rails; only the shortcut gate is breakable. */
    for(k=0;k<34;k++){
        float f=.025f+k*.027f; int side=(k&2)?1:-1;
        if((f>.38f&&f<.52f)||(f>.55f&&f<.84f)||(f>.89f&&f<.96f))continue;
        dtAdd(f,side,7.5f,.15f,3.0f,.95f,DT_RAIL,k,1,1);
        if(k%3==0)dtAdd(f+.005f,side,8.5f,.22f,2.1f,1.1f,DT_FENCE,k,1,1);
    }
    for(k=0;k<14;k++){
        float f=.402f+k*.008f;
        dtAdd(f,1,30.0f,.15f,5.5f,1.1f,DT_RAIL,70+k,1,0);
    }
    for(k=0;k<18;k++){
        float f=.652f+k*.010f;
        dtAdd(f,1,8.6f,.15f,5.5f,1.1f,DT_RAIL,90+k,1,0);
    }
    for(k=0;k<43;k++){
        float f=.012f+k*.023f; int side=(k/9&1)?1:-1; int prev=dtN;
        dtAdd(f,side,9.2f,.23f,.23f,5.7f,DT_POLE,k,1,1);
        if(dtN>prev && dtNPole<48)dtPole[dtNPole++]=prev;
        if(k%3==0)dtAdd(f,side,12.0f,1.0f,.9f,3.0f,DT_CACTUS,k,0,0);
        if(k%4==0)dtAdd(f,side,10.6f,1.5f,1.6f,1.6f,DT_ROCK,k,1,0);
    }
    { static const float sf[]={.064f,.084f,.112f,.252f,.285f,.316f,.449f,.497f,.538f,.700f,.729f,.854f,.900f,.940f};
      for(k=0;k<(int)(sizeof(sf)/sizeof(sf[0]));k++) dtAdd(sf[k],(k<3||k==9||k==10)?1:-1,7.3f,.20f,.65f,1.9f,DT_SIGN,k,1,1); }
    for(k=0;k<87;k++){
        float f=(k+.21f)/87;
        if((f>.544f&&f<.845f)||(f>.89f&&f<.96f))continue;
        dtAdd(f,(k%3)?-1:1,8.6f+(k%4)*1.35f,1.8f,.4f,1.05f+(k%3)*.26f,DT_CACTUS,100+k,0,0);
    }
    dtAdd(.038f,1,12,1.1f,4.5f,4.2f,DT_BILLBOARD,0,1,1);
    dtAdd(.662f,-1,10,1.0f,3.5f,3.5f,DT_BILLBOARD,1,1,1);
    for(k=0;k<22;k++){
        float f=.405f+k*.021f; int side=(k&1)?-1:1;
        dtAdd(f,side,7.4f+(k%3)*.6f,.65f,.72f,.85f,(k%3)?DT_CRATE:DT_BARREL,k,1,1);
    }
}
static void dtCollide(Car *c)
{
    int i,pass,gx,gz,xi=(int)(c->x*16),zi=(int)(c->z*16),cx=dtCell(xi),cz=dtCell(zi);
    for(pass=0;pass<2;pass++)for(gz=cz-1;gz<=cz+1;gz++)for(gx=cx-1;gx<=cx+1;gx++){
      if(gx<0||gx>=DT_GRID||gz<0||gz>=DT_GRID)continue;
      for(i=dtGridHead[gz*DT_GRID+gx];i>=0;i=dtGridNext[i]){
        DTObject *o=&dtObj[i];float dx,dz,a,b,pa,pb,nx,nz,vn;
        if((pass==0)!=o->fragile||!o->solid||o->broken||iabs(xi-o->ix)>440||iabs(zi-o->iz)>440)continue;
        if(c->y>o->y+o->h+.35f || c->y+1.2f<o->y)continue;
        dx=c->x-o->x;dz=c->z-o->z;a=dx*o->nx+dz*o->nz;b=dx*o->nz-dz*o->nx;
        if(o->type==DT_GASCANOPY){
            a-=(a<0?-1:1)*(o->hx-400.f/1024);
            b-=(b<0?-1:1)*(o->hz-500.f/1024);
            pa=.18f+c->cr-fabsf(a);pb=.18f+c->cr-fabsf(b);
        }else{pa=o->hx+c->cr-fabsf(a);pb=o->hz+c->cr-fabsf(b);}
        if(pa<=0||pb<=0)continue;
        if(o->type==DT_TRUCK && o->variant==1 && b<o->hz*.40f && c->y>=o->y+1.05f)continue;
        if(pa<pb){float sg=a<0?-1.0f:1.0f;nx=o->nx*sg;nz=o->nz*sg;}else{float sg=b<0?-1.0f:1.0f;nx=o->nz*sg;nz=-o->nx*sg;}
        vn=c->vx*nx+c->vz*nz;
        if(o->type==DT_PARKED){
            if(vn<-0.5f){float dx2=o->x-o->homeX-nx*fminf(1.0f,-vn*.045f),dz2=o->z-o->homeZ-nz*fminf(1.0f,-vn*.045f);
                float len2=dx2*dx2+dz2*dz2;if(len2>6.25f){float a=2.5f/sqrtf(len2);dx2*=a;dz2*=a;}
                o->x=o->homeX+dx2;o->z=o->homeZ+dz2;o->tx=floattof32(o->x);o->tz=floattof32(o->z);o->ix=(int)(o->x*16);o->iz=(int)(o->z*16);
                c->vx*=.86f;c->vz*=.86f;
            }continue;
        }
        if(o->fragile){
            if(vn<-2.0f || c->vx*c->vx+c->vz*c->vz>16.0f){
                o->broken=1;o->brokenAt=frameNo;{float slow=o->type==DT_CRATE?.99f:o->type==DT_GASPUMP?.91f:.94f;c->vx*=slow;c->vz*=slow;}
                if(c->isPlayer||inView(o->ix>>4,o->iz>>4,6))spawnPart(PT_DUST,o->x,o->y+.6f,o->z,c->vx*.2f,1.5f,c->vz*.2f,.75f);
                continue;
            }
        }
        {float pen=(pa<pb)?pa:pb;c->x+=nx*pen;c->z+=nz*pen;}
        if(vn<0.0f){c->vx-=1.2f*vn*nx;c->vz-=1.2f*vn*nz;
            if(vn<-5.0f){hitSrc=SRC_WALL;hitFx(c,(-vn-4.0f)*.35f,-nx,-nz);}
        }
      }
    }
    if(fabsf(c->x-roadX[c->idx])+fabsf(c->z-roadZ[c->idx])<8.f)return;
    {float lat,y,f=dtLocal(c->idx,c->x,c->z,&lat,&y);
      if(dtCliff(f)){
        int side=lat<0?-1:1;
        float at=f*npts;
        int a=(int)at%npts,b=(a+1)%npts;
        float t=at-(int)at;
        float left=dtCliffOff((float)a/npts,side);
        float right=dtCliffOff((float)b/npts,side);
        float ridge=left+t*(right-left);
        float limit=ridge+.38f-.48f*c->cr;
        if(fabsf(lat)>limit && fabsf(lat)<limit+6 && c->y<y+dtCliffTop(f,side)*.76f){float nx=nrmX[c->idx]*side,nz=nrmZ[c->idx]*side,pen=fabsf(lat)-limit,vn=c->vx*nx+c->vz*nz;
          c->x-=nx*pen;c->z-=nz*pen;if(vn>0){c->vx-=1.15f*vn*nx;c->vz-=1.15f*vn*nz;if(vn>5){hitSrc=SRC_WALL;hitFx(c,(vn-4)*.35f,nx,nz);}}}
      }
    }
}
/* All prop vertices are in units of 1/1024 m, transformed with a common scale of 4.
   This avoids overflowing the DS v16 +/-8 coordinate range on tall structures. */
static void dtV(const DTObject *o,int u,int v,int x,int y,int z)
{
    tv(u,v,(x*o->nnx+z*o->nnz)>>12,y,(x*o->nnz-z*o->nnx)>>12);
}
#define DTV(u,v,x,y,z) dtV(o,u,v,x,y,z)
static void dtBox(const DTObject *o,int x,int y,int z,int hx,int hy,int hz,int r,int g,int b,int tex)
{
    int x0=x-hx,x1=x+hx,y0=y-hy,y1=y+hy,z0=z-hz,z1=z+hz;
    int u=(tex==TX_WHITE)?8:512,v=(tex==TX_WHITE)?8:512;
    useTex(tex);glBegin(QUADS_MODE);glColor3b(r,g,b);
    DTV(0,0,x0,y1,z0);DTV(u,0,x1,y1,z0);DTV(u,v,x1,y1,z1);DTV(0,v,x0,y1,z1);
    glColor3b(r*8/10,g*8/10,b*8/10);
    DTV(0,v,x0,y0,z0);DTV(u,v,x1,y0,z0);DTV(u,0,x1,y1,z0);DTV(0,0,x0,y1,z0);
    DTV(0,v,x0,y0,z1);DTV(u,v,x1,y0,z1);DTV(u,0,x1,y1,z1);DTV(0,0,x0,y1,z1);
    glColor3b(r*7/10,g*7/10,b*7/10);
    DTV(0,v,x0,y0,z0);DTV(u,v,x0,y0,z1);DTV(u,0,x0,y1,z1);DTV(0,0,x0,y1,z0);
    DTV(0,v,x1,y0,z0);DTV(u,v,x1,y0,z1);DTV(u,0,x1,y1,z1);DTV(0,0,x1,y1,z0);
    glEnd();
}
static void dtMesa(const DTObject *o,int hx,int hz,int h)
{
    static const int ring[8][2]={{-640,-1024},{640,-1024},{1024,-540},{1024,590},{560,1024},{-600,1024},{-1024,540},{-1024,-560}};
    int k,j,x[8],z[8],xt[8],zt[8],yt[8];
    for(k=0;k<8;k++){
        int hsh=(o->variant*13+k*31)%17;
        x[k]=(ring[k][0]*hx)>>10;z[k]=(ring[k][1]*hz)>>10;
        xt[k]=x[k]*(68+hsh)/100;zt[k]=z[k]*(74+hsh/2)/100;yt[k]=h*(88+hsh)/100;
    }
    useTex(TX_ROAD_DIRT);glBegin(QUADS_MODE);
    for(k=0;k<8;k++){
        int sh=86+((k*17+o->variant*11)%28);j=(k+1)&7;
        glColor3b(2*sh,2*sh-5,2*sh-9);
        DTV(0,1020,x[k],0,z[k]);DTV(1020,1020,x[j],0,z[j]);DTV(1020,0,xt[j],yt[j],zt[j]);DTV(0,0,xt[k],yt[k],zt[k]);
    }
    glColor3b(195,125,77);
    for(k=1;k<7;k+=2){j=k+1;DTV(0,0,xt[0],yt[0],zt[0]);DTV(1020,0,xt[k],yt[k],zt[k]);DTV(1020,1020,xt[j],yt[j],zt[j]);DTV(0,1020,xt[(j+1)&7],yt[(j+1)&7],zt[(j+1)&7]);}
    glEnd();
}
static void dtMesaLow(const DTObject *o,int hx,int hz,int h)
{
    int k,j,x[4]={-hx,hx,hx,-hx},z[4]={-hz,-hz,hz,hz};
    useTex(TX_ROAD_DIRT);glBegin(QUADS_MODE);
    for(k=0;k<4;k++){
        j=(k+1)&3;glColor3b(k&1?185:215,k&1?177:212,k&1?174:209);
        DTV(0,1020,x[k],0,z[k]);DTV(1020,1020,x[j],0,z[j]);
        DTV(1020,0,x[j]*3/4,h,z[j]*3/4);DTV(0,0,x[k]*3/4,h,z[k]*3/4);
    }
    glColor3b(199,131,80);
    for(k=0;k<4;k++)DTV(8,8,x[k]*3/4,h,z[k]*3/4);
    glEnd();
}
/* Integral facade: each wall panel occupies its own non-overlapping area. */
static void dtBuilding(const DTObject *o,int hx,int hz,int h,int low){
    int x=o->side?-hx:hx,w=o->type==DT_WARE,t=w?516:4,b=t+504;
    int light=246-(o->variant%4)*11;
    useTex(TX_GRASS);glBegin(QUADS_MODE);
    glColor3b(light,light-5,light-13);
    for(int s=-1;s<=1;s+=2){
        DTV(2,b,s*x,-320,-hz);DTV(1020,b,s*x,-320,hz);
        DTV(1020,t,s*x,h,hz);DTV(2,t,s*x,h,-hz);
    }
    glColor3b(182,169,156);
    for(int s=-1;s<=1;s+=2){
        DTV(2,b,-hx,-320,s*hz);DTV(510,b,hx,-320,s*hz);
        DTV(510,t,hx,h,s*hz);DTV(2,t,-hx,h,s*hz);
    }
    glEnd();
    useTex(TX_WHITE);glBegin(QUADS_MODE);
    glColor3b(w?95:132,w?91:69,w?87:43);
    DTV(0,0,-hx,h,-hz);DTV(8,0,hx,h,-hz);DTV(8,8,hx,h,hz);DTV(0,8,-hx,h,hz);
    if(!low){
        int d=x+(x>0?1:-1)*(w?720:1260),y=h*(w?20:21)/32;
        glColor3b(w?114:162,w?103:76,w?93:47);
        DTV(0,0,x,y,-hz);DTV(0,0,d,y-300,-hz);DTV(0,0,d,y-300,hz);DTV(0,0,x,y,hz);
        glColor3b(72,49,39);
        DTV(0,0,d,y-300,-hz);DTV(0,0,d,y-530,-hz);DTV(0,0,d,y-530,hz);DTV(0,0,d,y-300,hz);
        glColor3b(83,74,67);
        DTV(0,0,x,h-220,-hz);DTV(0,0,x,h-220,hz);DTV(0,0,d,h-240,hz);DTV(0,0,d,h-240,-hz);
    }
    glEnd();
}
static void dtDrawObject(const DTObject *o,int low)
{
    int hx=o->ihx,hz=o->ihz,h=o->ih,side=o->side?-1:1;
    glPushMatrix();mtxT(o->tx,o->ty,o->tz);mtxS(inttof32(4),inttof32(4),inttof32(4));
    if(o->broken){
        int t=frameNo-o->brokenAt,dx=(t<15?t:15)*side*65;
        if(o->type==DT_GASCANOPY){dtBox(o,dx,240,0,hx,180,hz,148,67,43,TX_WHITE);}
        else if(o->type==DT_BILLBOARD){dtBox(o,dx,180,0,h/3,110,hz,70,103,121,TX_WHITE);}
        else if(o->type==DT_CRATE){dtBox(o,dx,100,0,hx,65,hz,165,119,76,TX_WHITE);}
        else if(o->type==DT_POLE)dtBox(o,dx,170,0,220,120,2850,91,65,44,TX_WHITE);
        else if(o->type==DT_FENCE||o->type==DT_RAIL||o->type==DT_MESH)dtBox(o,dx,150,0,250,90,hz,134,118,93,TX_WHITE);
        else dtBox(o,dx,160,300,hx>1000?1000:hx,130,hz>1700?1700:hz,123,95,63,TX_WHITE);
        glPopMatrix(1);return;
    }
    switch(o->type){
    case DT_MESA:case DT_ROCK:if(low)dtMesaLow(o,hx,hz,h);else dtMesa(o,hx,hz,h);break;
    case DT_ARCH:dtBox(o,0,10240,0,hx,2050,hz,188,107,60,TX_SAND);break;
    case DT_STORE:case DT_WARE:case DT_SHED:
        dtBuilding(o,hx,hz,h,low);break;
    case DT_TOWER:
        dtBox(o,0,h-1600,0,2200,1550,2200,105,83,65,TX_WHITE);
        dtBox(o,0,h-20,0,2380,210,2380,124,97,68,TX_WHITE);
        {int a,b;for(a=-1;a<=1;a+=2)for(b=-1;b<=1;b+=2)dtBox(o,a*1650,(h-3000)/2,b*1650,160,(h-3000)/2,160,91,75,60,TX_WHITE);}
        break;
    case DT_FENCE:case DT_RAIL:
        if(o->type==DT_FENCE && o->variant==19){dtBox(o,0,h/2,0,hx,h/2,hz,115,84,54,TX_WHITE);break;}
        dtBox(o,0,h*3/4,0,115,100,hz,165,171,176,TX_WHITE);
        dtBox(o,0,h/2,-hz+200,165,h/2,150,112,121,127,TX_WHITE);
        dtBox(o,0,h/2,hz-200,165,h/2,150,112,121,127,TX_WHITE);break;
    case DT_MESH:
        dtBox(o,0,h/2,-hz+80,80,h/2,80,124,133,139,TX_WHITE);
        dtBox(o,0,h/2,hz-80,80,h/2,80,124,133,139,TX_WHITE);
        {int k;useTex(TX_WHITE);glBegin(QUADS_MODE);glColor3b(132,139,145);
         for(k=0;k<4;k++){
            int z=-hz+(2*hz/4)*k, z2=z+hz/2;
            DTV(8,8,0,70,z);DTV(8,8,0,h-70,z2);DTV(8,8,0,h-70,z2+35);DTV(8,8,0,70,z+35);
            DTV(8,8,0,h-70,z);DTV(8,8,0,70,z2);DTV(8,8,0,70,z2+35);DTV(8,8,0,h-70,z+35);
         }
         glEnd();}break;
    case DT_TIRE:dtBox(o,0,h/2,0,hx,h/2,hz,70,67,61,TX_TIRES);break;
    case DT_POLE:
        dtBox(o,0,h/2,0,130,h/2,130,111,78,51,TX_WHITE);
        dtBox(o,0,h-330,0,1200,90,95,101,75,57,TX_WHITE);break;
    case DT_SIGN:
        dtBox(o,0,h/3,0,90,h/3,90,100,91,75,TX_WHITE);
        dtBox(o,0,h*3/4,0,700,400,90,39,38,33,TX_WHITE);
        {int sg=(o->variant&1)?1:-1;useTex(TX_WHITE);glBegin(QUADS_MODE);glColor3b(245,208,42);
        DTV(0,0,-sg*410,h*3/4+240,-103);DTV(8,0,sg*30,h*3/4+240,-103);DTV(8,8,sg*425,h*3/4,-103);DTV(0,8,sg*15,h*3/4,-103);
        DTV(0,0,sg*15,h*3/4,-103);DTV(8,0,sg*425,h*3/4,-103);DTV(8,8,sg*30,h*3/4-240,-103);DTV(0,8,-sg*410,h*3/4-240,-103);glEnd();}break;
    case DT_BILLBOARD:
        dtBox(o,0,h/3,-hz/2,170,h/3,170,88,75,61,TX_WHITE);
        dtBox(o,0,h/3,hz/2,170,h/3,170,88,75,61,TX_WHITE);
        dtBox(o,0,h*3/4,0,160,h/4,hz,76,113,135,TX_WHITE);break;
    case DT_CRATE:dtBox(o,0,h/2,0,hx,h/2,hz,161,105,60,TX_WHITE);break;
    case DT_BARREL:dtBox(o,0,h/2,0,hx,h/2,hz,128,80,52,TX_BARREL);break;
    case DT_CACTUS:
        if(o->variant>=100){
            useTex(TX_WHITE);glBegin(QUADS_MODE);
            for(int j=0;j<3;j++){
                int a=j*1200-1330,b=h*(j==1?10:6)/10;
                glColor3b(83,76,39);DTV(0,0,a-870,-180,-130);DTV(0,0,a+740,-180,120);
                glColor3b(155+(o->variant%3)*18,139,62);
                DTV(0,0,a+125,b-120,240);DTV(0,0,a-160,b,-200);
            }
            glEnd();break;
        }
        dtBox(o,0,h/2,0,230,h/2,230,89,115,58,TX_WHITE);
        dtBox(o,560,h*2/3,0,170,h/5,170,89,115,58,TX_WHITE);
        dtBox(o,280,h/2,0,420,160,170,89,115,58,TX_WHITE);break;
    case DT_PARKED:
        dtBox(o,0,225,0,hx*9/10,200,hz*4/5,39,40,42,TX_WHITE);
        dtBox(o,0,520,0,hx,350,hz,100+(o->variant%3)*36,90+(o->variant%2)*45,110,TX_WHITE);
        dtBox(o,0,1120,0,hx*3/4,280,hz/2,51,65,73,TX_WHITE);
        break;
    case DT_GASPUMP:
        dtBox(o,0,h/2,0,hx,h/2,hz,175,52,36,TX_WHITE);
        dtBox(o,0,h*3/4,hz+100,hx*3/4,h/6,28,215,209,173,TX_WHITE);break;
    case DT_GASCANOPY:
        dtBox(o,0,-230,0,hx+320,240,hz+320,144,134,120,TX_WHITE);
        dtBox(o,0,h-300,0,hx,300,hz,195,71,45,TX_WHITE);
        dtBox(o,0,h-305,0,hx+90,65,hz+90,225,220,199,TX_WHITE);
        for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)dtBox(o,a*(hx-400),h/2,b*(hz-500),180,h/2,180,165,156,139,TX_WHITE);
        break;
    case DT_TRUCK:
        dtBox(o,0,640,0,hx,420,hz,96,85,77,TX_WHITE);
        dtBox(o,0,1450,hz*2/3,hx,800,hz/3,139,137,118,TX_WHITE);
        if(o->variant==1)dtBox(o,0,1100,-hz/3,hx,100,hz*2/3,126,109,83,TX_WHITE);
        else dtBox(o,0,1280,-hz/3,hx,630,hz*2/3,126,109,83,TX_WHITE);
        if(!low){for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)dtBox(o,a*(hx-80),390,b*hz*2/3,170,390,430,42,43,42,TX_WHITE);}
        break;
    }
    glPopMatrix(1);
}
#undef DTV
/* Sagging telephone lines: two thin quads between neighbouring standing poles. */
static void dtDrawWires(void)
{
    int i,count=0;
    useTex(TX_WHITE);
    for(i=1;i<dtNPole && count<8;i++){
        const DTObject *a=&dtObj[dtPole[i-1]],*b=&dtObj[dtPole[i]];
        int dx=(a->ix+b->ix)/32-camXi,dz=(a->iz+b->iz)/32-camZi;
        float x,z,y1,y2,x1,x2,z1,z2;
        if(a->broken||b->broken||a->side!=b->side||dx*dx+dz*dz>90*90||!inView(camXi+dx,camZi+dz,20))continue;
        x=(a->x+b->x)*.5f;z=(a->z+b->z)*.5f;
        x1=(a->x-x)*256;z1=(a->z-z)*256;x2=(b->x-x)*256;z2=(b->z-z)*256;
        y1=(a->y+a->h-.35f)*256;y2=(b->y+b->h-.35f)*256;
        glPushMatrix();mtxT(floattof32(x),0,floattof32(z));mtxS(inttof32(16),inttof32(16),inttof32(16));
        glBegin(QUADS_MODE);glColor3b(67,48,35);
        tv(8,8,(int)x1,(int)y1,(int)z1);tv(8,8,0,(int)((y1+y2)*.5f-130),0);tv(8,8,0,(int)((y1+y2)*.5f-119),0);tv(8,8,(int)x1,(int)y1+11,(int)z1);
        tv(8,8,0,(int)((y1+y2)*.5f-130),0);tv(8,8,(int)x2,(int)y2,(int)z2);tv(8,8,(int)x2,(int)y2+11,(int)z2);tv(8,8,0,(int)((y1+y2)*.5f-119),0);
        glEnd();glPopMatrix(1);count++;
    }
}
/* Near scenery first; fixed polygon budget, no distance sorting each frame. */
static int dtCost(const DTObject *o,int low)
{
    if(o->type==DT_CACTUS&&o->variant>=100)return 3;
    if(o->broken)return 5;
    if(low&&(o->type==DT_MESA||o->type==DT_ROCK))return 5;
    if(o->type==DT_STORE||o->type==DT_WARE)return low?5:8;
    if(low&&(o->type==DT_STORE||o->type==DT_WARE||o->type==DT_SHED))return 8;
    switch(o->type){case DT_MESA:case DT_ROCK:return 11;case DT_ARCH:return 5;case DT_STORE:case DT_WARE:return 21;case DT_SHED:return 8;case DT_TOWER:return 30;case DT_FENCE:case DT_RAIL:case DT_CACTUS:case DT_BILLBOARD:return 15;case DT_TRUCK:return low?15:35;case DT_PARKED:return 15;case DT_GASPUMP:return 10;case DT_GASCANOPY:return 30;case DT_SIGN:return 12;case DT_MESH:return 18;case DT_POLE:return 10;default:return 5;}
}
static void dtDrawScene(void)
{
    int i,pass,cost=0,limit=perfLevel==0?280:(perfLevel==1?240:(perfLevel==2?200:160));
    for(pass=0;pass<3;pass++)for(i=0;i<dtN;i++){
        const DTObject *o=&dtObj[i];int dx=(o->ix>>4)-camXi,dz=(o->iz>>4)-camZi,d2=dx*dx+dz*dz,near=d2<42*42;
        int dist=(o->type==DT_MESA||o->type==DT_ARCH)?110:91, margin=(o->type==DT_MESA||o->type==DT_ARCH)?25:15;
        int big=(o->type==DT_STORE||o->type==DT_WARE||o->type==DT_MESA||o->type==DT_ARCH||o->type==DT_TOWER),low=!near||(perfLevel>=2&&d2>28*28),cst=dtCost(o,low);
        if((near?0:big?1:2)!=pass||d2>dist*dist||!inView(o->ix>>4,o->iz>>4,margin)||cost+cst>limit)continue;
        if(!near&&!big&&d2>55*55&&o->type!=DT_STORE&&o->type!=DT_WARE)continue;
        dtDrawObject(o,low);cost+=cst;
    }
    dtDrawWires();
}
/* The road shoulders have the same cross-section and elevation used by terrH.
   Use a factor 4 to prevent v16 clipping at 15m from the road centre. */
static void dtShoulders(int i)
{
    int v,town=(i>npts*55/100&&i<npts*85/100)||(i>npts*89/100&&i<npts*92/100);
    useTex(TX_SAND);glPushMatrix();mtxT(segTx[i],0,segTz[i]);mtxS(inttof32(8),inttof32(8),inttof32(8));
    glBegin(QUADS_MODE);glColor3b(town?167:216,town?176:183,town?193:138);
    for(v=0;v<8;v++){
        const short *p=dtShoulderV[i][v];int q=v&3;
        tv((q==1||q==2)?1020:0,(q>=2)?1020:0,p[0],p[1],p[2]);
    }
    glEnd();glPopMatrix(1);
}
/* Render alternative strips and a continuous cliff face along the actual path.
   Local vertices share exact endpoints with adjacent segments, no separated rocks. */
/* Build strips once on track entry. The stored vertex units are 1/64 m. */
static unsigned short dtFirst[MAXPTS+1];
static int dtQCount,dtQVert,dtQTex,dtQr,dtQg,dtQb,dtQx,dtQz;
static void dtStore(int u,int v,int x,int y,int z){
    if(dtQCount>=DT_QUAD_MAX)return;
    DtQuad *q=dtQuads+dtQCount;
    short *p=q->p[dtQVert];
    p[0]=u;p[1]=v;p[2]=(dtQx+x*8)>>6;p[3]=y>>3;p[4]=(dtQz+z*8)>>6;
    if(++dtQVert==4){dtQVert=0;q->tex=dtQTex;q->r=dtQr;q->g=dtQg;q->b=dtQb;dtQCount++;}
}
static void dtStripV(int i,int n,float off,float y,int u,int v){
    int j=(i+1)%npts;float cx=(roadX[i]+roadX[j])*.5f,cz=(roadZ[i]+roadZ[j])*.5f;
    dtStore(u,v,(int)((roadX[n]+nrmX[n]*off-cx)*512), (int)(y*512),(int)((roadZ[n]+nrmZ[n]*off-cz)*512));
}
static void dtBranchDraw(int i){
    int j=(i+1)%npts,k;float f=(float)i/npts,g=(float)j/npts;
    unsigned mask=dtBranchMask[i]|dtBranchMask[j];if(!mask)return;
    for(k=0;k<DT_BRANCHES;k++){
        if(!(mask&(1<<k)))continue;
        float a=dtBranchO[k][i],b=dtBranchO[k][j],ya=dtLaneY(k,f,roadH[i],a)+.08f,yb=dtLaneY(k,g,roadH[j],b)+.08f;
        if(fabsf(a)<2.0f&&fabsf(b)<2.0f)continue;
        float half=k==4?1.65f:k==1?2.5f:4.0f;
        float al=a-half,ar=a+half,bl=b-half,br=b+half;
        if((k==1||k==4)&&dtBranchLift(k,f)<=0&&dtBranchLift(k,g)<=0)continue;
        /* Split overlapping warehouse lanes on their shared midpoint. */
        if(k==2||k==3){int other=k==2?3:2;float oa=dtBranchO[other][i],ob=dtBranchO[other][j];
            if(fabsf(oa)>2&&fabsf(a-oa)<8){if(a>oa)al=fmaxf(al,(a+oa)*.5f);else ar=fminf(ar,(a+oa)*.5f);}
            if(fabsf(ob)>2&&fabsf(b-ob)<8){if(b>ob)bl=fmaxf(bl,(b+ob)*.5f);else br=fminf(br,(b+ob)*.5f);}}
        if(a>=0&&b>=0){al=fmaxf(al,HALFW);bl=fmaxf(bl,HALFW);ar=fmaxf(ar,al);br=fmaxf(br,bl);}
        else if(a<=0&&b<=0){ar=fminf(ar,-HALFW);br=fminf(br,-HALFW);al=fminf(al,ar);bl=fminf(bl,br);}
        if(ar-al<.01f&&br-bl<.01f)continue;
        dtQTex=k==0?TX_SAND:((k==1||k==4||k==3)?TX_WHITE:TX_ROAD_SAND);
        
        
        if(k==1||k==4){int ramp=dtBranchLift(k,f)>.05f||dtBranchLift(k,g)>.05f;dtQr=ramp?150:170;dtQg=ramp?105:145;dtQb=ramp?61:111;}
        else {dtQr=k==3?160:255;dtQg=k==3?162:255;dtQb=k==3?156:255;}
        dtStripV(i,i,al,dtLaneY(k,f,roadH[i],al)+.025f,0,0);dtStripV(i,i,ar,dtLaneY(k,f,roadH[i],ar)+.025f,1020,0);
        dtStripV(i,j,br,dtLaneY(k,g,roadH[j],br)+.025f,1020,512);dtStripV(i,j,bl,dtLaneY(k,g,roadH[j],bl)+.025f,0,512);
        if(dtBranchLift(k,f)>0||dtBranchLift(k,g)>0){int sd;float skirt=k==4?.27f:1.5f;dtQr=112;dtQg=k==4?74:106;dtQb=k==4?46:97;
            for(sd=-1;sd<=1;sd+=2){float aa=a+sd*half,bb=b+sd*half;
                dtStripV(i,i,aa,dtLaneY(k,f,roadH[i],aa),0,0);dtStripV(i,j,bb,dtLaneY(k,g,roadH[j],bb),1020,0);
                dtStripV(i,j,b+sd*(half+skirt),dtBaseY(g,roadH[j],b+sd*(half+skirt)),1020,512);dtStripV(i,i,a+sd*(half+skirt),dtBaseY(f,roadH[i],a+sd*(half+skirt)),0,512);
            }
        }
        if(k==3&&(dtBranchLift(k,f)>.15f||dtBranchLift(k,g)>.15f)){
            dtQTex=TX_WHITE;dtQr=k==3?108:102;dtQg=k==3?108:69;dtQb=k==3?101:40;
            float w=.09f;for(int q=-1;q<=1;q++){float aa=a+q*2.2f,bb=b+q*2.2f;
                dtStripV(i,i,aa-w,dtLaneY(k,f,roadH[i],aa-w)+.145f,8,8);dtStripV(i,i,aa+w,dtLaneY(k,f,roadH[i],aa+w)+.145f,8,8);
                dtStripV(i,j,bb+w,dtLaneY(k,g,roadH[j],bb+w)+.145f,8,8);dtStripV(i,j,bb-w,dtLaneY(k,g,roadH[j],bb-w)+.145f,8,8);}
        }
        if(k==1||k==4){
            /* Transverse seams between wooden boards; interpolation on actual ramp. */
            dtQTex=TX_WHITE;dtQr=87;dtQg=58;dtQb=36;
            float cx=(roadX[i]+roadX[j])*.5f,cz=(roadZ[i]+roadZ[j])*.5f;
            for(int q=1;q<=3;q++)for(int v=0;v<4;v++){
                float t=q*.25f+((v>=2)?.025f:0), left=(v==0||v==3)?al:ar, right=(v==0||v==3)?bl:br;
                float xx=(roadX[i]+nrmX[i]*left)*(1-t)+(roadX[j]+nrmX[j]*right)*t;
                float zz=(roadZ[i]+nrmZ[i]*left)*(1-t)+(roadZ[j]+nrmZ[j]*right)*t;
                float yy=dtLaneY(k,f,roadH[i],left)*(1-t)+dtLaneY(k,g,roadH[j],right)*t+.15f;
                dtStore(8,8,(int)((xx-cx)*512),(int)(yy*512),(int)((zz-cz)*512));
            }
        }(void)ya;(void)yb;
    }
}
/* A textured rock shelf with a rubble apron and a broken skyline. */
static void dtCliffDraw(int i){
    int j=(i+1)%npts;float f=(float)i/npts,g=(float)j/npts;
    if(!dtCliff(f)&&!dtCliff(g))return;
    dtQTex=TX_ROAD_DIRT;
    for(int sd=-1;sd<=1;sd+=2){
        int shade=sd>0?214:248;
        shade-=(i*13+(sd+2)*7)%26;
        for(int k=0;k<3;k++){
            int c=shade-(k==0?33:k==1?0:15);
            dtQr=c;dtQg=c*6/10+(k==0?21:0);dtQb=c*4/10+(k==0?12:0);
            for(int v=0;v<4;v++){
                int n=(v==1||v==2)?j:i,level=k+(v>=2);
                float s=(float)n/npts,a=dtCliffOff(s,sd),h=dtCliff(s)?dtCliffTop(s,sd):0;
                float r=((n*13+sd*5+55)%9)*.22f;
                float off=level==0?a-3.4f:level==1?a:level==2?a+1.6f+r:a+4.7f+r;
                float y=dtBaseY(s,roadH[n],sd*a)+(level==0?-.1f:level==1?h*.14f:level==2?h*.76f:h);
                dtStripV(i,n,sd*off,y,(i%4+(v==1||v==2))*256,level==0?1020:level==1?874:level==2?202:2);
            }
        }
    }
}
static void dtPrepareStrips(void){
    dtQCount=dtQVert=0;
    for(int i=0;i<npts;i++){
        dtFirst[i]=dtQCount;dtQx=segTx[i];dtQz=segTz[i];
        dtBranchDraw(i);dtCliffDraw(i);
    }
    dtFirst[npts]=dtQCount;
}
static void dtStaticStrips(const short *visible,int count){
    int t=-1;
    glPushMatrix();mtxS(inttof32(64),inttof32(64),inttof32(64));
    for(int k=0;k<count;k++){
        int i=visible[k];
        for(int a=dtFirst[i];a<dtFirst[i+1];a++){
            const DtQuad *q=&dtQuads[a];
            if(q->tex!=t){if(t!=-1)glEnd();t=q->tex;useTex(t);glBegin(QUADS_MODE);}
            glColor3b(q->r,q->g,q->b);
            for(int n=0;n<4;n++){const short *p=q->p[n];tv(p[0],p[1],p[2],p[3],p[4]);}
        }
    }
    if(t!=-1)glEnd();
    glPopMatrix(1);
}
/* Paint zebra crossings and the grated industrial ramp directly on the road mesh. */
static void dtRoadBands(int i,int grate)
{
    const int *v=segV[i];int k,bands=grate?6:5;
    useTex(TX_WHITE);glPushMatrix();mtxT(segTx[i],segTy[i],segTz[i]);glBegin(QUADS_MODE);
    glColor3b(grate?112:210,grate?115:204,grate?113:187);
    for(k=0;k<bands;k++){
        int a=k*4096/bands,b=a+(grate?90:290),p;
        for(p=0;p<4;p++){
            int r=(p==0||p==3)?0:3,q=(p==0||p==3)?9:6,t=(p<2)?a:b;
            tv(8,8,v[r]+(((v[q]-v[r])*t)>>12),v[r+1]+(((v[q+1]-v[r+1])*t)>>12)+320,v[r+2]+(((v[q+2]-v[r+2])*t)>>12));
        }
    }
    glEnd();glPopMatrix(1);
}
static void dtDrawRoad(void)
{
    int i,pass,far=perfLevel>=2?76:92,limit=perfLevel==0?42:perfLevel==1?37:perfLevel==2?32:29,count=0;
    short visible[42]; memset(dtRoadVis,0,(size_t)npts);
    /* Keep close road segments first, including shoulder geometry. */
    for(pass=0;pass<2;pass++)for(i=0;i<npts;i++){
        int dx=iabs(segCx[i]-camXi),dz=iabs(segCz[i]-camZi),near=dx<45&&dz<45;
        if((pass==0)!=near||dx>=far||dz>=far||!inView(segCx[i],segCz[i],18)||count>=limit)continue;
        dtRoadVis[i]=1;visible[count++]=i;dtShoulders(i);
    }
    dtStaticStrips(visible,count);
    for(pass=0;pass<2;pass++){
        useTex(pass?TX_SAND:TX_ROAD_SAND);
        for(i=1;i<npts;i++)if(dtRoadVis[i]&&dtDirtSeg[i]==pass)drawRoadSeg(i);
    }
    for(i=1;i<npts;i++)if(dtRoadVis[i]){
        if(i==dtIndex(.562f)||i==dtIndex(.651f)||i==dtIndex(.728f))dtRoadBands(i,0);
    }
    if(dtRoadVis[0]){useTex(TX_START);drawRoadSeg(0);}
}
static void dtDrawSky(float cx,float cz){
    useTex(TX_DIRT);glPushMatrix();mtxT(floattof32(cx),inttof32(13),floattof32(cz));mtxS(inttof32(99),inttof32(56),inttof32(99));
    glBegin(QUADS_MODE);
    for(int k=0;k<12;k++){
        int j=(k+1)%12,u=(k%3)*340;
        int l=240-5*iabs(k-3);
        glColor3b(255,l+9,l-6);
        tv(u,1016,skyC[k],-4096,skyS[k]);tv(u+340,1016,skyC[j],-4096,skyS[j]);
        tv(u+340,4,skyC[j],4096,skyS[j]);tv(u,4,skyC[k],4096,skyS[k]);
        tv(2,4,skyC[k],4096,skyS[k]);tv(2,4,skyC[j],4096,skyS[j]);
        tv(2,4,0,4096,0);tv(2,4,0,4096,0);
    }
    glEnd();glPopMatrix(1);
}

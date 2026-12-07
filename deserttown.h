/* V8: Desert Town. Included after drawGantry(), all renderer helpers are available.
   Uses existing DS texture slots. World props are generated once, then culled.
   Coarse collisions are local oriented boxes, not a per-triangle physics mesh. */
#pragma once
#define DT_MAXOBJ 320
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

typedef struct {
    float x,z,y,nx,nz,hx,hz,h;
    int ix,iz,nnx,nnz,tx,ty,tz,ihx,ihz,ih;
    unsigned char type,side,variant,broken,solid,fragile;
    int brokenAt;
} DTObject;
static DTObject dtObj[DT_MAXOBJ];
static int dtN,dtTexOn;
static int dtPole[48],dtNPole;
static unsigned char dtDirtSeg[MAXPTS],dtRoadVis[MAXPTS];
static short dtShoulderV[MAXPTS][8][3];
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
    dmaCopy(active?dtAsphalt:texDefs[TX_ROAD_SAND].data,glGetTexturePointer(texId[TX_ROAD_SAND]),8192);
    vramRestorePrimaryBanks(old); dtTexOn=active; curTex=-1;
}
static int dtIndex(float f){ int i=(int)(f*npts+0.5f); while(i>=npts)i-=npts; while(i<0)i+=npts; return i; }
static float dtGroundNear(float x,float z)
{
    int k,j,i,best=0; float bd=1.0e20f;
    for(k=0;k<npts;k+=7){float dx=x-roadX[k],dz=z-roadZ[k],d=dx*dx+dz*dz;if(d<bd){bd=d;best=k;}}
    j=best;
    for(k=-7;k<=7;k++){i=(j+k+npts)%npts;{float dx=x-roadX[i],dz=z-roadZ[i],d=dx*dx+dz*dz;if(d<bd){bd=d;best=i;}}}
    if(bd>400.0f)return 0.0f;
    return terrH(best,x,z);
}
/* Avoid putting a wall or building on an unrelated branch of the loop. */
static int dtClear(float x,float z,float nx,float nz,float hx,float hz)
{
    int j; for(j=0;j<npts;j+=2){
        float dx=roadX[j]-x,dz=roadZ[j]-z;
        float a=dx*nx+dz*nz,b=dx*nz-dz*nx;
        if(fabsf(a)<hx+HALFW+1.2f && fabsf(b)<hz+HALFW+1.2f) return 0;
    } return 1;
}
static void dtAdd(float f,int side,float off,float hx,float hz,float h,int type,int variant,int solid,int fragile)
{
    int i=dtIndex(f); float nx=nrmX[i],nz=nrmZ[i],x=roadX[i]+nx*off*side,z=roadZ[i]+nz*off*side;
    DTObject *o;
    if(dtN>=DT_MAXOBJ)return;
    if(solid && !fragile && !dtClear(x,z,nx,nz,hx,hz))return;
    o=&dtObj[dtN++]; memset(o,0,sizeof(*o));
    o->x=x;o->z=z;o->nx=nx;o->nz=nz;o->hx=hx;o->hz=hz;o->h=h;
    o->y=terrH(i,x,z);o->ix=(int)(x*16);o->iz=(int)(z*16);o->nnx=(int)(nx*4096);o->nnz=(int)(nz*4096);
    o->tx=floattof32(x);o->ty=floattof32(o->y);o->tz=floattof32(z);
    o->type=type;o->side=(side>0);o->variant=variant;o->solid=solid;o->fragile=fragile;
    o->ihx=(int)(hx*1024);o->ihz=(int)(hz*1024);o->ih=(int)(h*1024);
    {int cx=dtCell(o->ix),cz=dtCell(o->iz),id=dtN-1;dtGridNext[id]=-1;
     if(cx>=0&&cx<DT_GRID&&cz>=0&&cz<DT_GRID){int cell=cz*DT_GRID+cx;dtGridNext[id]=dtGridHead[cell];dtGridHead[cell]=(short)id;}}
}
static void dtBuild(void)
{
    int k,i; dtN=0;dtNPole=0;
    for(i=0;i<DT_GRID*DT_GRID;i++)dtGridHead[i]=-1;
    for(i=0;i<npts;i++){
        int j=(i+1)%npts,sd,v;float cx=(roadX[i]+roadX[j])*.5f,cz=(roadZ[i]+roadZ[j])*.5f;
        dtDirtSeg[i]=(unsigned char)dtDirt((float)i/npts);
        for(sd=0;sd<2;sd++)for(v=0;v<4;v++){
            int n=(v<2)?i:j,outer=(v==1||v==2),q=sd*4+v;
            float off=(outer?15.0f:HALFW)*(sd?1.0f:-1.0f);
            dtShoulderV[i][q][0]=(short)((roadX[n]+nrmX[n]*off-cx)*1024);
            dtShoulderV[i][q][1]=(short)(outer?-160:(roadH[n]-.025f)*1024);
            dtShoulderV[i][q][2]=(short)((roadZ[n]+nrmZ[n]*off-cz)*1024);
        }
    }
    /* Repeated sandstone escarpments: outside the hairpin, the descent, the dirt canyon,
       and behind both industrial areas. No random scatter on the racing line. */
    for(k=0;k<48;k++){
        float f=(float)k/48.0f; int town=f>=0.55f&&f<0.85f;
        int side=(k&1)?1:-1; float off=town?37.0f:22.0f+(k%4)*2.0f;
        dtAdd(f,side,off,9.0f+(k%3)*2.0f,11.0f+(k%4)*1.8f,13.0f+(k%5)*3.0f,DT_MESA,k,1,0);
        if(!town && (k%3)!=1)dtAdd(f,-side,off+3.0f,10.0f,12.0f,16.0f+(k%4)*3.0f,DT_MESA,k+7,1,0);
        if(!town && (k%4)==1)dtAdd(f,side,off+13.0f,5.5f,6.0f,25.0f,DT_MESA,k+13,1,0);
    }
    /* A low rock arch over the dirt road: the support piers are solid; the lintel
       is rendered above the cars, no invisible wall across the track. */
    dtAdd(.512f,-1,11.5f,3.0f,5.0f,11.0f,DT_MESA,41,1,0);
    dtAdd(.512f, 1,11.5f,3.0f,5.0f,11.0f,DT_MESA,42,1,0);
    dtAdd(.512f, 1,0.0f,13.0f,4.3f,4.0f,DT_ARCH,5,0,0);
    /* Roadside structures: west entrance market and shops; north warehouses;
       eastern narrow alley and industrial block, as in the reference. */
    for(k=0;k<16;k++){
        float f=.553f+.017f*k; int side=(k&1)?1:-1;
        int type=(k>=8)?DT_WARE:DT_STORE;
        dtAdd(f,side,12.7f+(k%3)*1.3f,5.0f+(k%2)*1.5f,8.0f,3.8f+(k%3)*.8f,type,k,1,0);
        if(k%3!=1)dtAdd(f,-side,15.5f,6.0f,8.5f,5.2f,type,k+17,1,0);
    }
    dtAdd(.556f,1,20,3.0f,3.0f,16.0f,DT_TOWER,0,1,0);
    dtAdd(.715f,-1,21,3.0f,3.0f,14.0f,DT_TOWER,1,1,0);
    dtAdd(.690f,1,22,6.0f,13.0f,7.0f,DT_WARE,22,1,0);
    dtAdd(.820f,1,14,4.8f,8.0f,6.0f,DT_WARE,25,1,0);
    dtAdd(.417f,-1,10.8f,3.3f,5.0f,3.5f,DT_SHED,3,1,0);
    dtAdd(.471f,1,13.0f,4.0f,4.8f,3.0f,DT_SHED,5,1,0);
    /* Junkyard entrance in the video: loose tyres, chain-link panels and boxes. */
    for(k=0;k<7;k++){
        float f=.400f+k*.009f;
        dtAdd(f,-1,8.0f,.20f,2.0f,1.8f,DT_MESH,k,1,1);
        dtAdd(f,1,7.4f+(k%2),.65f,.65f,.35f,DT_TIRE,k,1,1);
    }
    for(k=0;k<6;k++)dtAdd(.752f+k*.011f,(k&1)?1:-1,7.6f,.18f,1.8f,1.65f,DT_MESH,k,1,1);
    dtAdd(.756f,1,8.3f,1.1f,3.2f,1.9f,DT_TRUCK,1,1,0);
    dtAdd(.806f,-1,8.4f,1.1f,3.0f,2.2f,DT_TRUCK,2,1,0);
    /* Guardrails and wooden fences. Each short piece can detach independently. */
    for(k=0;k<34;k++){
        float f=.025f+k*.027f; int side=(k&2)?1:-1;
        if(f>.55f&&f<.84f)continue;
        dtAdd(f,side,7.5f,.15f,3.0f,.95f,DT_RAIL,k,1,1);
        if(k%3==0)dtAdd(f+.005f,side,8.5f,.22f,2.1f,1.1f,DT_FENCE,k,1,1);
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
        pa=o->hx+c->cr-fabsf(a);pb=o->hz+c->cr-fabsf(b);
        if(pa<=0||pb<=0)continue;
        if(pa<pb){float sg=a<0?-1.0f:1.0f;nx=o->nx*sg;nz=o->nz*sg;}else{float sg=b<0?-1.0f:1.0f;nx=o->nz*sg;nz=-o->nx*sg;}
        vn=c->vx*nx+c->vz*nz;
        if(o->fragile){
            if(vn<-2.0f || c->vx*c->vx+c->vz*c->vz>16.0f){
                o->broken=1;o->brokenAt=frameNo;c->vx*=.94f;c->vz*=.94f;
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
    useTex(TX_SAND);glBegin(QUADS_MODE);
    for(k=0;k<8;k++){
        int sh=86+((k*17+o->variant*11)%28);j=(k+1)&7;
        glColor3b(206*sh/100>255?255:206*sh/100,113*sh/100,62*sh/100);
        DTV(0,1020,x[k],0,z[k]);DTV(1020,1020,x[j],0,z[j]);DTV(1020,0,xt[j],yt[j],zt[j]);DTV(0,0,xt[k],yt[k],zt[k]);
    }
    glColor3b(195,125,77);
    for(k=1;k<7;k+=2){j=k+1;DTV(0,0,xt[0],yt[0],zt[0]);DTV(1020,0,xt[k],yt[k],zt[k]);DTV(1020,1020,xt[j],yt[j],zt[j]);DTV(0,1020,xt[(j+1)&7],yt[(j+1)&7],zt[(j+1)&7]);}
    glEnd();
}
static void dtMesaLow(const DTObject *o,int hx,int hz,int h)
{
    int k,j,x[4]={-hx,hx,hx,-hx},z[4]={-hz,-hz,hz,hz};
    useTex(TX_SAND);glBegin(QUADS_MODE);
    for(k=0;k<4;k++){
        j=(k+1)&3;glColor3b(k&1?170:206,k&1?94:122,k&1?53:73);
        DTV(0,1020,x[k],0,z[k]);DTV(1020,1020,x[j],0,z[j]);
        DTV(1020,0,x[j]*3/4,h,z[j]*3/4);DTV(0,0,x[k]*3/4,h,z[k]*3/4);
    }
    glColor3b(199,131,80);
    for(k=0;k<4;k++)DTV(8,8,x[k]*3/4,h,z[k]*3/4);
    glEnd();
}
/* Textured walls and a road-facing strip of windows. Not separate 3D window meshes. */
static void dtFacade(const DTObject *o,int hx,int hz,int h,int warehouse)
{
    int side=o->side?-1:1, x=side*(hx+12),k,step=hz/3, base=warehouse?500:850;
    useTex(TX_WHITE);glBegin(QUADS_MODE);
    for(k=-2;k<=2;k++){
        int z=k*step,w=step*8/19;
        glColor3b(warehouse?43:54,warehouse?48:70,warehouse?50:77);
        DTV(0,0,x,base,z-w);DTV(8,0,x,base,z+w);DTV(8,8,x,base+h/3,z+w);DTV(0,8,x,base+h/3,z-w);
    }
    glColor3b(warehouse?94:210,warehouse?93:178,warehouse?86:95);
    DTV(0,0,x,h*7/10,-hz+150);DTV(8,0,x,h*7/10,hz-150);DTV(8,8,x,h*9/10,hz-150);DTV(0,8,x,h*9/10,-hz+150);
    glEnd();
}
static void dtDrawObject(const DTObject *o,int low)
{
    int hx=o->ihx,hz=o->ihz,h=o->ih,side=o->side?-1:1;
    glPushMatrix();mtxT(o->tx,o->ty,o->tz);mtxS(inttof32(4),inttof32(4),inttof32(4));
    if(o->broken){
        int t=frameNo-o->brokenAt,dx=(t<15?t:15)*side*65;
        if(o->type==DT_POLE)dtBox(o,dx,170,0,220,120,2850,91,65,44,TX_WHITE);
        else if(o->type==DT_FENCE||o->type==DT_RAIL||o->type==DT_MESH)dtBox(o,dx,150,0,250,90,hz,134,118,93,TX_WHITE);
        else dtBox(o,dx,160,300,hx>1000?1000:hx,130,hz>1700?1700:hz,123,95,63,TX_WHITE);
        glPopMatrix(1);return;
    }
    switch(o->type){
    case DT_MESA:case DT_ROCK:if(low)dtMesaLow(o,hx,hz,h);else dtMesa(o,hx,hz,h);break;
    case DT_ARCH:dtBox(o,0,10240,0,hx,2050,hz,188,107,60,TX_SAND);break;
    case DT_STORE:case DT_WARE:case DT_SHED:
        dtBox(o,0,h/2,0,hx,h/2,hz, o->type==DT_WARE?162:213,o->type==DT_WARE?148:186,o->type==DT_WARE?133:147,TX_WALL);
        if(low)break;
        dtBox(o,0,h+130,0,hx+130,130,hz+130,87,75,62,TX_WHITE);
        if(o->type!=DT_SHED)dtFacade(o,hx,hz,h,o->type==DT_WARE);
        break;
    case DT_TOWER:
        dtBox(o,0,h-1600,0,2200,1550,2200,105,83,65,TX_WALL);
        dtBox(o,0,h-20,0,2380,210,2380,124,97,68,TX_WHITE);
        {int a,b;for(a=-1;a<=1;a+=2)for(b=-1;b<=1;b+=2)dtBox(o,a*1650,(h-3000)/2,b*1650,160,(h-3000)/2,160,91,75,60,TX_WHITE);}
        break;
    case DT_FENCE:case DT_RAIL:
        dtBox(o,0,h*3/4,0,115,100,hz,o->type==DT_RAIL?159:135,o->type==DT_RAIL?155:91,o->type==DT_RAIL?144:55,TX_WHITE);
        dtBox(o,0,h/2,-hz+200,165,h/2,150,94,79,61,TX_WHITE);
        dtBox(o,0,h/2,hz-200,165,h/2,150,94,79,61,TX_WHITE);break;
    case DT_MESH:
        dtBox(o,0,h/2,-hz+80,80,h/2,80,105,100,86,TX_WHITE);
        dtBox(o,0,h/2,hz-80,80,h/2,80,105,100,86,TX_WHITE);
        {int k;useTex(TX_WHITE);glBegin(QUADS_MODE);glColor3b(100,96,83);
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
        dtBox(o,0,h*3/4,0,160,h/4,hz,76,113,135,TX_WALL);break;
    case DT_CRATE:dtBox(o,0,h/2,0,hx,h/2,hz,161,105,60,TX_WALL);break;
    case DT_BARREL:dtBox(o,0,h/2,0,hx,h/2,hz,128,80,52,TX_BARREL);break;
    case DT_CACTUS:
        dtBox(o,0,h/2,0,230,h/2,230,89,115,58,TX_WHITE);
        dtBox(o,560,h*2/3,0,170,h/5,170,89,115,58,TX_WHITE);
        dtBox(o,280,h/2,0,420,160,170,89,115,58,TX_WHITE);break;
    case DT_TRUCK:
        dtBox(o,0,640,0,hx,500,hz,96,85,77,TX_WHITE);
        dtBox(o,0,1450,hz*2/3,hx,800,hz/3,139,137,118,TX_WALL);
        dtBox(o,0,1280,-hz/3,hx,630,hz*2/3,126,109,83,TX_WALL);break;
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
    if(o->broken)return 5;
    if(low&&(o->type==DT_MESA||o->type==DT_ROCK||o->type==DT_STORE||o->type==DT_WARE||o->type==DT_SHED))return 5;
    switch(o->type){case DT_MESA:case DT_ROCK:return 11;case DT_ARCH:return 5;case DT_STORE:case DT_WARE:return 16;case DT_SHED:return 10;case DT_TOWER:return 30;case DT_FENCE:case DT_RAIL:case DT_CACTUS:case DT_TRUCK:case DT_BILLBOARD:return 15;case DT_SIGN:return 12;case DT_MESH:return 18;case DT_POLE:return 10;default:return 5;}
}
static void dtDrawScene(void)
{
    int i,pass,cost=0,limit=perfLevel==0?280:(perfLevel==1?240:(perfLevel==2?200:160));
    for(pass=0;pass<3;pass++)for(i=0;i<dtN;i++){
        const DTObject *o=&dtObj[i];int dx=(o->ix>>4)-camXi,dz=(o->iz>>4)-camZi,d2=dx*dx+dz*dz,near=d2<42*42;
        int dist=(o->type==DT_MESA||o->type==DT_ARCH)?110:75, margin=(o->type==DT_MESA||o->type==DT_ARCH)?25:10;
        int big=(o->type==DT_MESA||o->type==DT_ARCH||o->type==DT_TOWER),low=!near||(perfLevel>=2&&d2>28*28),cst=dtCost(o,low);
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
    int v,town=i>npts*55/100&&i<npts*85/100;
    useTex(town?TX_WALL:TX_SAND);glPushMatrix();mtxT(segTx[i],0,segTz[i]);mtxS(inttof32(4),inttof32(4),inttof32(4));
    glBegin(QUADS_MODE);glColor3b(town?189:222,town?170:176,town?144:111);
    for(v=0;v<8;v++){
        const short *p=dtShoulderV[i][v];int q=v&3;
        tv((q==1||q==2)?1020:0,(q>=2)?1020:0,p[0],p[1],p[2]);
    }
    glEnd();glPopMatrix(1);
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
            tv(8,8,v[r]+(((v[q]-v[r])*t)>>12),v[r+1]+(((v[q+1]-v[r+1])*t)>>12)+24,v[r+2]+(((v[q+2]-v[r+2])*t)>>12));
        }
    }
    glEnd();glPopMatrix(1);
}
static void dtDrawRoad(void)
{
    int i,pass,far=perfLevel>=2?88:100,limit=perfLevel==0?50:perfLevel==1?44:perfLevel==2?38:34,count=0;
    memset(dtRoadVis,0,(size_t)npts);
    /* Keep close road segments first, including shoulder geometry. */
    for(pass=0;pass<2;pass++)for(i=0;i<npts;i++){
        int dx=iabs(segCx[i]-camXi),dz=iabs(segCz[i]-camZi),near=dx<45&&dz<45;
        if((pass==0)!=near||dx>=far||dz>=far||!inView(segCx[i],segCz[i],18)||count>=limit)continue;
        dtRoadVis[i]=1;count++;dtShoulders(i);
    }
    for(pass=0;pass<2;pass++){
        useTex(pass?TX_ROAD_DIRT:TX_ROAD_SAND);
        for(i=1;i<npts;i++)if(dtRoadVis[i]&&dtDirtSeg[i]==pass)drawRoadSeg(i);
    }
    for(i=1;i<npts;i++)if(dtRoadVis[i]){
        if(i*1000>=766*npts && i*1000<784*npts)dtRoadBands(i,1);
        else if(i==dtIndex(.562f)||i==dtIndex(.651f)||i==dtIndex(.728f))dtRoadBands(i,0);
    }
    if(dtRoadVis[0]){useTex(TX_START);drawRoadSeg(0);}
}
/* 24 textured-white gradient quads make a warm sunset skybox without adding VRAM. */
static void dtDrawSky(float cx,float cz)
{
    int k;useTex(TX_WHITE);glPushMatrix();mtxT(floattof32(cx),inttof32(13),floattof32(cz));mtxS(inttof32(99),inttof32(30),inttof32(99));
    glBegin(QUADS_MODE);
    for(k=0;k<12;k++){
        int k1=(k+1)%12,shine=6-iabs(k-3),shine2=6-iabs(k1-3);if(shine<0)shine=0;if(shine2<0)shine2=0;
        glColor3b(222,105+shine*15,55+shine*8);tv(8,8,skyC[k],-4096,skyS[k]);
        glColor3b(222,105+shine2*15,55+shine2*8);tv(8,8,skyC[k1],-4096,skyS[k1]);
        glColor3b(245,170+shine2*12,105+shine2*14);tv(8,8,skyC[k1],500,skyS[k1]);
        glColor3b(245,170+shine*12,105+shine*14);tv(8,8,skyC[k],500,skyS[k]);
        glColor3b(245,170+shine*12,105+shine*14);tv(8,8,skyC[k],500,skyS[k]);
        glColor3b(245,170+shine2*12,105+shine2*14);tv(8,8,skyC[k1],500,skyS[k1]);
        glColor3b(139,135,158);tv(8,8,skyC[k1],4096,skyS[k1]);tv(8,8,skyC[k],4096,skyS[k]);
    }
    glEnd();glPopMatrix(1);
}

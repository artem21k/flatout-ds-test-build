#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define MAXCTRL 56
#define SUBD 7
#define MAXPTS (MAXCTRL*SUBD)
#define HALFW 6.f
#define QUADS_MODE 1
#define VRAM_A_LCD 0
#define VRAM_B_LCD 0
#define VRAM_C_LCD 0
#define VRAM_D_LCD 0
#define PT_DUST 1
#define SRC_WALL 0
#define TX_ROAD_SAND 0
#define TX_SAND 1
#define TX_WHITE 2
#define TX_WALL 3
#define TX_BARREL 4
#define TX_ROAD_DIRT 5
#define TX_START 6
#define TX_TIRES 7
#define TX_GRASS 8
#define TX_DIRT 9
#define DC_FlushRange(a,b) ((void)0)
typedef unsigned int u32;
typedef struct { float x,z,y,vx,vz,cr; int isPlayer,idx; } Car;
typedef struct {const unsigned short *data; int w,h;} TexDef;
static int npts,camXi,camZi,perfLevel,frameNo,hitSrc,texId[10],curTex,skyC[12],skyS[12],mapId=3;
static float roadX[MAXPTS],roadZ[MAXPTS],nrmX[MAXPTS],nrmZ[MAXPTS],roadH[MAXPTS],seg2[MAXPTS];
static int segCx[MAXPTS],segCz[MAXPTS],segTx[MAXPTS],segTz[MAXPTS],segTy[MAXPTS],segV[MAXPTS][12];
static int verts,peak,polys,textureWrites,hitCount; static TexDef texDefs[10];
static int inttof32(int x){return x*4096;} static int floattof32(float x){return (int)(x*4096);}
static int iabs(int x){return abs(x);}
static int inView(int x,int z,int m){(void)x;(void)z;(void)m;return 1;}
static void useTex(int a){curTex=a;}
static void tv(int u,int v,int x,int y,int z){(void)u;(void)v;assert(x>=-32768&&x<=32767&&y>=-32768&&y<=32767&&z>=-32768&&z<=32767);verts++;if(verts%4==0)polys++;}
static void glPushMatrix(void){} static void glPopMatrix(int n){(void)n;} static void mtxT(int x,int y,int z){(void)x;(void)y;(void)z;} static void mtxS(int x,int y,int z){(void)x;(void)y;(void)z;}
static void glBegin(int x){(void)x;} static void glEnd(void){assert(verts%4==0);} static void glColor3b(int r,int g,int b){assert(r>=0&&r<=255&&g>=0&&g<=255&&b>=0&&b<=255);}
static u32 vramSetPrimaryBanks(int a,int b,int c,int d){(void)a;(void)b;(void)c;(void)d;return 0;} static void vramRestorePrimaryBanks(u32 x){(void)x;} static unsigned short ram[4096]; static void*glGetTexturePointer(int a){(void)a;return ram;} static void dmaCopy(const void*a,void*b,int n){assert(n==8192);memcpy(b,a,n);textureWrites++;}
static void spawnPart(int t,float x,float y,float z,float vx,float vy,float vz,float l){(void)t;(void)x;(void)y;(void)z;(void)vx;(void)vy;(void)vz;(void)l;}
static void hitFx(Car*c,float d,float nx,float nz){(void)c;(void)d;(void)nx;(void)nz;hitCount++;}
static float terrH(int i,float x,float z){float d=fabsf((x-roadX[i])*nrmX[i]+(z-roadZ[i])*nrmZ[i]);float k=d<=6?1:d>=15?0:(15-d)/9;return roadH[i]*k;}
static void drawRoadSeg(int i){(void)i;verts+=4;polys++;}
#include "../desertdata.h"
#include "../deserttown.h"
typedef struct {int n;float p[MAXCTRL][2];} TrackDef; static const TrackDef td=DT_TRACK_DEF;
static void build(void){
 float xx[MAXCTRL*16+1],zz[MAXCTRL*16+1],ll[MAXCTRL*16+1]; int n=td.n,k,s,i,j=0,mm=n*16; npts=n*SUBD; float len;
 for(k=0;k<n;k++)for(s=0;s<16;s++){
   float t=s/16.f,t2=t*t,t3=t2*t; float *out[2]={xx,zz}; i=k*16+s;
   for(int a=0;a<2;a++){float p0=td.p[(k+n-1)%n][a],p1=td.p[k][a],p2=td.p[(k+1)%n][a],p3=td.p[(k+2)%n][a];out[a][i]=.5f*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t2+(-p0+3*p1-3*p2+p3)*t3);}
 }
 xx[mm]=xx[0];zz[mm]=zz[0];ll[0]=0;for(i=0;i<mm;i++)ll[i+1]=ll[i]+hypotf(xx[i+1]-xx[i],zz[i+1]-zz[i]);len=ll[mm];
 for(i=0;i<npts;i++){float target=len*i/npts;while(j<mm-1&&ll[j+1]<target)j++;float t=(target-ll[j])/(ll[j+1]-ll[j]);roadX[i]=xx[j]+(xx[j+1]-xx[j])*t;roadZ[i]=zz[j]+(zz[j+1]-zz[j])*t;roadH[i]=dtHeight((float)i/npts)+dtRamp((float)i/npts);}
 float maxSlope=0,maxLocal=0;for(i=0;i<npts;i++){j=(i+1)%npts;int p=(i+npts-1)%npts;float x=roadX[j]-roadX[p],z=roadZ[j]-roadZ[p],l=hypotf(x,z);nrmX[i]=-z/l;nrmZ[i]=x/l;segCx[i]=(roadX[i]+roadX[j])*.5f;segCz[i]=(roadZ[i]+roadZ[j])*.5f;segTx[i]=floattof32((roadX[i]+roadX[j])*.5f);segTz[i]=floattof32((roadZ[i]+roadZ[j])*.5f);segTy[i]=floattof32((roadH[i]+roadH[j])*.5f);seg2[i]=powf(roadX[j]-roadX[i],2)+powf(roadZ[j]-roadZ[i],2);assert(seg2[i]>1);float slope=fabsf(roadH[j]-roadH[i])/sqrtf(seg2[i]);if(slope>maxSlope)maxSlope=slope;}
 for(i=0;i<npts;i++){j=(i+1)%npts;float cx=(roadX[i]+roadX[j])*.5f,cz=(roadZ[i]+roadZ[j])*.5f;int ids[4]={i,i,j,j};int side[4]={1,-1,-1,1};for(int k=0;k<4;k++){int q=ids[k];float x=roadX[q]+side[k]*6*nrmX[q]-cx,z=roadZ[q]+side[k]*6*nrmZ[q]-cz;maxLocal=fmaxf(maxLocal,fmaxf(fabsf(x),fabsf(z)));segV[i][k*3]=floattof32(x);segV[i][k*3+1]=floattof32(roadH[q]-(roadH[i]+roadH[j])*.5f);segV[i][k*3+2]=floattof32(z);}}
 printf("Track: %d controls, %d segments, %.2f units, max grade %.1f%%, max local road coordinate %.2f\n",n,npts,len,maxSlope*100,maxLocal);
}
int main(void){build();dtBuild();int count[21]={0},frag=0,breaktest=0;for(int i=0;i<dtN;i++){DTObject *o=&dtObj[i];count[o->type]++;if(o->fragile&&o->type!=DT_PARKED)frag++;}
 printf("Objects: %d total, %d breakable\n",dtN,frag);for(int i=0;i<21;i++)printf("type %d: %d\n",i,count[i]);assert(count[DT_ARCH]==1);assert(count[DT_MESA]>15);assert(count[DT_STORE]>3);assert(count[DT_WARE]>3);assert(count[DT_MESH]>0);assert(frag>60);
 for(int i=0;i<dtN;i++){DTObject *o=&dtObj[i];if(!o->fragile||o->type==DT_PARKED)continue;Car c={.x=o->x,.z=o->z,.y=o->y,.vx=-o->nx*10,.vz=-o->nz*10,.cr=1.2,.isPlayer=1,.idx=0};float best=1e20f;for(int j=0;j<npts;j++){float ds=hypotf(c.x-roadX[j],c.z-roadZ[j]);if(ds<best){best=ds;c.idx=j;}}dtCollide(&c);if(o->broken)breaktest++;}printf("Break collision test: %d/%d\n",breaktest,frag);assert(breaktest==frag);
 dtBuild();for(int i=0;i<npts;i++){Car c={.x=roadX[i],.z=roadZ[i],.y=roadH[i],.cr=1.25,.isPlayer=1,.idx=i};dtCollide(&c);assert(hypotf(c.x-roadX[i],c.z-roadZ[i])<.1f);}
 printf("Centreline collision-free at all %d samples\n",npts);
 for(int k=0;k<DT_BRANCHES;k++){int blocked=0;int prev=-1;for(int i=0;i<npts;i++){float f=(float)i/npts,off=dtBranchOff(k,f);if(fabsf(off)<7)continue;float x=roadX[i]+nrmX[i]*off,z=roadZ[i]+nrmZ[i]*off;Car c={.x=x,.z=z,.y=dtSurface(i,x,z),.cr=1.25,.isPlayer=1,.idx=i};for(int j=0;j<dtN;j++)if(dtObj[j].fragile||dtObj[j].type==DT_TRUCK)dtObj[j].solid=0;dtCollide(&c);if(hypotf(c.x-x,c.z-z)>.1)blocked++;int best=i;float bd=1e20f;for(int q=-3;q<=6;q++){int j=(i+npts+q)%npts;float dx=x-roadX[j],dz=z-roadZ[j],ds=dtStationDistance2(j,x,z,dx*dx+dz*dz);if(ds<bd){bd=ds;best=j;}}assert(abs(best-i)<=3);if(prev>=0)assert(best>=prev-1);prev=best;}assert(blocked==0);printf("Branch %d: no fixed obstruction (excluding intentional truck and breakables), progress test OK\n",k);}dtBuild();
 for(int k=0;k<DT_BRANCHES;k++){int samples=0;float lift=0;for(int i=0;i<npts;i++){float f=(float)i/npts,off=dtBranchOff(k,f);if(fabsf(off)<7)continue;float x=roadX[i]+nrmX[i]*off,z=roadZ[i]+nrmZ[i]*off;float y=dtSurface(i,x,z);assert(dtLaneDistance2(i,x,z)<9.0f);lift=fmaxf(lift,y-dtBaseY(f,roadH[i],off));samples++;}assert(samples>3);printf("Branch %d: %d independently driveable samples, max lift %.2f\n",k,samples,lift);}
 for(int i=0;i<dtN;i++)if(dtObj[i].type==DT_PARKED){DTObject *o=&dtObj[i];Car c={.x=o->x,.z=o->z,.y=o->y,.vx=-o->nx*10,.vz=-o->nz*10,.cr=1.2,.isPlayer=1,.idx=dtIndex(.75f)};float x=o->x,z=o->z;dtCollide(&c);assert(hypotf(o->x-x,o->z-z)>.1f);assert(!o->broken);assert(hypotf(c.vx,c.vz)<10);break;}
 printf("Parked vehicle moves and reduces speed without disappearing\n");
 for(int k=0;k<DT_BRANCHES;k++)if(k==1||k==3||k==4){int lip=0;float peak=0;for(int i=0;i<npts;i++){float f=(float)i/npts,off=dtBranchOff(k,f);if(fabsf(off)<7)continue;float x=roadX[i]+nrmX[i]*off,z=roadZ[i]+nrmZ[i]*off;peak=fmaxf(peak,dtSurface(i,x,z)-roadH[i]);if(dtRampLip(i,x,z))lip++;}assert(lip>0&&(k==4?(peak>.44f&&peak<.60f):peak>1.5f));printf("Ramp %d: %d lip samples, peak %.2f m\n",k,lip,peak);}
 assert(count[DT_TRUCK]==2&&count[DT_PARKED]==5&&count[DT_GASCANOPY]==1&&count[DT_GASPUMP]==3);
 for(int i=0;i<12;i++){skyC[i]=cos(i*6.283185/12)*4096;skyS[i]=sin(i*6.283185/12)*4096;}
 for(int level=0;level<4;level++){int worst=0;perfLevel=level;for(int i=0;i<npts;i++){camXi=roadX[i];camZi=roadZ[i];verts=polys=0;dtDrawSky(camXi,camZi);dtDrawRoad();dtDrawScene();if(polys>worst)worst=polys;}printf("LOD %d worst map-only polygons, no frustum reject: %d\n",level,worst);}
 printf("Strips: %d\n",dtQCount);assert(dtQCount<DT_QUAD_MAX);for(int t=0;t<10;t++)texDefs[t]=(TexDef){dtAsphalt,64,64};dtRoadTexture(1);dtRoadTexture(0);assert(textureWrites==10);printf("Texture slot round-trip test passed\n");return 0;}

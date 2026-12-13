#pragma once
#include "watercanal_art.h"
typedef struct {
    float x,y,z,vx,vy,vz,ground;
    int life,kind;
} WCLoose;
static WCLoose wcLoose[12];
static unsigned wcNext;
static void wcBoxQuad(int x0,int y0,int z0,int x1,int y1,int z1,int x2,int y2,int z2,int x3,int y3,int z3,int u,int v){
    tv(0,v,x0,y0,z0);tv(u,v,x1,y1,z1);tv(u,0,x2,y2,z2);tv(0,0,x3,y3,z3);
}
static void wcBoxBatch(float x,float y,float z,float w,float h,float d,int r,int g,int b){
    int x0=(int)((x-w)*64),x1=(int)((x+w)*64),z0=(int)((z-d)*64),z1=(int)((z+d)*64),y0=(int)(y*64),y1=(int)((y+h)*64);
    int xx=camXi*64<x*64?x0:x1,zz=camZi*64<z*64?z0:z1;
    int u=(int)clampf(w*256,64,8192),v=(int)clampf(d*256,64,8192),vh=(int)clampf(h*128,64,8192);
    if(x0==x1)x1++;
    if(y0==y1)y1++;
    if(z0==z1)z1++;
    glColor3b(r*9/10,g*9/10,b*9/10);
    wcBoxQuad(x0,y0,zz,x1,y0,zz,x1,y1,zz,x0,y1,zz,u,vh);
    glColor3b(r*3/4,g*3/4,b*3/4);
    wcBoxQuad(xx,y0,z0,xx,y0,z1,xx,y1,z1,xx,y1,z0,v,vh);
    glColor3b(r,g,b);
    wcBoxQuad(x0,y1,z0,x1,y1,z0,x1,y1,z1,x0,y1,z1,u,v);
    if(y>2.5f&&h<1.0f){glColor3b(r*3/5,g*3/5,b*3/5);wcBoxQuad(x0,y0,z0,x1,y0,z0,x1,y0,z1,x0,y0,z1,u,v);}
}
static void wcThrow(Car *c,float x,float y,float z,int kind){
    WCLoose *p=&wcLoose[wcNext++%12];
    *p=(WCLoose){x,y+.45f,z,c->vx*.52f,3.4f,c->vz*.52f,y,75,kind};
}
static void wcMoveLoose(void){
    for(int i=0;i<12;i++){
        WCLoose *p=&wcLoose[i];
        if(!p->life)continue;
        p->life--;
        p->vy-=18*DT;
        p->x+=p->vx*DT;
        p->z+=p->vz*DT;
        p->y+=p->vy*DT;
        if(p->y<p->ground){
            p->y=p->ground;
            p->vy*=-.32f;
            p->vx*=.78f;
            p->vz*=.78f;
        }
    }
}
static void wcDrawLoose(void){
    for(int i=0;i<12;i++){
        WCLoose *p=&wcLoose[i];
        if(!p->life)continue;
        int post=p->kind==4||p->kind==6;
        float w=post?1.3f:p->kind==5?.95f:.36f;
        wcBoxBatch(p->x,p->y,p->z,w,post?.16f:.39f,post?.12f:.35f,
                   p->kind==2?196:114,112,p->kind==8?189:90);
    }
}
static void wcDrawSigns(void){
    for(unsigned i=0;i<sizeof(wcSigns)/sizeof(*wcSigns);i++){
        const short *p=wcSigns[i];
        int x=p[0],z=p[1],y=p[2],dx=p[3],dz=p[4];
        if(iabs(x/64-camXi)>45 || iabs(z/64-camZi)>45 || !inView(x/64,z/64,4))continue;
        glColor3b(33,31,28);
        wcBoxQuad(x-dx,y,z-dz,x+dx,y,z+dz,x+dx,y+96,z+dz,x-dx,y+96,z-dz,0,0);
        x-=dz/20; z+=dx/20;
        dx=dx*p[5]/3; dz=dz*p[5]/3;
        glColor3b(255,192,29);
        for(int side=-1;side<=1;side+=2){
            int edge=y+48+side*41;
            wcBoxQuad(x-dx,edge,z-dz,x,edge,z,x+dx,y+48,z+dz,x,y+48,z,0,0);
        }
    }
}
#define COUNT31(a) (sizeof(a)/sizeof((a)[0]))
static const int wcSlots[]={WC_SLOTS};
static unsigned char broken31[COUNT31(wcItems)];
static int tilesActive;
static void wcTexture(int active){
    if(tilesActive==active)return;
    unsigned offset=0;
    DC_FlushRange(wcTiles,sizeof wcTiles);
    for(unsigned i=0;i<COUNT31(wcSlots);i++){
        int id=wcSlots[i];
        unsigned size=texDefs[id].w*texDefs[id].h;
        if(!active)DC_FlushRange(texDefs[id].data,size*2);
        void *dst=glGetTexturePointer(texId[id]);
        if(dst){
            u32 old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
            dmaCopy(active?wcTiles+offset:texDefs[id].data,dst,size*2);
            vramRestorePrimaryBanks(old);
        }
        offset+=size;
    }
    curTex=-1;
    tilesActive=active;
}
static void wcBuild(void){
    memset(broken31,0,sizeof broken31);
    memset(wcLoose,0,sizeof wcLoose);
    wcStep=wcNext=0;
}
static inline int wcSample(int x,int z){
    int tile=wcTileIndex[(z>>4)*32+(x>>4)];
    return wcGround[tile*256+(z&15)*16+(x&15)]-64;
}
static float wcSurface(int i,float x,float z){
    int u=(int)((x+256)*256),v=(int)((z+272)*256);
    int a=u>>8,b=v>>8;
    if((unsigned)a>=511 || (unsigned)b>=367)return roadH[i];
    int fx=u&255,fz=v&255;
    int lo=wcSample(a,b)*(256-fx)+wcSample(a+1,b)*fx;
    int hi=wcSample(a,b+1)*(256-fx)+wcSample(a+1,b+1)*fx;
    return (lo*(256-fz)+hi*fz)*(1.0f/(65536*24));
}
static int wcSector(int x,int z);
/* Each branch has a separate contact surface, independent of the roof. */
typedef struct {float x,z,y;} WCPortal;
static const WCPortal east[]={
    {184,31.5,1.4375},{194,30.8,1.4375},{204,29.8,1.4375},
    {210,28,1.4375},{215.4,24.7,1.4375},{220,20,1.4375},
    {223.5,16,1.4375},{227,9,1.4375},{230,4,1.4375},{234,-6,1.4375}
};
static const WCPortal west[]={
    {-193,34,0},{-193,41,0},{-188.3,49.8,0},{-180.4,56.6,0},
    {-170.1,59.9,0},{-160.5,56.9,0},{-155,55,0},{-150,53.5,.39},
    {-143,51,1.32},{-134.3,48,2.78},{-130,46,2.73},{-122,40,.21}
};
static int wcPassage(float x,float z,float *height){
    const WCPortal *line;
    int count;
    float radius;
    if(x>182 && x<239 && z>-9 && z<37){
        line=east;count=COUNT31(east);radius=6.05f;
    }else if(x>-202 && x<-119 && z>31 && z<67){
        line=west;count=COUNT31(west);radius=6.45f;
    }else if(x>-28 && x<15 && z>27.28f && z<32.38f){
        *height=x<-16 ? -1.0f-(x+27)*.04545f : x<0 ? -1.5f : -1.5f+x*(1.5f/14);
        return 3;
    }else return 0;
    float best=radius*radius;
    int result=0;
    for(int j=1;j<count;j++){
        const WCPortal *a=line+j-1,*b=a+1;
        float dx=b->x-a->x,dz=b->z-a->z;
        float u=x-a->x,v=z-a->z;
        if(fabsf(u)>17||fabsf(v)>17)continue;
        float t=clampf((dx*u+dz*v)/(dx*dx+dz*dz),0,1);
        u-=dx*t;v-=dz*t;
        float d=u*u+v*v;
        if(d<best){
            best=d;*height=a->y+(b->y-a->y)*t;
            result=line==east?1:2;
        }
    }
    return result;
}
static int wcRoofLane(float x,float z){
    if(x<-136.65f && x>=-175.65f)return z>=-206.50f && z<=-191.4f;
    return x<=-69.5f && x>=-136.65f && z>=-205.55f && z<=(x>-86.5f?-199.8f:-196.75f);
}
static float wcRampY(float x){
    if(x<-136.65f)return 8.2f;
    return 4.203125f+clampf((-69.5f-x)/17.f,0,1)*4.08f;
}
static float wcContact(int i,float x,float z,float previous){
    float h;
    if(wcRoofLane(x,z)){
        h=wcRampY(x);
        if(previous>=h-1.05f)return h;
    }
    int tunnel=wcPassage(x,z,&h);
    if(tunnel==1||tunnel==2)return h;
    if(tunnel==3&&previous<h+1.72f)return h;
    /* At an oblique entrance the height map may contain the deck.
       Hold the lower level up to the facing of the abutment. */
    if(x>190&&x<234&&z>7&&z<35&&previous<2.6f&&z>20-(x-214)*.97f-5.f){
        float ground=wcSurface(i,x,z);
        if(ground>3.2f)return 1.4375f;
    }
    if(x<-152&&x>-200&&z>40&&z<66&&previous<1.35f&&wcSurface(i,x,z)>2)return 0;
    if(x>-24&&x<10&&z>26.8f&&z<32.8f&&previous<-.75f)
        return x<-16?-1-(x+27)*.04545f:x<0?-1.5f:-1.5f+x*(1.5f/14);
    return wcSurface(i,x,z);
}
static int wcRedundant(const short *w){
    int x=w[0]+w[2],z=w[1]+w[3];
    if(x>=-22500 && x<=-21090 && z>=-26310 && z<=-24490 && w[4]<255 && (w[0]==w[2]||w[1]==w[3]))return 1;
    if(x>-9840 && x<-8980 && z>-26360 && z<-25550 && w[5]<=390)return 1;
    return x>=-23640 && x<=-22700 && z>=-25520 && z<=-25000 &&
           (w[0]==w[2]||w[1]==w[3]);
}
static void wcCamera(const Car *p,float *ex,float *ey,float *ez,float *ly){
    float floor;
    int tunnel=wcPassage(p->x,p->z,&floor);
    if(tunnel && p->y<floor+1.7f){
        float ceiling=floor+(tunnel==2?2.18f:1.89f);
        if(tunnel==2 && p->x>-150){
            /* The exit climbs under a flat bridge. Bring the eye past its lip. */
            ceiling=fminf(ceiling,3.72f);
            if(p->x>-134.f)ceiling+=clampf((p->x+134.f)*.3f,0,2.1f);
        }
        *ey=fminf(*ey,ceiling);
        *ly=fminf(*ly,ceiling-.48f);
        *ex=p->x+(*ex-p->x)*.72f;
        *ez=p->z+(*ez-p->z)*.72f;
    }
    if(p->x<20 && p->z<-150 && p->x>-232 && p->z>-260){
        if(p->y<6.1f && p->z>-214 && p->z<-190){*ey=fminf(*ey,7.34f);*ly=fminf(*ly,7.f);}
        /* Pull the camera forward when a storefront lies behind the car. */
        float dx=*ex-p->x,dz=*ez-p->z;
        int cell=wcSector((int)floorf(p->x),(int)floorf(p->z));
        if((unsigned)cell>=736)return;
        float limit=(p->x<-163 && p->x>-190 && p->z<-184 && p->z>-209 && p->y<6.1f)?.58f:1.f;
        for(int j=wcWallStart[cell];j<wcWallStart[cell+1];j++){
            const short *w=wcWalls[wcWallIdx[j]];
            if(wcRedundant(w))continue;
            if(w[5]<64*(p->y+.8f)||w[4]>64*(*ey))continue;
            float a=(w[2]-w[0])/64.f,b=(w[3]-w[1])/64.f;
            float det=dx*b-dz*a;
            if(fabsf(det)<.001f)continue;
            float x=w[0]/64.f-p->x,z=w[1]/64.f-p->z;
            float t=(x*b-z*a)/det,u=(x*dz-z*dx)/det;
            if(t>.05f && t<limit && u>=0 && u<=1)limit=fmaxf(.12f,t-.08f);
        }
        *ex=p->x+dx*limit;*ez=p->z+dz*limit;
    }
}
/* Return walls and sill of the diagonal shop. Roof stays driveable. */
/* Close the missing side faces of the two high lintels and the diagonal
   storefront. Leave the street beneath the overhang unobstructed. */
static void wcShopPanel(int x,int z,int a,int b,int base,int top,int shade){
    glColor3b(shade,shade-8,shade-18);
    wcBoxQuad(x,base,z,a,base,b,a,top,b,x,top,z,1024,512);
}
static void wcShopShell(void){
    if(camZi>-151||camXi>0)return;
    useTex(TX_WALL);glBegin(QUADS_MODE);
    if(iabs(camXi+176)<59&&iabs(camZi+206)<57){
        wcShopPanel(-11585,-12960,-10906,-13632,481,589,221);
        wcShopPanel(-10906,-13632,-10682,-13408,481,589,176);
        wcShopPanel(-10682,-13408,-11360,-12736,481,589,198);
        wcShopPanel(-11360,-12736,-11585,-12960,481,589,173);
        wcBoxQuad(-11585,481,-12960,-11360,481,-12736,-10682,481,-13408,-10906,481,-13632,1024,256);
        wcShopPanel(-11582,-12959,-11361,-13179,266,483,202);
        wcShopPanel(-11361,-13179,-11126,-12965,266,483,189);
        wcShopPanel(-11126,-12965,-11361,-12738,266,483,181);
        wcShopPanel(-11361,-12738,-11582,-12959,266,483,179);
    }
    glEnd();
    useTex(TX_WHITE);glBegin(QUADS_MODE);
    if(iabs(camXi+152)<60){
        wcBoxBatch(-151.6f,4.12f,-224.3f,12.34f,5.06f,3.15f,98,106,108);
        wcBoxBatch(-151.6f,7.65f,-220.89f,12.55f,.26f,.18f,176,164,127);
        for(int j=0;j<=5;j++)wcBoxBatch(-164.f+j*4.96f,4.16f,-220.94f,.12f,3.5f,.14f,206,202,180);
    }
    if(iabs(camXi+110)<60){
        wcBoxBatch(-112.7f,4.1f,-231.1f,12.4f,6.53f,3.05f,113,119,122);
        wcBoxBatch(-90.2f,4.1f,-227.2f,9.9f,9.8f,4.55f,115,117,112);
    }
    glEnd();
}
static void wcStoreReturn(void){
    if(iabs(camXi+172)>57||iabs(camZi+204)>54)return;
    useTex(TX_BLOCK);glBegin(QUADS_MODE);
    glColor3b(195,187,175);
    wcBoxQuad(-11238,505,-12480,-10547,505,-13146,-10547,505,-12480,-11014,505,-12250,1300,768);
    wcBoxQuad(-11238,499,-12480,-11014,499,-12250,-10547,499,-12480,-10547,499,-13146,1300,768);
    glColor3b(154,153,146);
    wcBoxQuad(-11238,499,-12480,-10547,499,-13146,-10547,527,-13146,-11238,527,-12480,2048,96);
    glEnd();
    useTex(TX_WHITE);glBegin(QUADS_MODE);
    wcBoxBatch(-170.15f,7.87f,-197.94f,5.52f,.34f,3.f,184,173,150);
    wcBoxBatch(-168.1f,7.87f,-203.18f,3.45f,.34f,2.25f,184,173,150);
    glEnd();
}
static void wcRoofDraw(void){
    wcShopShell();wcStoreReturn();
    if(iabs(camXi+107)>92 || iabs(camZi+202)>60)return;
    useTex(TX_SAND);
    glBegin(QUADS_MODE);
    glColor3b(205,178,133);
    wcBoxQuad(-4448,269,-13155,-4448,269,-12787,-5536,531,-12787,-5536,531,-13155,1024,2048);
    glColor3b(138,108,78);
    for(int z=-13155;z<=-12787;z+=368)
        wcBoxQuad(-4448,269,z,-5536,269,z,-5536,530,z,-4448,269,z,1024,512);
    glColor3b(223,218,201);
    wcBoxQuad(-8089,530,-13155,-8089,530,-12592,-8746,530,-12592,-8746,530,-13155,1024,1536);
    glEnd();
}

static float wcDriveDistance2(int i,float x,float z,float d){
    (void)i;
    float h;
    if(wcPassage(x,z,&h)||wcRoofLane(x,z))return fminf(d,24);
    if(x<-132 && x>-210 && z<-167 && z>-221)return fminf(d,32);
    /* Shop service road and the outer turn beyond the diagonal storefront. */
    if(x>-208&&x<36&&z<-203&&z>-247){
        float dz=z+(x<-165?216.0f:x<-80?218.0f:224.0f);
        d=fminf(d,dz*dz);
        if(x>-80&&x<30)d=fminf(d,(z+238)*(z+238));
        if(x<-155&&x>-192)d=fminf(d,(z+230)*(z+230));
    }
    if(x>180 && x<245 && z>-15 && z<40)return fminf(d,48);
    return d;
}
static void wcAttitude(int i,float x,float z,float sn,float cs,float *pitch,float *roll){
    (void)i;
    int a=(int)(x+256.5f),b=(int)(z+272.5f);
    *pitch=*roll=0;
    if(a<1||a>=511||b<1||b>=367)return;
    int dx=wcSample(a+1,b)-wcSample(a-1,b);
    int dz=wcSample(a,b+1)-wcSample(a,b-1);
    if(!dx&&!dz)return;
    *pitch=clampf((dx*sn-dz*cs)/48,-.4f,.4f);
    *roll=clampf((dx*cs+dz*sn)/48,-.4f,.4f);
}
static void wcDrawRoad(void){
    glPushMatrix();
    mtxS(inttof32(64),inttof32(64),inttof32(64));
    int x=camXi*64,z=camZi*64;
    useTex(TX_GRASS);
    glBegin(QUADS_MODE);
    glColor3b(110,120,100);
    tv(0,0,x-5500,-190,z-5500);tv(14000,0,x+5500,-190,z-5500);
    tv(14000,14000,x+5500,-190,z+5500);tv(0,14000,x-5500,-190,z+5500);
    glEnd();
    wcRoofDraw();
    int sector=((camXi+320)>>6)+10*((camZi+320)>>6);
    if((unsigned)sector>=80){glPopMatrix(1);return;}
    int current=-1;
    for(int n=wcOffset[sector];n<wcOffset[sector+1];n++){
        int i=wcCluster[n];
        const short *g=wcGroups[i];
        int radius=g[2],range=radius+(perfLevel>=2?47:61);
        if(iabs(g[0]-camXi)>range||iabs(g[1]-camZi)>range||!inView(g[0],g[1],radius))continue;
        if(g[3]!=current){
            if(current>=0)glEnd();
            current=g[3];
            useTex(wcSlots[current]);
            glBegin(QUADS_MODE);
            glColor3b(245,244,239);
        }
        for(int j=g[4];j<g[4]+g[5];j++){
            /* V31 mesh indices of sealed ramp entry and duplicate shop shells. */
            if((j>=4452 && j<=4459) || (j>=6479 && j<=6486) || j==1426 || j==1427 || j==1493 || (j>=3243 && j<=3245) || (j>=4331 && j<=4334) ||
               (j>=6438 && j<=6441))continue;
            const unsigned short *p=wcFaces[j];
            for(int k=0;k<8;k+=2){
                const short *point=wcPoints[p[k]];
                int uv=p[k+1];
                tv((signed char)uv*32,(signed char)(uv>>8)*32,point[0],point[1],point[2]);
            }
        }
    }
    if(current>=0)glEnd();
    glPopMatrix(1);
}
static void wcObject(const short *p){
    int x=p[0],z=p[1],y=p[2],a=p[3],b=p[4],kind=p[5],h=p[6];
    if(kind==1||kind==13||kind==11||kind==12){
        if(kind==13)glColor3b(115,175,198);
        else if(kind==11)glColor3b(121,116,112);
        else glColor3b(173,135,91);
        if(kind==13 && x<-10240 && z<-12480 && z>-14080){
            /* Keep the glass breakable but leave a sightline between its edges. */
            wcBoxQuad(x-a,y,z-b,x+a,y,z+b,x+a,y+9,z+b,x-a,y+9,z-b,0,0);
            wcBoxQuad(x-a,y+h-9,z-b,x+a,y+h-9,z+b,x+a,y+h,z+b,x-a,y+h,z-b,0,0);
            return;
        }
        if(kind==12){
            wcBoxQuad(x-101,y+h,z-219,x+101,y+h,z-219,x+101,y+h,z+219,x-101,y+h,z+219,0,0);
        }else if(kind==1){
            for(int j=0;j<2;j++){
                int l=y+12+j*h/2;
                wcBoxQuad(x-a,l,z-b,x+a,l,z+b,x+a,l+10,z+b,x-a,l+10,z-b,0,0);
            }
            wcBoxQuad(x-a-3,y,z-b-3,x-a+3,y,z-b+3,x-a+3,y+h,z-b+3,x-a-3,y+h,z-b-3,0,0);
        }else wcBoxQuad(x-a,y,z-b,x+a,y,z+b,x+a,y+h,z+b,x-a,y+h,z-b,0,0);
        return;
    }
    float X=x/64.f,Y=y/64.f,Z=z/64.f;
    if(kind==9){
        wcBoxBatch(X,Y,Z,.18f,4,.18f,111,83,58);
        for(int j=0;j<2;j++){
            int dx=j?120:0,dz=j?0:120;
            glColor3b(64+j*18,107+j*15,57);
            wcBoxQuad(x-dx,y+184,z-dz,x+dx,y+184,z+dz,x+dx/2,y+427,z+dz/2,x-dx/2,y+427,z-dz/2,0,0);
        }
    }else if(kind==4){
        wcBoxBatch(X,Y,Z,.10f,h/64.f,.10f,122,126,132);
        wcBoxBatch(X,Y+h/64.f,Z,.59f,.15f,.23f,248,231,177);
    }else if(kind==6){
        glColor3b(252,100,26);
        wcBoxQuad(x-15,y,z-5,x+15,y,z+5,x+2,y+45,z+1,x-2,y+45,z-1,0,0);
        wcBoxQuad(x-5,y,z+15,x+5,y,z-15,x+1,y+45,z-2,x-1,y+45,z+2,0,0);
    }else{
        float w=kind==8?.89f:kind==10?.52f:.37f;
        wcBoxBatch(X,Y,Z,w,h/64.f,.38f,kind==2?182:kind==5?192:77,kind==5?145:87,kind==5?89:82);
    }
}
static int wcSector(int x,int z){
    return ((z+272)>>4)*32+((x+256)>>4);
}
static void wcDrawScene(void){
    glPushMatrix();
    mtxS(inttof32(64),inttof32(64),inttof32(64));
    useTex(TX_WHITE);
    glBegin(QUADS_MODE);
    wcDrawSigns();
    wcDrawLoose();
    for(int z=camZi-48;z<=camZi+48;z+=16){
        if(z<-272||z>=96)continue;
        for(int x=camXi-48;x<=camXi+48;x+=16){
            if(x<-256||x>=256)continue;
            int cell=wcSector(x,z);
            for(int j=wcItemStart[cell];j<wcItemStart[cell+1];j++){
                int k=wcItemIdx[j];
                const short *p=wcItems[k];
                int a=p[0]>>6,b=p[1]>>6,range=p[5]==9||p[5]==4?47:32;
                if(broken31[k]||wcSector(a,b)!=cell||iabs(a-camXi)>range||iabs(b-camZi)>range||!inView(a,b,5))continue;
                wcObject(p);
            }
        }
    }
    glEnd();
    glPopMatrix(1);
}
static void wcCollide(Car *c){
    if(!c->alive)return;
    int x=(int)(c->x*64),z=(int)(c->z*64),y=(int)(c->y*64);
    if(x<-16384||x>=16384||z<-17408||z>=6144)return;
    int cell=wcSector(x>>6,z>>6),radius=(int)(c->cr*64);
    for(int j=wcItemStart[cell];j<wcItemStart[cell+1];j++){
        int n=wcItemIdx[j];
        const short *p=wcItems[n];
        if(broken31[n]||p[5]==9||y>p[2]+p[6]+12||y+76<p[2])continue;
        int dx=x-p[0],dz=z-p[1];
        if(iabs(dx)>radius+32+iabs(p[3])||iabs(dz)>radius+32+iabs(p[4]))continue;
        if(p[5]==1||p[5]==13||p[5]==11){
            int a=p[3],b=p[4];
            float t=clampf((float)(dx*a+dz*b)/(1+a*a+b*b),-1,1);
            dx-=(int)(a*t);dz-=(int)(b*t);
        }
        int r=radius+(p[5]==1?8:23);
        if(dx*dx+dz*dz>r*r||fabsf(c->spd)<.8f)continue;
        broken31[n]=1;
        wcThrow(c,p[0]/64.f,p[2]/64.f,p[1]/64.f,p[5]==13?8:p[5]);
        c->vx*=.96f;c->vz*=.96f;
        c->nitro=clampf(c->nitro+1.7f,0,100);
        spawnPart(PT_DUST,c->x,c->y+.4f,c->z,0,1,0,.5f);
    }
    /* Use a narrower contact footprint along the side of a car in a portal. */
    float floor;
    int passage=wcPassage(c->x,c->z,&floor);
    if(passage&&radius>60)radius=60;
    /* The overpass is scenery. A jumping car hits its underside instead
       of changing to the road level above the tunnel. */
    if((passage==1&&c->x>193&&c->z>5)||(passage==2&&c->z>41&&c->x<-151)){
        float clearance=passage==1?.98f:1.42f;
        if(c->y>floor+clearance){
            c->y=floor+clearance;if(c->vy>0)c->vy=0;
            y=(int)(c->y*64);
        }
    }
    for(int j=wcWallStart[cell];j<wcWallStart[cell+1];j++){
        const short *w=wcWalls[wcWallIdx[j]];
            if(wcRedundant(w))continue;
        if(w[0]>=-5660 && w[0]<=-5520 && z>=-13155 && z<=-12785 && y>=470)continue;
        if(y+72<w[4]||y+14>w[5])continue;
        if(passage&&c->y<floor+1.6f&&w[4]>(floor+.94f)*64)continue;
        int a=w[2]-w[0],b=w[3]-w[1],dx=x-w[0],dz=z-w[1];
        if(iabs(2*dx-a)>iabs(a)+2*radius||iabs(2*dz-b)>iabs(b)+2*radius)continue;
        float t=clampf((float)(dx*a+dz*b)/(a*a+b*b),0,1);
        float nx=dx-t*a,nz=dz-t*b,d=nx*nx+nz*nz;
        if(d>=radius*radius)continue;
        if(d<.001f){
            nx=-b;nz=a;
            if(nx*c->vx+nz*c->vz>0){nx=-nx;nz=-nz;}
            float scale=.01f/sqrtf(nx*nx+nz*nz);
            nx*=scale;nz*=scale;d=.0001f;
        }
        d=sqrtf(d); nx/=d;nz/=d;
        c->x+=nx*(radius-d)/64;
        c->z+=nz*(radius-d)/64;
        x=(int)(c->x*64);z=(int)(c->z*64);
        float vn=c->vx*nx+c->vz*nz;
        if(vn<0){
            c->vx-=1.12f*vn*nx;c->vz-=1.12f*vn*nz;
            hitSrc=SRC_WALL;
            hitFx(c,fmaxf(0,(-vn-4)*.35f),-nx,-nz);
        }
    }
}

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
static float wcDriveDistance2(int i,float x,float z,float d){
    (void)i;
    if(d<900 && ((x>180 && z>-15 && z<40)||(x<-125 && z>23 && z<59)))return fminf(d,48);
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
    for(int j=wcWallStart[cell];j<wcWallStart[cell+1];j++){
        const short *w=wcWalls[wcWallIdx[j]];
        if(y+72<w[4]||y+14>w[5])continue;
        int a=w[2]-w[0],b=w[3]-w[1],dx=x-w[0],dz=z-w[1];
        if(iabs(2*dx-a)>iabs(a)+2*radius||iabs(2*dz-b)>iabs(b)+2*radius)continue;
        float t=clampf((float)(dx*a+dz*b)/(a*a+b*b),0,1);
        float nx=dx-t*a,nz=dz-t*b,d=nx*nx+nz*nz;
        if(d>=radius*radius||d<.001f)continue;
        d=sqrtf(d); nx/=d;nz/=d;
        c->x+=nx*(radius-d)/64;
        c->z+=nz*(radius-d)/64;
        float vn=c->vx*nx+c->vz*nz;
        if(vn<0){
            c->vx-=1.12f*vn*nx;c->vz-=1.12f*vn*nz;
            hitSrc=SRC_WALL;
            hitFx(c,fmaxf(0,(-vn-4)*.35f),-nx,-nz);
        }
    }
}

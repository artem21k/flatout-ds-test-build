/* Water Canal 1: lightweight Nintendo DS renderer and collisions.
 * Shares original texture slots; no extra VRAM allocation. */
#pragma once
#include "watercanal_art.h"
static unsigned char wcBroken[WC_PROPS];
static int wcTexOn;
static unsigned char wcGateBroken[2];
static unsigned char wcShopBroken[WC_SHOPS]; /* 2 glass panels + 2 interior props */
static float wcInvSeg[WC_N],wcInvLen[WC_N];
static short wcV[WC_N][7][3]; /* world coordinates in 1/32 m */
static float wcPropRadius(int k){return k==5?1.0f:k==7?1.1f:k==4||k==6?.35f:.55f;}
static float wcPropH(int k){return k==4?4.2f:k==6?2.7f:k==5?1.0f:k==3?.28f:k==7?1.2f:.8f;}
static void wcTexture(int active){
    static const int ids[]={TX_ROAD_SAND,TX_ROAD_DIRT,TX_GRASS,TX_WALL,TX_BLOCK,TX_ROCK};
    static const int bytes[]={8192,8192,8192,4096,8192,4096};
    static const unsigned short *const src[]={wcConcreteTex,wcAsphaltTex,wcGrassTex,wcWallTex,wcFenceTex,wcWarehouseTex};
    int i;u32 old;
    if(wcTexOn==active)return;
    for(i=0;i<6;i++)if(texDefs[ids[i]].w*texDefs[ids[i]].h*2!=bytes[i] || !texId[ids[i]] || !glGetTexturePointer(texId[ids[i]]))return;
    for(i=0;i<6;i++) DC_FlushRange(active?src[i]:texDefs[ids[i]].data,bytes[i]);
    old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
    for(i=0;i<6;i++)dmaCopy(active?src[i]:texDefs[ids[i]].data,glGetTexturePointer(texId[ids[i]]),bytes[i]);
    vramRestorePrimaryBanks(old);curTex=-1;wcTexOn=active;
}
static void wcBuild(void){
    int i,k;memset(wcBroken,0,sizeof wcBroken);memset(wcShopBroken,0,sizeof wcShopBroken);memset(wcGateBroken,0,sizeof wcGateBroken);
    for(i=0;i<WC_N;i++){wcInvSeg[i]=1.0f/fmaxf(seg2[i],.01f);wcInvLen[i]=sqrtf(wcInvSeg[i]);}
    for(i=0;i<WC_N;i++)for(k=0;k<7;k++){
        wcV[i][k][0]=(short)lroundf((roadX[i]+nrmX[i]*wcOff[i][k])*32.0f);
        wcV[i][k][1]=(short)lroundf(wcHeight[i][k]*32.0f);
        wcV[i][k][2]=(short)lroundf((roadZ[i]+nrmZ[i]*wcOff[i][k])*32.0f);
    }
}
/* Keep the original progress index: only the off-road/grip distance is adjusted. */
static float wcDriveDistance2(int i,float x,float z,float original){
    if(i>=300&&i<=345){unsigned q;for(q=0;q<WC_SHOPS;q++){
        const WCShop *s=&wcShops[q];float u=(x-s->x)*s->dir;
        if(u>=-1.1f&&u<=s->depth&&fabsf(z-s->z)<=s->half)return 0.0f;
    }}
    if(wcBranch[i]>0.1f){
        float lat=(x-roadX[i])*nrmX[i]+(z-roadZ[i])*nrmZ[i];
        if(lat>=0&&lat<=wcOff[i][4])return 0.0f;
    }
    return original;
}
static float wcSurface(int i,float x,float z){
    int d,k,best=i,j;float t=0,bd=1e20f,lat,ox,oz,nx,nz;
    if(i>=300&&i<=345){unsigned q;for(q=0;q<WC_SHOPS;q++){
        const WCShop *s=&wcShops[q];float u=(x-s->x)*s->dir;
        if(u>=-1.1f&&u<=s->depth&&fabsf(z-s->z)<=s->half)return s->y;
    }}
    /* Nearest projection rather than nearest station, so banks are continuous. */
    for(d=-1;d<=1;d++){
        int a=(i+WC_N+d)%WC_N,b=(a+1)%WC_N;
        float dx=roadX[b]-roadX[a],dz=roadZ[b]-roadZ[a],q=clampf(((x-roadX[a])*dx+(z-roadZ[a])*dz)*wcInvSeg[a],0,1);
        float ex=x-roadX[a]-q*dx,ez=z-roadZ[a]-q*dz,dist=ex*ex+ez*ez;
        if(dist<bd){bd=dist;best=a;t=q;}
    }
    i=best;j=(i+1)%WC_N;ox=roadX[i]+(roadX[j]-roadX[i])*t;oz=roadZ[i]+(roadZ[j]-roadZ[i])*t;
    nx=nrmX[i]+(nrmX[j]-nrmX[i])*t;nz=nrmZ[i]+(nrmZ[j]-nrmZ[i])*t;
    lat=((x-ox)*nx+(z-oz)*nz);
    for(k=0;k<6;k++){
        float a=wcOff[i][k]+(wcOff[j][k]-wcOff[i][k])*t,b=wcOff[i][k+1]+(wcOff[j][k+1]-wcOff[i][k+1])*t;
        if(lat<=b || k==5){
            float u=clampf((lat-a)/(b-a),0,1),h0=wcHeight[i][k]+(wcHeight[j][k]-wcHeight[i][k])*t,h1=wcHeight[i][k+1]+(wcHeight[j][k+1]-wcHeight[i][k+1])*t;
            return h0+(h1-h0)*u;
        }
    }return roadH[i];
}
/* Approximate local slopes from the same cross-section as the contact height.
 * Replaces four nearest-segment height queries per car per simulation step. */
static void wcAttitude(int i,float x,float z,float sn,float cs,float *pitch,float *roll){
    int k;float lat=(x-roadX[i])*nrmX[i]+(z-roadZ[i])*nrmZ[i],lateral=0;
    float longitudinal=(wcHeight[(i+1)%WC_N][3]-wcHeight[i][3])*wcInvLen[i];
    for(k=0;k<6;k++)if(lat<=wcOff[i][k+1]||k==5){
        if(lat>=wcOff[i][0]&&lat<=wcOff[i][6])lateral=(wcHeight[i][k+1]-wcHeight[i][k])/(wcOff[i][k+1]-wcOff[i][k]);break;
    }
    *pitch=longitudinal*(sn*nrmZ[i]+cs*nrmX[i])+lateral*(sn*nrmX[i]-cs*nrmZ[i]);
    *roll=longitudinal*(cs*nrmZ[i]-sn*nrmX[i])+lateral*(cs*nrmX[i]+sn*nrmZ[i]);
}
/* World vertices in 1/32 m. A single x64 matrix for the whole road. */
static void wcVertex(int i,int k,int cx,int cy,int cz,int u,int v){
    (void)cx;(void)cy;(void)cz;
    tv(u,v,wcV[i][k][0]*2,wcV[i][k][1]*2,wcV[i][k][2]*2);
}
static void wcBacking(void){
    int ix=(int)floorf(camXi/40.0f),iz=(int)floorf(camZi/40.0f);
    /* One continuous backing plane instead of nine independently transformed tiles. */
    useTex(TX_GRASS);glPushMatrix();mtxT(inttof32(ix*40+20),floattof32(-2.4f),inttof32(iz*40+20));mtxS(inttof32(60),inttof32(1),inttof32(60));
    glBegin(QUADS_MODE);glColor3b(190,190,190);
    tv(0,0,-4096,0,-4096);tv(12288,0,4096,0,-4096);tv(12288,12288,4096,0,4096);tv(0,12288,-4096,0,4096);
    glEnd();glPopMatrix(1);
}
static void wcDrawStrip(int i,int j,int k,int cx,int cy,int cz,int v0,int v1){
    /* Repeat the real tile roughly every 8 m, independently of strip width. */
    int u0=(int)((wcOff[i][k]+32.0f)*128),u1=(int)((wcOff[i][k+1]+32.0f)*128);
    int u2=(int)((wcOff[j][k+1]+32.0f)*128),u3=(int)((wcOff[j][k]+32.0f)*128);
    int shade=(k==2||k==3)?255:(k==1||k==4)?242:226;
    glColor3b(shade,shade,shade);
    wcVertex(i,k,cx,cy,cz,u0,v0);wcVertex(i,k+1,cx,cy,cz,u1,v0);
    wcVertex(j,k+1,cx,cy,cz,u2,v1);wcVertex(j,k,cx,cy,cz,u3,v1);
}
/* V27: side tunnel is a contiguous set of roof faces, with visible side walls and breakable gate. */
static void wcTunnelDraw(int pass){
    static const int start[2]={85,359},end[2]={97,374};
    int g,i;
    for(g=0;g<2;g++){
        int mid=(start[g]+end[g])/2;
        if(iabs((int)roadX[mid]-camXi)>64||iabs((int)roadZ[mid]-camZi)>64||!inView((int)roadX[mid],(int)roadZ[mid],32))continue;
        for(i=start[g];i<end[g];i+=2){
            int j=i+2; if(j>end[g])j=end[g];
            int x0=(int)((roadX[i]+nrmX[i]*(wcBranch[i]-3.0f))*64),z0=(int)((roadZ[i]+nrmZ[i]*(wcBranch[i]-3.0f))*64);
            int x1=(int)((roadX[i]+nrmX[i]*(wcBranch[i]+3.0f))*64),z1=(int)((roadZ[i]+nrmZ[i]*(wcBranch[i]+3.0f))*64);
            int x2=(int)((roadX[j]+nrmX[j]*(wcBranch[j]+3.0f))*64),z2=(int)((roadZ[j]+nrmZ[j]*(wcBranch[j]+3.0f))*64);
            int x3=(int)((roadX[j]+nrmX[j]*(wcBranch[j]-3.0f))*64),z3=(int)((roadZ[j]+nrmZ[j]*(wcBranch[j]-3.0f))*64);
            int y0=(int)(roadH[i]*64),y1=(int)(roadH[j]*64),a=y0+224,b=y1+224;
            if(wcBranch[i]<4||wcBranch[j]<4)continue;
            if(pass==0){
                glColor3b(145,142,136);tv(0,0,x0,a,z0);tv(1024,0,x1,a,z1);tv(1024,1024,x2,b,z2);tv(0,1024,x3,b,z3);
                glColor3b(126,122,116);tv(0,1024,x1,y0,z1);tv(1024,1024,x2,y1,z2);tv(1024,0,x2,b,z2);tv(0,0,x1,a,z1);
            }else if(i==start[g]&&!wcGateBroken[g]){
                int k;glColor3b(90,96,98);
                /* thin vertical bars rather than an opaque wall */
                for(k=0;k<7;k++){
                    int x=x0+(x1-x0)*k/7,z=z0+(z1-z0)*k/7,xx=x+(x1-x0)/55,zz=z+(z1-z0)/55;
                    tv(0,0,x,y0,z);tv(64,0,xx,y0,zz);tv(64,64,xx,a,zz);tv(0,64,x,a,z);
                }
            }
        }
    }
}
static void wcDrawRoad(void){
    unsigned a;int k,pass,range=perfLevel>=2?44:58;
    unsigned char visible[WC_SPANS];
    wcBacking();
    /* Cull once, then submit four material batches instead of dozens of matrix/bind changes. */
    for(a=0;a<WC_SPANS;a++){
        int i=wcSpanStart[a],j=(i+wcSpanStep[a])%WC_N;
        int x=(wcV[i][3][0]+wcV[j][3][0])/64,z=(wcV[i][3][2]+wcV[j][3][2])/64;
        visible[a]=(iabs(x-camXi)<=range&&iabs(z-camZi)<=range&&inView(x,z,30));
    }
    glPushMatrix();mtxS(inttof32(64),inttof32(64),inttof32(64));
    for(pass=0;pass<4;pass++){
        if(pass==3&&!wcTexOn)continue;
        useTex(pass==0?TX_ROAD_SAND:pass==1?TX_ROAD_DIRT:pass==2?TX_GRASS:TX_BLOCK);
        glBegin(QUADS_MODE);
        for(a=0;a<WC_SPANS;a++)if(visible[a]){
            int i=wcSpanStart[a],step=wcSpanStep[a],j=(i+step)%WC_N;
            int v0=(i*410)%1024,v1=v0+step*410;
            if(pass<3){
                for(k=0;k<6;k++){
                    int mat=wcConcrete[i]?0:((k==2||k==3)?1:(k==1||k==4)?0:2);
                    if(mat==pass)wcDrawStrip(i,j,k,0,0,0,v0,v1);
                }
            }else if(wcConcrete[i]){
                int x=wcV[i][3][0]/32,z=wcV[i][3][2]/32;
                if(iabs(x-camXi)>38||iabs(z-camZi)>38)continue;
                glColor3b(215,215,215);
                for(k=0;k<=6;k+=6){
                    int x0=wcV[i][k][0]*2,y0=wcV[i][k][1]*2,z0=wcV[i][k][2]*2;
                    int x1=wcV[j][k][0]*2,y1=wcV[j][k][1]*2,z1=wcV[j][k][2]*2;
                    tv(v0,1023,x0,y0,z0);tv(v1,1023,x1,y1,z1);
                    tv(v1,0,x1,y1+80,z1);tv(v0,0,x0,y0+80,z0);
                }
            }
        }
        if(pass==0)wcTunnelDraw(0);
        glEnd();
    }
    glPopMatrix(1);
}
/* V25: solid DS-native boxes, with two camera-facing sides plus roof/underside.
 * Each material is submitted in one world-space batch. No object matrices. */
static void wcBoxQuad(int x0,int y0,int z0,int x1,int y1,int z1,int x2,int y2,int z2,int x3,int y3,int z3,int u,int v){
    tv(0,v,x0,y0,z0);tv(u,v,x1,y1,z1);tv(u,0,x2,y2,z2);tv(0,0,x3,y3,z3);
}
static void wcBoxBatch(float x,float y,float z,float w,float h,float d,int r,int g,int b){
    int x0=(int)((x-w)*64),x1=(int)((x+w)*64),z0=(int)((z-d)*64),z1=(int)((z+d)*64),y0=(int)(y*64),y1=(int)((y+h)*64);
    int xx=camXi*64<x*64?x0:x1,zz=camZi*64<z*64?z0:z1;
    int u=(int)clampf(w*256,64,8192),v=(int)clampf(d*256,64,8192),vh=(int)clampf(h*128,64,8192);
    if(x0==x1)x1++;if(y0==y1)y1++;if(z0==z1)z1++;
    glColor3b(r*9/10,g*9/10,b*9/10);
    wcBoxQuad(x0,y0,zz,x1,y0,zz,x1,y1,zz,x0,y1,zz,u,vh);
    glColor3b(r*3/4,g*3/4,b*3/4);
    wcBoxQuad(xx,y0,z0,xx,y0,z1,xx,y1,z1,xx,y1,z0,v,vh);
    glColor3b(r,g,b);
    wcBoxQuad(x0,y1,z0,x1,y1,z0,x1,y1,z1,x0,y1,z1,u,v);
    if(y>2.5f&&h<1.0f){glColor3b(r*3/5,g*3/5,b*3/5);wcBoxQuad(x0,y0,z0,x1,y0,z0,x1,y0,z1,x0,y0,z1,u,v);}
}
/* V26: six shell faces, two independent glass panels and two cheap interior boxes. */
static void wcShopDraw(unsigned i,int tex){
    const WCShop *s=&wcShops[i];int a=(int)(s->x*64),b=(int)((s->x+s->dir*s->depth)*64),l=(int)((s->z-s->half)*64),r=(int)((s->z+s->half)*64);
    int y=(int)(s->y*64),t=y+480,windowTop=y+215,k;
    if(tex==TX_WALL){
        glColor3b(205,205,195);
        wcBoxQuad(b,y,l,b,y,r,b,t,r,b,t,l,2048,1024);
        wcBoxQuad(a,y,l,b,y,l,b,t,l,a,t,l,1024,1024);
        wcBoxQuad(a,y,r,b,y,r,b,t,r,a,t,r,1024,1024);
        wcBoxQuad(a,windowTop,l,a,windowTop,r,a,t,r,a,t,l,1023,511);
        /* concrete pilasters, shop canopy and a continuous upper facade */
        glColor3b(177,173,160);
        for(k=0;k<=2;k++){int z=l+(r-l)*k/2;wcBoxQuad(a-s->dir*4,y,z-7,a-s->dir*4,y,z+7,a-s->dir*4,windowTop,z+7,a-s->dir*4,windowTop,z-7,64,511);}
        wcBoxQuad(a-s->dir*66,windowTop+8,l,a-s->dir*66,windowTop+8,r,a,windowTop+8,r,a,windowTop+8,l,1023,128);
    }else if(tex==TX_ROAD_SAND){
        glColor3b(190,185,173);wcBoxQuad(a,y,l,b,y,l,b,y,r,a,y,r,2048,2048);
        /* Narrow raised sidewalk joins the room to the street edge. */
        wcBoxQuad(a-s->dir*70,y+3,l,a,y+3,l,a,y+3,r,a-s->dir*70,y+3,r,128,2048);
        glColor3b(140,143,142);wcBoxQuad(a,t,l,b,t,l,b,t,r,a,t,r,2048,2048);
        glColor3b(100,104,101);wcBoxQuad(a,t-8,l,b,t-8,l,b,t-8,r,a,t-8,r,2048,2048);
    }else if(tex==TX_WHITE){
        /* Opaque tinted glass, not alpha blending: after breaking it is truly absent. */
        for(k=0;k<2;k++)if(!(wcShopBroken[i]&(1<<k))){
            int z0=l+k*(r-l)/2,z1=l+(k+1)*(r-l)/2;
            glColor3b(103,143,151);wcBoxQuad(a,y+2,z0,a,y+2,z1,a,windowTop,z1,a,windowTop,z0,64,64);
            glColor3b(205,223,219);wcBoxQuad(a+s->dir*-2,y+165,z0+10,a+s->dir*-2,y+165,z1-10,a+s->dir*-2,y+180,z1-10,a+s->dir*-2,y+180,z0+10,64,64);
        }
        for(k=0;k<2;k++)if(!(wcShopBroken[i]&(4<<k)))wcBoxBatch(s->x+s->dir*(s->depth*.64f),s->y,s->z+(k?2.7f:-2.7f),.65f,.8f,.65f,145,116,80);
    }
}
/* Axis-aligned solid collision; glass and interior props have separate one-shot state. */
static void wcShopWall(Car *c,float x,float z,float hw,float hd){
    float dx=c->x-x,dz=c->z-z,px=hw+c->cr-fabsf(dx),pz=hd+c->cr-fabsf(dz),nx=0,nz=0,vn;
    if(px<=0||pz<=0)return;
    if(px<pz){nx=dx<0?-1:1;c->x+=nx*px;}else{nz=dz<0?-1:1;c->z+=nz*pz;}
    vn=c->vx*nx+c->vz*nz;if(vn<0){c->vx-=vn*nx;c->vz-=vn*nz;}
}
static void wcShopCollide(Car *c){
    unsigned i;int k;
    for(i=0;i<WC_SHOPS;i++){
        const WCShop *s=&wcShops[i];float u=(c->x-s->x)*s->dir,dz=c->z-s->z;
        if(u<-4||u>s->depth+4||fabsf(dz)>s->half+4||c->y>s->y+7.5f||c->y+1.4f<s->y)continue;
        for(k=0;k<2;k++){
            float mid=s->z+(k?1:-1)*s->half*.5f;
            if(!(wcShopBroken[i]&(1<<k))&&fabsf(c->z-mid)<s->half*.5f+c->cr&&fabsf(u)<c->cr+1.4f&&fabsf(c->spd)>.8f){
                wcShopBroken[i]|=1<<k;c->vx*=.96f;c->vz*=.96f;c->nitro=clampf(c->nitro+.8f,0,100);
                spawnPart(PT_DUST,s->x,s->y+1.2f,c->z,0,1.0f,0,.35f);
            }
            if(!(wcShopBroken[i]&(4<<k))&&fabsf(u-s->depth*.64f)<c->cr+.65f&&fabsf(dz-(k?2.7f:-2.7f))<c->cr+.65f&&fabsf(c->spd)>.8f){
                wcShopBroken[i]|=4<<k;c->vx*=.95f;c->vz*=.95f;
                spawnPart(PT_DUST,c->x,s->y+.4f,c->z,0,1.0f,0,.45f);
            }
        }
        wcShopWall(c,s->x+s->dir*s->depth,s->z,.18f,s->half);
        wcShopWall(c,s->x+s->dir*s->depth*.5f,s->z-s->half,s->depth*.5f,.18f);
        wcShopWall(c,s->x+s->dir*s->depth*.5f,s->z+s->half,s->depth*.5f,.18f);
    }
}
static int wcBoxMaterial(const WCBox *b){return b->type==4?TX_WALL:b->type==0?((b->hw>6||b->hd>6)?TX_ROCK:TX_WALL):TX_ROAD_SAND;}
static int wcPropMaterial(int k){return k==2?TX_BARREL:k==3?TX_TIRES:TX_WHITE;}
static void wcDrawScene(void){
    unsigned i;int pass,range=perfLevel>=2?48:64;
    unsigned char boxes[WC_BOXES],props[WC_PROPS];
    const int mats[]={TX_ROCK,TX_WALL,TX_ROAD_SAND,TX_BARREL,TX_TIRES,TX_WHITE};
    for(i=0;i<WC_BOXES;i++){
        const WCBox *b=&wcBoxes[i];int m=(int)(b->hw+b->hd)+4;
        int dx=iabs((int)b->x-camXi),dz=iabs((int)b->z-camZi);
        boxes[i]=(dx<=range+m&&dz<=range+m&&inView((int)b->x,(int)b->z,m));
    }
    for(i=0;i<WC_PROPS;i++){
        const WCProp *p=&wcProps[i];int dx=iabs((int)p->x-camXi),dz=iabs((int)p->z-camZi);
        props[i]=(!wcBroken[i]&&dx<=38&&dz<=38&&inView((int)p->x,(int)p->z,3))?((dx<=18&&dz<=18)?2:1):0;
    }
    glPushMatrix();mtxS(inttof32(64),inttof32(64),inttof32(64));
    for(pass=0;pass<6;pass++){
        int tex=mats[pass];useTex(tex);glBegin(QUADS_MODE);
        for(i=0;i<WC_BOXES;i++)if(boxes[i]&&wcBoxMaterial(&wcBoxes[i])==tex){
            const WCBox *b=&wcBoxes[i];int c=b->type==0?225:195;
            wcBoxBatch(b->x,b->y,b->z,b->hw,b->h,b->hd,c,c,c-3);
            if(b->type==4 && b->hw>20 && b->h>5){
                int q;for(q=-2;q<=2;q++)wcBoxBatch(b->x+q*9.0f,b->y,b->z+b->hd+.15f,.28f,b->h,.25f,155,151,146);
                wcBoxBatch(b->x,b->y+b->h,b->z+b->hd+1.2f,b->hw,.45f,1.8f,115,119,120);
            }
        }
        for(i=0;i<WC_PROPS;i++)if(props[i]&&wcPropMaterial(wcProps[i].type)==tex){
            const WCProp *p=&wcProps[i];int k=p->type;float r=wcPropRadius(k),h=wcPropH(k);
            if(k==4||k==6){wcBoxBatch(p->x,p->y,p->z,.12f,h,.12f,115,119,122);if(props[i]==2)wcBoxBatch(p->x,p->y+h-.35f,p->z,k==4?.62f:.95f,.35f,.25f,190,183,145);}
            else if(k==5)wcBoxBatch(p->x,p->y,p->z,r,h,.15f,123,116,94);
            else wcBoxBatch(p->x,p->y,p->z,r,h,r,k==7?88:172,k==7?103:138,k==7?83:95);
        }
        if(tex==TX_WHITE)wcTunnelDraw(1);
        if(tex==TX_WALL||tex==TX_ROAD_SAND||tex==TX_WHITE)for(i=0;i<WC_SHOPS;i++){
            const WCShop *s=&wcShops[i];int dx=iabs((int)s->x-camXi),dz=iabs((int)s->z-camZi);
            if(dx<=36&&dz<=36&&inView((int)s->x,(int)s->z,13))wcShopDraw(i,tex);
        }
        glEnd();
    }
    glPopMatrix(1);
}
static void wcCollide(Car *c){
    unsigned i;
    if(!c->alive)return;
    wcShopCollide(c);
    /* Same outer side as the tunnel wall; longitudinal ends stay open. */
    {int q=c->idx;if((q>=85&&q<97)||(q>=359&&q<374)){
        float lat=(c->x-roadX[q])*nrmX[q]+(c->z-roadZ[q])*nrmZ[q],wall=wcBranch[q]+3.0f;
        float delta=lat-wall;
        if(fabsf(delta)<c->cr&&c->y<roadH[q]+3.5f&&c->y+1.1f>roadH[q]){
            float side=delta>0?1.0f:-1.0f,nx=nrmX[q]*side,nz=nrmZ[q]*side;
            float vn=c->vx*nx+c->vz*nz;
            c->x+=nx*(c->cr-fabsf(delta));c->z+=nz*(c->cr-fabsf(delta));
            if(vn<0){c->vx-=vn*nx;c->vz-=vn*nz;}
        }
    }}
    {int g;static const int gate[2]={85,359};for(g=0;g<2;g++)if(!wcGateBroken[g]){
        int q=gate[g];float x=roadX[q]+nrmX[q]*wcBranch[q],z=roadZ[q]+nrmZ[q]*wcBranch[q];
        if(fabsf(c->x-x)<4.2f&&fabsf(c->z-z)<4.2f&&fabsf(c->spd)>1.0f&&fabsf(c->y-roadH[q])<2.0f){wcGateBroken[g]=1;c->vx*=.96f;c->vz*=.96f;spawnPart(PT_DUST,x,roadH[q]+1,z,0,1,0,.4f);}
    }}
    for(i=0;i<WC_PROPS;i++){
        const WCProp *p=&wcProps[i];float rr,dx,dz;
        if(wcBroken[i]||fabsf(c->x-p->x)>6.0f||fabsf(c->z-p->z)>6.0f)continue;
        rr=wcPropRadius(p->type)+c->cr;
        if(wcBroken[i]||fabsf(c->x-p->x)>rr||fabsf(c->z-p->z)>rr||c->y>p->y+wcPropH(p->type)+.3f||c->y+1.1f<p->y)continue;
        dx=c->x-p->x;dz=c->z-p->z;if(dx*dx+dz*dz>=rr*rr)continue;
        if(fabsf(c->spd)<1.0f)continue;
        wcBroken[i]=1;c->vx*=.94f;c->vz*=.94f;c->nitro=clampf(c->nitro+1.7f,0,100);
        spawnPart(PT_DUST,p->x,p->y+.4f,p->z,c->vx*.12f,1.4f,c->vz*.12f,.7f);
    }
    for(i=0;i<WC_BOXES;i++){
        const WCBox *b=&wcBoxes[i];float dx=c->x-b->x,dz=c->z-b->z,px,pz,nx=0,nz=0,vn;
        px=b->hw+c->cr-fabsf(dx);pz=b->hd+c->cr-fabsf(dz);if(px<=0||pz<=0)continue;
        if(c->y+1.35f<b->y||c->y>b->y+b->h+.2f)continue;
        if(px<pz){nx=dx<0?-1:1;c->x+=nx*px;}else{nz=dz<0?-1:1;c->z+=nz*pz;}
        vn=c->vx*nx+c->vz*nz;if(vn<0){c->vx-=1.15f*vn*nx;c->vz-=1.15f*vn*nz;hitSrc=SRC_WALL;hitFx(c,fmaxf(0,(-vn-4)*.35f),-nx,-nz);}
    }
}

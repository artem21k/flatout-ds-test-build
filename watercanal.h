/* Water Canal 1: lightweight Nintendo DS renderer and collisions.
 * Shares original texture slots; no extra VRAM allocation. */
#pragma once
#include "watercanal_art.h"
static unsigned char wcBroken[WC_PROPS];
static int wcTexOn;
static unsigned char wcNativeBroken[sizeof(wcNativePane)/sizeof(wcNativePane[0])];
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
    int i,k;memset(wcBroken,0,sizeof wcBroken);memset(wcNativeBroken,0,sizeof wcNativeBroken);
    for(i=0;i<WC_N;i++){wcInvSeg[i]=1.0f/fmaxf(seg2[i],.01f);wcInvLen[i]=sqrtf(wcInvSeg[i]);}
    for(i=0;i<WC_N;i++)for(k=0;k<7;k++){
        wcV[i][k][0]=(short)lroundf((roadX[i]+nrmX[i]*wcOff[i][k])*32.0f);
        wcV[i][k][1]=(short)lroundf(wcHeight[i][k]*32.0f);
        wcV[i][k][2]=(short)lroundf((roadZ[i]+nrmZ[i]*wcOff[i][k])*32.0f);
    }
}
/* Source footprint triangles, tested only near the two bypasses and shopping quarter. */
static int wcNativeAt(int i,float x,float z,float *h){
    unsigned n;if(!((i>=75&&i<=110)||(i>=275&&i<=342)||(i>=345&&i<=385)))return 0;
    for(n=0;n<sizeof(wcNativeFloor)/sizeof(wcNativeFloor[0]);n++){
        const WCNativeFloor *f=&wcNativeFloor[n];float ax=f->x[1]-f->x[0],az=f->z[1]-f->z[0],bx=f->x[2]-f->x[0],bz=f->z[2]-f->z[0];
        float dx=x-f->x[0],dz=z-f->z[0],det=ax*bz-az*bx,u,v;
        if(fabsf(dx)>45||fabsf(dz)>45||fabsf(det)<.001f)continue;
        u=(dx*bz-dz*bx)/det;v=(ax*dz-az*dx)/det;
        if(u>=-.001f&&v>=-.001f&&u+v<=1.001f){*h=f->y[0]+u*(f->y[1]-f->y[0])+v*(f->y[2]-f->y[0]);return 1;}
    }return 0;
}
static float wcDriveDistance2(int i,float x,float z,float original){float h;return wcNativeAt(i,x,z,&h)?0:original;}
static float wcSurface(int i,float x,float z){
    int d,k,best=i,j;float t=0,bd=1e20f,lat,ox,oz,nx,nz,h;
    if((x-roadX[i])*(x-roadX[i])+(z-roadZ[i])*(z-roadZ[i])>4&&wcNativeAt(i,x,z,&h))return h;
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
/* Draw explicit low-poly source-based room and bypass surfaces, in existing batches. */
static int wcNativeVisible(float x,float z){return fabsf(x-camXi)<60&&fabsf(z-camZi)<60&&inView((int)x,(int)z,20);}
static void wcNativeWallDraw(const WCNativeWall *w){
    int a=(int)(w->x0*64),b=(int)(w->z0*64),c=(int)(w->x1*64),d=(int)(w->z1*64),y=(int)(w->y*64),t=(int)(w->t*64);
    tv(0,1024,a,y,b);tv(1024,1024,c,y,d);tv(1024,0,c,t,d);tv(0,0,a,t,b);
}
static void wcTunnelDraw(int pass){
    unsigned i;int k;
    if(pass==0){
        for(i=0;i<sizeof(wcNativeFloor)/sizeof(wcNativeFloor[0]);i++){
            const WCNativeFloor *f=&wcNativeFloor[i];if(!wcNativeVisible(f->x[0],f->z[0]))continue;
            glColor3b(180,178,170);for(k=0;k<4;k++){int j=k==3?2:k;tv((int)(f->x[j]*128)&1023,(int)(f->z[j]*128)&1023,(int)(f->x[j]*64),(int)(f->y[j]*64)+2,(int)(f->z[j]*64));}
            glColor3b(133,132,128);for(k=0;k<4;k++){int j=k==3?0:2-k;tv((int)(f->x[j]*128)&1023,(int)(f->z[j]*128)&1023,(int)(f->x[j]*64),(int)(f->t[j]*64),(int)(f->z[j]*64));}
        }
    }else if(pass==1){
        for(i=0;i<sizeof(wcNativeWall)/sizeof(wcNativeWall[0]);i++){
            const WCNativeWall *w=&wcNativeWall[i];if(!wcNativeVisible((w->x0+w->x1)*.5f,(w->z0+w->z1)*.5f))continue;
            glColor3b(w->kind?150:205,w->kind?146:205,w->kind?140:195);wcNativeWallDraw(w);
        }
    }else{
        for(i=0;i<sizeof(wcNativePane)/sizeof(wcNativePane[0]);i++){
            const WCNativeWall *w=&wcNativePane[i];if(wcNativeBroken[i]||!wcNativeVisible((w->x0+w->x1)*.5f,(w->z0+w->z1)*.5f))continue;
            if(w->kind){int k;glColor3b(105,109,109);for(k=0;k<7;k++){WCNativeWall bar=*w;float a=k/7.0f,b=a+.035f;bar.x0=w->x0+(w->x1-w->x0)*a;bar.z0=w->z0+(w->z1-w->z0)*a;bar.x1=w->x0+(w->x1-w->x0)*b;bar.z1=w->z0+(w->z1-w->z0)*b;wcNativeWallDraw(&bar);}}
            else{glColor3b(117,158,165);wcNativeWallDraw(w);}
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
/* Break glass / gates on contact; solid walls use nearest segment, not whole room AABB. */
static void wcNativeHit(Car *c,const WCNativeWall *w,int breakable,unsigned id){
    float dx=w->x1-w->x0,dz=w->z1-w->z0,px,pz,t,d2,r=c->cr+.08f,vn;
    if(c->y+1.35f<w->y||c->y>w->t+.2f||fabsf(c->x-(w->x0+w->x1)*.5f)>30||fabsf(c->z-(w->z0+w->z1)*.5f)>30)return;
    d2=dx*dx+dz*dz;if(d2<.0001f)return;t=clampf(((c->x-w->x0)*dx+(c->z-w->z0)*dz)/d2,0,1);
    px=c->x-w->x0-t*dx;pz=c->z-w->z0-t*dz;d2=px*px+pz*pz;if(d2>=r*r)return;
    if(breakable&&fabsf(c->spd)>.8f){wcNativeBroken[id]=1;c->vx*=.96f;c->vz*=.96f;spawnPart(PT_DUST,c->x,c->y+.8f,c->z,0,1,0,.35f);return;}
    if(d2>.00001f){float d=sqrtf(d2);px/=d;pz/=d;c->x+=px*(r-d);c->z+=pz*(r-d);}
    else{float d=sqrtf(dx*dx+dz*dz);px=-dz/d;pz=dx/d;if(c->vx*px+c->vz*pz>0){px=-px;pz=-pz;}c->x+=px*r;c->z+=pz*r;}
    vn=c->vx*px+c->vz*pz;if(vn<0){c->vx-=vn*px;c->vz-=vn*pz;}
}
static void wcNativeCollide(Car *c){unsigned i;if(!((c->idx>=75&&c->idx<=110)||(c->idx>=275&&c->idx<=385)))return;
    for(i=0;i<sizeof(wcNativePane)/sizeof(wcNativePane[0]);i++)if(!wcNativeBroken[i])wcNativeHit(c,&wcNativePane[i],1,i);
    for(i=0;i<sizeof(wcNativeWall)/sizeof(wcNativeWall[0]);i++)wcNativeHit(c,&wcNativeWall[i],0,0);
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
        if(tex==TX_WALL)wcTunnelDraw(1);
        if(tex==TX_WHITE)wcTunnelDraw(2);
        glEnd();
    }
    glPopMatrix(1);
}
static void wcCollide(Car *c){
    unsigned i;
    if(!c->alive)return;
    wcNativeCollide(c);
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

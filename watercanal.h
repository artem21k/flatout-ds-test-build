/* Water Canal 1: lightweight Nintendo DS renderer and collisions.
 * Shares original texture slots; no extra VRAM allocation. */
#pragma once
#include "watercanal_art.h"
static unsigned char wcBroken[WC_PROPS];
static int wcTexOn;
static int wcV[WC_N][7][3];
static float wcPropRadius(int k){return k==5?1.0f:k==7?1.1f:k==4||k==6?.35f:.55f;}
static float wcPropH(int k){return k==4?4.2f:k==6?2.7f:k==5?1.0f:k==3?.28f:k==7?1.2f:.8f;}
static void wcTexture(int active){
    static const int ids[]={TX_ROAD_SAND,TX_ROAD_DIRT,TX_GRASS,TX_WALL,TX_BLOCK};
    static const int bytes[]={8192,8192,8192,4096,8192};
    static const unsigned short *const src[]={wcConcreteTex,wcAsphaltTex,wcGrassTex,wcWallTex,wcRoofTex};
    int i;u32 old;
    if(wcTexOn==active)return;
    for(i=0;i<5;i++)if(texDefs[ids[i]].w*texDefs[ids[i]].h*2!=bytes[i] || !texId[ids[i]] || !glGetTexturePointer(texId[ids[i]]))return;
    old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
    for(i=0;i<5;i++)dmaCopy(active?src[i]:texDefs[ids[i]].data,glGetTexturePointer(texId[ids[i]]),bytes[i]);
    vramRestorePrimaryBanks(old);curTex=-1;wcTexOn=active;
}
static void wcBuild(void){
    int i,k;memset(wcBroken,0,sizeof wcBroken);
    for(i=0;i<WC_N;i++)for(k=0;k<7;k++){
        wcV[i][k][0]=(floattof32(roadX[i]+nrmX[i]*wcOff[i][k])/8)*8;
        wcV[i][k][1]=(floattof32(wcHeight[i][k])/8)*8;
        wcV[i][k][2]=(floattof32(roadZ[i]+nrmZ[i]*wcOff[i][k])/8)*8;
    }
}
static float wcSurface(int i,float x,float z){
    int d,k,best=i,j;float t=0,bd=1e20f,lat,ox,oz,nx,nz;
    /* Nearest projection rather than nearest station, so banks are continuous. */
    for(d=-2;d<=2;d++){
        int a=(i+WC_N+d)%WC_N,b=(a+1)%WC_N;
        float dx=roadX[b]-roadX[a],dz=roadZ[b]-roadZ[a],q=clampf(((x-roadX[a])*dx+(z-roadZ[a])*dz)/seg2[a],0,1);
        float ex=x-roadX[a]-q*dx,ez=z-roadZ[a]-q*dz,dist=ex*ex+ez*ez;
        if(dist<bd){bd=dist;best=a;t=q;}
    }
    i=best;j=(i+1)%WC_N;ox=roadX[i]+(roadX[j]-roadX[i])*t;oz=roadZ[i]+(roadZ[j]-roadZ[i])*t;
    nx=nrmX[i]+(nrmX[j]-nrmX[i])*t;nz=nrmZ[i]+(nrmZ[j]-nrmZ[i])*t;
    lat=((x-ox)*nx+(z-oz)*nz)/fmaxf(nx*nx+nz*nz,.5f);
    for(k=0;k<6;k++){
        float a=wcOff[i][k]+(wcOff[j][k]-wcOff[i][k])*t,b=wcOff[i][k+1]+(wcOff[j][k+1]-wcOff[i][k+1])*t;
        if(lat<=b || k==5){
            float u=clampf((lat-a)/(b-a),0,1),h0=wcHeight[i][k]+(wcHeight[j][k]-wcHeight[i][k])*t,h1=wcHeight[i][k+1]+(wcHeight[j][k+1]-wcHeight[i][k+1])*t;
            return h0+(h1-h0)*u;
        }
    }return roadH[i];
}
static void wcVertex(int i,int k,int cx,int cy,int cz,int u,int v){
    tv(u,v,(wcV[i][k][0]-cx)/8,(wcV[i][k][1]-cy)/8,(wcV[i][k][2]-cz)/8);
}
static void wcDrawRoad(void){
    int i,k,pass,range=perfLevel>=2?48:72;
    for(pass=0;pass<3;pass++){
        useTex(pass==0?TX_ROAD_SAND:pass==1?TX_ROAD_DIRT:TX_GRASS);
        for(i=0;i<WC_N;i++){
            int j=(i+1)%WC_N,cx=segTx[i]/8*8,cy=segTy[i]/8*8,cz=segTz[i]/8*8;
            int v0=(i*256)%1024,v1=v0+256;
            if((wcConcrete[i] && pass!=0)||(!wcConcrete[i] && pass==0))continue;
            if(iabs(segCx[i]-camXi)>range || iabs(segCz[i]-camZi)>range || !inView(segCx[i],segCz[i],28))continue;
            glPushMatrix();mtxT(cx,cy,cz);mtxS(inttof32(8),inttof32(8),inttof32(8));glBegin(QUADS_MODE);
            for(k=0;k<6;k++){
                int road=(k==2||k==3),mat=road?(wcConcrete[i]?0:1):(wcConcrete[i]?0:(k==0||k==5?2:1));
                int u0=k*512,u1=u0+512;
                if(mat!=pass)continue;
                if(road)glColor3b(255,255,255);else glColor3b(225,225,225);
                wcVertex(i,k,cx,cy,cz,u0,v0);wcVertex(i,k+1,cx,cy,cz,u1,v0);
                wcVertex(j,k+1,cx,cy,cz,u1,v1);wcVertex(j,k,cx,cy,cz,u0,v1);
            }glEnd();glPopMatrix(1);
        }
    }
}
static void wcBox(float x,float y,float z,float w,float h,float d,int tex,int r,int g,int b){
    glPushMatrix();mtxT(floattof32(x),floattof32(y+h*.5f),floattof32(z));mtxS(floattof32(w),floattof32(h*.5f),floattof32(d));
    useTex(tex);unitBoxTex(r,g,b,UV(texDefs[tex].w),UV(texDefs[tex].h),UV(texDefs[tex].w));
    /* underside for overhead bridge decks */
    if(y>2.5f && h<1.0f){glBegin(QUADS_MODE);glColor3b(r*3/5,g*3/5,b*3/5);tv(0,0,-4096,-4096,-4096);tv(1024,0,4096,-4096,-4096);tv(1024,1024,4096,-4096,4096);tv(0,1024,-4096,-4096,4096);glEnd();}
    glPopMatrix(1);
}
static void wcDrawScene(void){
    unsigned i;
    for(i=0;i<WC_BOXES;i++){
        const WCBox *b=&wcBoxes[i];int m=(int)fmaxf(b->hw,b->hd)+3;
        if(iabs((int)b->x-camXi)>70+m || iabs((int)b->z-camZi)>70+m || !inView((int)b->x,(int)b->z,m))continue;
        if(b->type==0){
            wcBox(b->x,b->y,b->z,b->hw,b->h,b->hd,TX_WALL,220,220,218);
            wcBox(b->x,b->y+b->h,b->z,b->hw+.07f,.12f,b->hd+.07f,TX_BLOCK,210,210,210);
        }else wcBox(b->x,b->y,b->z,b->hw,b->h,b->hd,TX_ROAD_SAND,177,174,165);
    }
    for(i=0;i<WC_PROPS;i++){
        const WCProp *p=&wcProps[i];int k=p->type;float r=wcPropRadius(k),h=wcPropH(k);
        if(iabs((int)p->x-camXi)>50 || iabs((int)p->z-camZi)>50 || !inView((int)p->x,(int)p->z,3))continue;
        if(wcBroken[i]){if(k==4||k==5||k==6)wcBox(p->x,p->y,p->z,r+.45f,.12f,r*.4f,TX_WHITE,87,84,78);continue;}
        if(k==4||k==6){
            wcBox(p->x,p->y,p->z,.12f,h,.12f,TX_WHITE,115,119,122);
            wcBox(p->x,p->y+h-.35f,p->z,k==4?.62f:.95f,.35f,.25f,TX_WHITE,190,183,145);
        }else if(k==5){wcBox(p->x,p->y,p->z,r,h,.15f,TX_WHITE,123,116,94);}
        else wcBox(p->x,p->y,p->z,r,h,r,k==2?TX_BARREL:k==3?TX_TIRES:TX_WHITE,k==7?88:172,k==7?103:138,k==7?83:95);
    }
}
static void wcCollide(Car *c){
    unsigned i;
    if(!c->alive)return;
    for(i=0;i<WC_PROPS;i++){
        const WCProp *p=&wcProps[i];float rr=wcPropRadius(p->type)+c->cr,dx,dz;
        if(wcBroken[i]||fabsf(c->x-p->x)>rr||fabsf(c->z-p->z)>rr||c->y>p->y+wcPropH(p->type)+.3f||c->y+1.1f<p->y)continue;
        dx=c->x-p->x;dz=c->z-p->z;if(dx*dx+dz*dz>=rr*rr)continue;
        if(fabsf(c->spd)<1.0f)continue;
        wcBroken[i]=1;c->vx*=.94f;c->vz*=.94f;c->nitro=clampf(c->nitro+1.7f,0,100);
        spawnPart(PT_DUST,p->x,p->y+.4f,p->z,c->vx*.12f,1.4f,c->vz*.12f,.7f);
    }
    for(i=0;i<WC_BOXES;i++){
        const WCBox *b=&wcBoxes[i];float dx=c->x-b->x,dz=c->z-b->z,px,pz,nx=0,nz=0,vn;
        if(c->y+1.35f<b->y||c->y>b->y+b->h+.2f)continue;
        px=b->hw+c->cr-fabsf(dx);pz=b->hd+c->cr-fabsf(dz);if(px<=0||pz<=0)continue;
        if(px<pz){nx=dx<0?-1:1;c->x+=nx*px;}else{nz=dz<0?-1:1;c->z+=nz*pz;}
        vn=c->vx*nx+c->vz*nz;if(vn<0){c->vx-=1.15f*vn*nx;c->vz-=1.15f*vn*nz;hitSrc=SRC_WALL;hitFx(c,fmaxf(0,(-vn-4)*.35f),-nx,-nz);}
    }
}

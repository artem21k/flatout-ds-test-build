/* V16: recessed opaque bays and aspect-correct engine blocks.
 * Uses the V6 64x64 RGB16 atlas; bottom unused row contains a solid swatch.
 * All geometry uses the original body coordinate system and damage LOD. */
#ifndef FLATOUT_CARINTERIOR_H
#define FLATOUT_CARINTERIOR_H
#define V16_ENGINE_LAYOUT 1
static inline int innerU(int tile,int f){ return ((tile&3)*ENGINE_TILE_W<<4)+8+((f*((ENGINE_TILE_W-1)<<4))>>12); }
static inline int innerV(int tile,int f){ return ((tile>>2)*ENGINE_TILE_H<<4)+8+((f*((ENGINE_TILE_H-1)<<4))>>12); }
/* Indexes are stable in cars.h: Banger 10, Chili Pepper 14. */
/* Reuse existing tiles for new cars; keep atlas within its 64x64 allocation. */
static inline int innerTile(int m){ static const unsigned char t[NCARDEF]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,15,1,2,12,20,2}; return t[m]; }
static inline int innerRear(int model){ return model==10 || model==14; }
static inline void innerSolid(const int *a,const int *b,const int *cc,const int *dd,int C,int S)
{
    VX(a,8,968); VX(b,8,968); VX(cc,8,968); VX(dd,8,968);
}
static void innerBox(int x0,int x1,int y0,int y1,int z0,int z1,int tile,int r,int g,int b,int C,int S,int lod)
{
    static const unsigned char faces[5][4]={{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
    static const unsigned char shade[5]={100,75,67,82,64};
    int p[8][3],i,f;
    if(x1<=x0 || y1<=y0 || z1<=z0) return;
    for(i=0;i<8;i++){ p[i][0]=(i&1)?x1:x0; p[i][1]=(i&4)?y1:y0; p[i][2]=(i&2)?z1:z0; }
    for(f=0;f<(lod>=2?1:5);f++){
        const unsigned char *a=faces[f]; int sh=shade[f];
        glColor3b(r*sh/100,g*sh/100,b*sh/100);
        if(f==0 && tile>=0){
            int u=innerU(tile,0),U=innerU(tile,4096),v=innerV(tile,0),V=innerV(tile,4096);
            VX(p[a[0]],u,v); VX(p[a[1]],U,v); VX(p[a[2]],U,V); VX(p[a[3]],u,V);
        } else innerSolid(p[a[0]],p[a[1]],p[a[2]],p[a[3]],C,S);
    }
}
/* Fit an axis-aligned block inside a bay. Bound the entire longitudinal
 * interval, including omitted LOD stations and interpolated end sections. */
typedef struct { int w,lo,hi; } InnerFit;
static void innerFitPoint(InnerFit *f,int (*P)[NRING][2][3],int a,int b,int z)
{
    int za=P[a][0][1][2],zb=P[b][0][1][2],den=za-zb,t=den?(za-z)*4096/den:0;
    int r,lo,hi;
    for(r=0;r<=3;r++){
        int w=P[a][r][1][0]+(P[b][r][1][0]-P[a][r][1][0])*t/4096;
        if(w<f->w) f->w=w;
    }
    lo=P[a][0][1][1]+(P[b][0][1][1]-P[a][0][1][1])*t/4096;
    hi=P[a][3][1][1]+(P[b][3][1][1]-P[a][3][1][1])*t/4096;
    if(lo>f->lo) f->lo=lo;
    if(hi<f->hi) f->hi=hi;
}
static InnerFit innerFit(const Car *c,const CarDef *d,int (*P)[NRING][2][3],int a,int b,int z0,int z1,int need)
{
    InnerFit f={32767,-32767,32767}; int pass,i,prev;
    for(pass=0;pass<2;pass++){
        prev=a;
        for(i=a+1;i<=b;i++){
            int za,zb,lo,hi;
            if(pass && i!=b && !carDamageStation(c,d,i,need)) continue;
            za=P[prev][0][1][2]; zb=P[i][0][1][2];
            lo=z0>zb?z0:zb; hi=z1<za?z1:za;
            if(lo<=hi){innerFitPoint(&f,P,prev,i,lo);innerFitPoint(&f,P,prev,i,hi);}
            prev=i;
        }
    }
    f.w-=90; f.lo+=40; f.hi-=60;
    return f;
}
/* Keep longitudinal range narrow enough that height changes across a
 * sharply sloped bonnet do not force the entire engine into a paper sheet. */
static void innerEquipment(const Car *c,const CarDef *d,int (*P)[NRING][2][3],int a,int b,int kind,int C,int S,int f100,int lod,int need)
{
    int z0,z1,mid,half,span,w,h,y,k; InnerFit fit;
    if(a<0 || b<=a || b>=d->nst) return;
    for(k=a;k<b;k++) if(d->st[k].fl&4) return;
    z0=d->st[b].b; z1=d->st[a].b; span=z1-z0;
    if(span<180) return;
    mid=kind==1?z1-span/5:z0+span*35/100;
    half=kind==1?span/14:span/4;
    if(half<40) half=40;
    /* Try a few narrower fits when arches or slope restrict the bay. */
    for(k=0;k<9;k++){
        fit=innerFit(c,d,P,a,b,mid-half,mid+half,need);
        if(fit.w>=160 && fit.hi-fit.lo>=120) break;
        half=half*3/4;
    }
    if(k==9 || half<35) return;
    y=fit.lo; h=fit.hi-fit.lo;
    if(kind==0){ /* Front engine: 16:10 artwork, NOT the whole bonnet. */
        w=half*8/5; if(w>fit.w*4/5) w=fit.w*4/5;
        half=w*5/8; if(half<35) return; w=half*8/5;
        innerBox(-w,w,y,y+h*3/4,mid-half,mid+half,innerTile(c->model),f100*255/100,f100*255/100,f100*255/100,C,S,lod);
    } else if(kind==1){ /* Radiator only, front of rear-engine car. */
        w=fit.w*4/5;
        innerBox(-w,w,y,y+h*3/4,mid-half,mid+half,-1,100,110,116,C,S,lod);
        /* Dark grille face on the cabin side; offset from the box face. */
        if(lod<2 && half>45){
            int p[4][3]={{-w*4/5,y+h/5,mid-half-8},{w*4/5,y+h/5,mid-half-8},{w*4/5,y+h*3/5,mid-half-8},{-w*4/5,y+h*3/5,mid-half-8}};
            glColor3b(48,52,55); innerSolid(p[0],p[1],p[2],p[3],C,S);
        }
    } else { /* Rear engine: two simple blocks and a compact battery. */
        w=fit.w*55/100;
        innerBox(-w,w,y,y+h/2,mid-half,mid+half,-1,100,105,110,C,S,lod);
        innerBox(-w*3/4,w*3/4,y+h/2,y+h*85/100,mid-half*3/4,mid+half*3/4,-1,152,155,159,C,S,lod);
        if(lod<2 && fit.w-w>140){
            int bx=w+55,ex=fit.w*95/100;
            innerBox(bx,ex,y,y+h*45/100,mid-half*2/3,mid+half*2/3,-1,49,55,60,C,S,lod);
        }
    }
}
static void drawCarInterior(const Car *c,const CarDef *d,int (*P)[NRING][2][3],int C,int S,int f100,int lod)
{
    static const unsigned char needTable[3]={0,2,3};
    int need=needTable[(lod>2)?2:lod],prev=-1,i,sd,rear=innerRear(c->model);
    int mask=c->gone&(DP_HOOD|DP_TRUNK|DP_DOORL|DP_DOORR);
    if(!mask) return;
    for(i=0;i<d->nst;i++){
        int hood,trunk,door,bed,visibleDoor;
        if(!carDamageStation(c,d,i,need)) continue;
        if(prev<0){prev=i;continue;}
        hood=(prev>=d->hoodA && prev<d->hoodB);
        trunk=(prev>=d->trunkA && prev<d->trunkB);
        door=(prev>=d->doorA && prev<d->doorB);
        bed=(d->st[prev].fl&4)!=0;
        if(hoodOnly && !hood){prev=i;continue;}
        hood=hood && (mask&DP_HOOD) && !bed;
        trunk=trunk && (mask&DP_TRUNK) && !bed && !hoodOnly;
        visibleDoor=door && !hoodOnly && (mask&(DP_DOORL|DP_DOORR));
        if(hood||trunk||visibleDoor){
            /* Bottom of the compartment follows the sill, not the bonnet. */
            glColor3b(45,47,51);
            innerSolid(P[prev][0][0],P[prev][0][1],P[i][0][1],P[i][0][0],C,S);
        }
        if(visibleDoor){
            glColor3b(59,60,63);
            for(sd=0;sd<2;sd++) if(mask&(sd?DP_DOORR:DP_DOORL))
                innerSolid(P[prev][3][sd],P[i][3][sd],P[i][0][sd],P[prev][0][sd],C,S);
        }
        prev=i;
    }
    glColor3b(58,59,63);
    if((mask&DP_HOOD) && d->hoodB>d->hoodA){
        i=d->hoodB; innerSolid(P[i][3][0],P[i][3][1],P[i][0][1],P[i][0][0],C,S);
        innerEquipment(c,d,P,d->hoodA,d->hoodB,rear?1:0,C,S,f100,lod,need);
    }
    if(!hoodOnly && (mask&DP_TRUNK) && d->trunkB>d->trunkA){
        glColor3b(58,59,63);
        i=d->trunkA; innerSolid(P[i][3][0],P[i][3][1],P[i][0][1],P[i][0][0],C,S);
        if(rear) innerEquipment(c,d,P,d->trunkA,d->trunkB,2,C,S,f100,lod,need);
    }
}
#endif

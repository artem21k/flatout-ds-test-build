/* V37: fitted mechanical assemblies for every exposed engine bay.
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
/* V37 mechanical assemblies. Colour, banks, rib count and induction layout per body.
   All dimensions are relative to the fitted space between the inner wings. */
static void innerEquipment(const Car *c,const CarDef *d,int (*P)[NRING][2][3],int a,int b,int kind,int C,int S,int f100,int lod,int need)
{
    static const unsigned char style[NCARDEF][5]={
        {2,3,141,154,157},{2,4,192,67,40},{2,4,95,118,164},{0,4,175,186,193},
        {2,4,195,41,28},{2,4,204,130,52},{1,6,99,150,113},{2,6,107,121,141},
        {2,4,225,153,39},{1,6,64,125,188},{0,3,163,115,79},{2,4,141,64,38},
        {2,4,48,94,161},{0,4,134,151,158},{0,4,194,51,41},{0,4,206,50,34},
        {0,4,62,107,184},{1,4,187,53,48},{2,3,188,133,45},{2,5,149,31,35},
        {0,4,73,92,119},{1,6,204,167,102},{2,4,140,162,182},{2,4,208,71,31},
        {1,6,145,154,175},{1,4,65,116,115}};
    if(a<0||b<=a||b>=d->nst)return;
    const unsigned char *st=style[c->model];
    int z0=d->st[b].b,z1=d->st[a].b,span=z1-z0;
    int mid=z0+span*(kind==1?72:46)/100,D=span*(kind==1?15:39)/100;
    InnerFit fit;
    for(int k=0;;k++){
        fit=innerFit(c,d,P,a,b,mid-D,mid+D,need);
        if(fit.w>180&&fit.hi-fit.lo>100)break;
        if(k==7||D<60)return;
        D=D*4/5;
    }
    int W=fit.w*94/100,Y=fit.lo,H=fit.hi-Y;
    int r=st[2]*f100/100,g=st[3]*f100/100,bl=st[4]*f100/100;
    /* Normalised box corners. Solid swatch keeps shading independent of paint. */
#define BAY(L,R,B,T,F,A,U,V,Z,Q) innerBox(W*(L)/100,W*(R)/100,Y+H*(B)/100,Y+H*(T)/100,mid+D*(F)/100,mid+D*(A)/100,-1,U,V,Z,C,S,Q)
    BAY(-100,100,0,23,-100,100,37,41,45,lod);
    if(kind==1){
        BAY(-91,91,23,75,-82,86,108,118,126,lod);
        if(lod==0)for(int j=-65;j<=65;j+=26)BAY(j,j+9,75,84,-78,78,51,56,60,2);
        return;
    }
    BAY(-68,68,23,65,-76,73,89,95,101,lod);
    if(st[0]==2){
        BAY(-67,-22,65,90,-72,68,r,g,bl,lod);
        BAY(22,67,65,90,-72,68,r,g,bl,lod);
        BAY(-18,18,65,100,-58,55,187,192,193,lod);
    }else if(st[0]){
        BAY(-33,24,65,96,-74,70,r,g,bl,lod);
        BAY(26,59,65,83,-59,64,185,190,193,lod);
    }else{
        BAY(-65,65,65,94,-52,14,r,g,bl,lod);
        BAY(-59,61,65,80,19,56,168,178,185,lod);
    }
    if(lod<2){
        BAY(-94,94,23,73,78,97,85,93,97,0);
        BAY(-94,94,73,81,80,93,186,193,202,2);
        BAY(71,96,23,72,-81,-12,48,51,58,0);
        BAY(74,91,72,79,-74,-57,231,60,24,2);
        BAY(-96,-72,23,64,-64,29,152,162,157,0);
        BAY(-92,-77,64,71,-50,-29,222,166,42,2);
        for(int j=0;j<st[1];j++){
            int t=-60+(120*j)/st[1];
            if(!st[0]){BAY(t,t+7,94,98,-43,7,226,221,209,2);}
            else if(st[0]==1){BAY(-29,20,96,100,t,t+8,224,225,225,2);}
            else {BAY(-62,-27,90,95,t,t+8,200,202,207,2);BAY(27,62,90,95,t,t+8,200,202,207,2);}
        }
    }
#undef BAY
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

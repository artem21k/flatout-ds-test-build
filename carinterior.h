/* FlatOut DS V6: cheap, opaque inserts for detachable body panels.
 * Included by main.c after VX, carDamageStation and the body renderer.
 * All coordinates come from the SAME deformed stations and LOD as bodyQuads.
 * No mesh, physics, per-car texture upload, or extra VRAM texture slot.
 */
#ifndef FLATOUT_CARINTERIOR_H
#define FLATOUT_CARINTERIOR_H

/* GL_RGB16: each 16x10 tile occupies a quarter of a row of the atlas.
 * Texel-centre UVs prevent sampling an adjacent engine. */
static inline int innerU(int tile,int f){ return ((tile&3)*ENGINE_TILE_W<<4)+8+((f*((ENGINE_TILE_W-1)<<4))>>12); }
static inline int innerV(int tile,int f){ return ((tile>>2)*ENGINE_TILE_H<<4)+8+((f*((ENGINE_TILE_H-1)<<4))>>12); }
static inline int innerAlong(const CarDef *d,int i,int a,int b)
{
    int den=d->st[a].b-d->st[b].b;
    int f=den>0?((d->st[a].b-d->st[i].b)*4096)/den:0;
    return f<0?0:(f>4096?4096:f);
}
static inline void innerQuad(const int *a,const int *b,const int *cc,const int *dd,
                             int tile,int v0,int v1,int C,int S)
{
    int u0=innerU(tile,0),u1=innerU(tile,4096),t0=innerV(tile,v0),t1=innerV(tile,v1);
    VX(a,u0,t0); VX(b,u1,t0); VX(cc,u1,t1); VX(dd,u0,t1);
}

static void drawCarInterior(const Car *c,const CarDef *d,int (*P)[NRING][2][3],
                            int C,int S,int f100,int lod)
{
    static const unsigned char needTable[3]={0,2,3};
    int need=needTable[(lod>2)?2:lod], prev=-1,i,sd;
    int mask=c->gone&(DP_HOOD|DP_TRUNK|DP_DOORL|DP_DOORR);
    if(!mask) return;
    for(i=0;i<d->nst;i++){
        int hood,trunk,door,bed,tile,va,vb,visibleDoor;
        if(!carDamageStation(c,d,i,need)) continue;
        if(prev<0){ prev=i; continue; }
        hood=(prev>=d->hoodA && prev<d->hoodB);
        trunk=(prev>=d->trunkA && prev<d->trunkB);
        door=(prev>=d->doorA && prev<d->doorB);
        bed=(d->st[prev].fl&4)!=0;
        if(hoodOnly && !hood){ prev=i; continue; }
        hood=hood && (mask&DP_HOOD) && !bed;
        trunk=trunk && (mask&DP_TRUNK) && !bed && !hoodOnly;
        visibleDoor=door && !hoodOnly && (mask&(DP_DOORL|DP_DOORR));
        if(hood || trunk){
            /* One opaque cross-body deck replaces up to four missing roof quads.
             * Shoulder vertices meet the surviving outer body without a slit.
             * Their slope and width follow the actual hood/boot contour. */
            tile=hood?c->model:21;
            va=innerAlong(d,prev,hood?d->hoodA:d->trunkA,hood?d->hoodB:d->trunkB);
            vb=innerAlong(d,i,hood?d->hoodA:d->trunkA,hood?d->hoodB:d->trunkB);
            if(hood){ int light=175+f100*80/100; glColor3b(light,light,light); }
            else glColor3b(230,230,230);
            innerQuad(P[prev][3][0],P[prev][3][1],P[i][3][1],P[i][3][0],tile,va,vb,C,S);
        }
        if(visibleDoor){
            /* One dark backing panel per missing side; the original curved
             * outer flank is omitted, so the straight panel is recessed. */
            glColor3b(225,225,225);
            va=innerAlong(d,prev,d->doorA,d->doorB);
            vb=innerAlong(d,i,d->doorA,d->doorB);
            for(sd=0;sd<2;sd++) if(mask&(sd?DP_DOORR:DP_DOORL)){
                int u0=innerU(22,va),u1=innerU(22,vb),t0=innerV(22,0),t1=innerV(22,4096);
                VX(P[prev][3][sd],u0,t0); VX(P[i][3][sd],u1,t0);
                VX(P[i][0][sd],u1,t1); VX(P[prev][0][sd],u0,t1);
            }
        }
        /* Opaque undertray in damaged sections, including the cabin floor.
         * Far LOD can omit the redundant floor because backing panels already
         * cover the visible openings. No additional intact-car polygons. */
        if((hood||trunk||visibleDoor) && lod<2 && !hoodOnly){
            glColor3b(200,200,200);
            innerQuad(P[prev][0][0],P[prev][0][1],P[i][0][1],P[i][0][0],23,0,4096,C,S);
        }
        prev=i;
    }
    /* Solid partitions under the cabin-facing edges of detached panels.
     * These keep adjacent exposed areas from looking straight through. */
    glColor3b(205,205,205);
    if((mask&DP_HOOD) && d->hoodB>d->hoodA){
        i=d->hoodB;
        innerQuad(P[i][3][0],P[i][3][1],P[i][0][1],P[i][0][0],23,0,4096,C,S);
    }
    if(!hoodOnly && (mask&DP_TRUNK) && d->trunkB>d->trunkA){
        i=d->trunkA;
        innerQuad(P[i][3][0],P[i][3][1],P[i][0][1],P[i][0][0],23,0,4096,C,S);
    }
}
#endif

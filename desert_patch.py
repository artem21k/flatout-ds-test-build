#!/usr/bin/env python3
"""V8 Desert Town source patch. Used by the V7-compatible installer.
Exact anchors and an idempotent marker prevent accidentally patching unrelated code.
"""
import re

def apply_desert(m):
    if '/* DT_V8_PATCH */' in m:
        if not all(x in m for x in ('DT_TRACK_DEF','dtBuild();','dtDrawScene();','dtCollide(&cars[i]);','#include "deserttown.h"')):
            raise RuntimeError('V8 marker present but Desert Town patch incomplete')
        return m
    def once(old,new,label):
        nonlocal m
        n=m.count(old)
        if n!=1:raise RuntimeError(f'Desert Town {label}: expected 1 anchor, got {n}')
        m=m.replace(old,new,1)
    once('static const TrackDef trackDefs[3] = {','#include "desertdata.h"\n/* DT_V8_PATCH */\nstatic const TrackDef trackDefs[3] = {','track data include')
    # Replace Canyon only. Forest and Harvest control points remain byte-identical.
    old='''    { 18, {{0,-110},{70,-110},{125,-85},{130,-30},{100,10},{60,25},{40,60},{70,100},
           {40,135},{-20,125},{-60,95},{-45,55},{-85,30},{-125,50},{-135,0},{-110,-50},
           {-60,-70},{-40,-105}} },'''
    once(old,'    DT_TRACK_DEF,','old canyon control points')
    once('"STADIUM", "JUNKYARD", "FOREST", "CANYON", "HARVEST"','"STADIUM", "JUNKYARD", "FOREST", "DESERT TOWN", "HARVEST"','track title')
    once('static int  treeCull=85;', '''static void dtBuild(void);
static void dtCollide(Car *c);
static void dtDrawRoad(void);
static void dtDrawScene(void);
static void dtDrawSky(float cx,float cz);
static void dtRoadTexture(int active);
static float dtGroundNear(float x,float z);
static int  treeCull=85;''','map prototypes')
    once('trackHilly=(which==0||which==2);','trackHilly=(which==0||which==1||which==2);','height activation')
    once('if(which==0||which==2){','if(trackHilly){','even spline samples')
    once('    if(trackHilly){           /* bumps everywhere,','    if(which==1){\n        for(i=0;i<npts;i++) roadH[i]=dtHeight((float)i/(float)npts)+dtRamp((float)i/(float)npts);\n    } else if(trackHilly){           /* bumps everywhere,','desert elevation')
    once('    nobs=0;\n    if(IS_FM(mapId))','    nobs=0;\n    if(mapId==3){dtBuild();return;}\n    if(IS_FM(mapId))','desert build')
    once('c->ar=c->ap=c->wr=c->wp=0.0f; c->air=0; c->airArm=0; c->tumb=0; c->flipT=0; c->gyInit=0;', 'c->ar=c->ap=c->wr=c->wp=0.0f; c->air=0; c->airArm=0; c->tumb=0; c->flipT=0; c->gyInit=0;\n    if(mapId==3){c->y=roadH[i];c->gy=c->y;c->gyPrev=c->y;c->vy=c->vyL=0.0f;}','spawn at actual road height')
    once('    camH=cars[playerIdx].h;\n    skinSync();','    camH=cars[playerIdx].h;\n    if(mapId==3)camGY=cars[playerIdx].y;\n    dtRoadTexture(mapId==3);\n    skinSync();','camera and texture switch')
    once('        if(IS_FM(mapId)) fmCollide(&cars[i]);','        if(IS_FM(mapId)) fmCollide(&cars[i]);\n        if(mapId==3) dtCollide(&cars[i]);','map collision')
    # Ground height for debris and launch altitude for detached parts on the new track.
    once('rest=(float)(q->kind==1?q->hb:q->hy)*K+0.02f;','rest=(float)(q->kind==1?q->hb:q->hy)*K+0.02f;\n        if(mapId==3)rest+=dtGroundNear(q->x,q->z);','debris ground')
    once('spawnDebris(0,px,(float)y*K+c->sy+0.2f,','spawnDebris(0,px,(float)y*K+c->sy+0.2f+(mapId==3?c->y:0.0f),','detached body height')
    once('spawnDebris(1,px,(float)A->rad*K,','spawnDebris(1,px,(float)A->rad*K+(mapId==3?c->y:0.0f),','detached wheel height')
    once('static void drawSky(float cx,float cz)\n{\n    int k;','static void drawSky(float cx,float cz)\n{\n    int k;\n    if(mapId==3){dtDrawSky(cx,cz);return;}','desert sky')
    once('static void drawRoad(void)\n{\n    int i;','static void drawRoad(void)\n{\n    int i;\n    if(mapId==3){dtDrawRoad();return;}','desert road and shoulders')
    once('mtxT(floattof32(roadX[0]),0,floattof32(roadZ[0]));','mtxT(floattof32(roadX[0]),floattof32(mapId==3?roadH[0]:0.0f),floattof32(roadZ[0]));','start gantry height')
    once('inttof32(3),floattof32(roadZ[0]+nrmZ[0]*6.6f*(float)s)', 'floattof32(3.0f+(mapId==3?roadH[0]:0.0f)),floattof32(roadZ[0]+nrmZ[0]*6.6f*(float)s)','start posts height')
    once('static void oakDraw(int tx,int ty,int tz,int sc,int var,int salt)','#include "deserttown.h"\n\nstatic void oakDraw(int tx,int ty,int tz,int sc,int var,int salt)','scene implementation include')
    once('''            if(IS_FM(mapId)) fmDraw();
            if(mapId==4) drawOakObs();
            else drawBillboards(OB_TREE,mapId==3?TX_CACTUS:TX_PINE,mapId==3?K16(1.125f):K16(1.75f),mapId==3?K16(4.5f):K16(7.0f));
            if(mapId==3) drawBillboards(OB_ROCK,TX_ROCK,K16(1.6f),K16(1.6f));''','''            if(mapId==3)dtDrawScene();
            else {
                if(IS_FM(mapId)) fmDraw();
                if(mapId==4) drawOakObs();
                else drawBillboards(OB_TREE,TX_PINE,K16(1.75f),K16(7.0f));
            }''','scene render')
    once('        else if(race) hTrackThumb(m,x+4,y+4,104,52,C15(200,178,140));','''        else if(race && m==1){
            hCarPic(x+4,y+4,104,52,mapPic_desertTown,sel?0:3);
            hrect(x+70,y+22,38,34,C15(20,18,12));
            hTrackThumb(m,x+70,y+22,38,34,C15(255,226,150));
        }
        else if(race) hTrackThumb(m,x+4,y+4,104,52,C15(200,178,140));''','map preview')
    # Lower grip on the dirt sector only, not every desert surface. Preserve handling elsewhere.
    once('    c->nitroOn=0;\n    if(c->vtop>40.0f)', '    if(mapId==3 && npts>0 && dtDirt((float)c->idx/(float)npts))mu*=0.87f;\n    c->nitroOn=0;\n    if(c->vtop>40.0f)','dirt grip')
    return m

# V9 is a second layer, also works if the user already has the V8 source patch installed.
_apply_v8 = apply_desert
def apply_desert(m):
    m = _apply_v8(m)
    if '/* DT_V9_PATCH */' in m:return m
    def once(old,new,label):
        nonlocal m
        if m.count(old)!=1:raise RuntimeError(f'V9 {label}: expected 1 anchor, got {m.count(old)}')
        m=m.replace(old,new,1)
    once('/* DT_V8_PATCH */','/* DT_V8_PATCH */\n/* DT_V9_PATCH */','marker')
    once('static float dtGroundNear(float x,float z);','static float dtGroundNear(float x,float z);\nstatic float dtSurface(int i,float x,float z);\nstatic float dtLaneDistance2(int i,float x,float z);\nstatic int dtRampLip(int i,float x,float z);\nstatic int dtNearBranch(int i);\nstatic float dtStationDistance2(int i,float x,float z,float best);','branch prototypes')
    once('int   air, airArm, tumb, flipT, gyInit;','int   air, airArm, tumb, flipT, gyInit;\n    int airNitroTicks;','air timer')
    once('        dx=roadX[i]-c->x; dz=roadZ[i]-c->z; d=dx*dx+dz*dz;', '        dx=roadX[i]-c->x; dz=roadZ[i]-c->z; d=dx*dx+dz*dz;\n        if(mapId==3)d=dtStationDistance2(i,c->x,c->z,d);','branch-aware lap progress')
    once('c->nearD=bd;','c->nearD=bd;\n    if(mapId==3 && dtNearBranch(best))c->nearD=dtLaneDistance2(best,c->x,c->z);','branch-aware offtrack and grip')
    once('c->tumb=0; c->flipT=0; c->gyInit=0;','c->tumb=0; c->flipT=0; c->gyInit=0; c->airNitroTicks=0;','reset airborne timer')
    once('if(!trackHilly) return 0.0f;','if(!trackHilly) return 0.0f;\n    if(mapId==3)return dtSurface(i,x,z);','shared visual and physics ground')
    # Derive bank and ramp pitch from the same ground sampler rather than old verge fade.
    once('rollG=glat*(c->cs*nrmX[i]+c->sn*nrmZ[i]);','''rollG=glat*(c->cs*nrmX[i]+c->sn*nrmZ[i]);
        if(mapId==3){
            pitchG=roadSl[i]*(c->sn*nrmZ[i]+c->cs*nrmX[i]);
            rollG=dtBank((float)i/npts)*(c->cs*nrmX[i]+c->sn*nrmZ[i]);
        }
        if(mapId==3 && dtNearBranch(i)){
            pitchG=(dtSurface(i,c->x+c->sn,c->z-c->cs)-dtSurface(i,c->x-c->sn,c->z+c->cs))*.5f;
            rollG=(dtSurface(i,c->x+c->cs,c->z+c->sn)-dtSurface(i,c->x-c->cs,c->z-c->sn))*.5f;
        }''','ramp pitch and banking')
    once('v[9]=cl16(lx1-cx); v[10]=cl16(hd); v[11]=cl16(lz1-cz);','''v[9]=cl16(lx1-cx); v[10]=cl16(hd); v[11]=cl16(lz1-cz);
            if(which==1){
                float a=dtBank((float)i/npts)*HALFW,b=dtBank((float)j/npts)*HALFW;
                v[1]=cl16(-hd+a);v[4]=cl16(-hd-a);v[7]=cl16(hd-b);v[10]=cl16(hd+b);
            }''','bank road geometry')
    once('    vyG=(gy-c->gyPrev)/DT;','''    vyG=(gy-c->gyPrev)/DT;
    if(mapId==3 && !c->air && !c->tumb && c->spd>8.0f && c->vyL>0.7f && vyG<c->vyL-0.6f && dtRampLip(i,c->x,c->z)){
        c->air=1; c->vy=fmaxf(c->vyL,2.5f); c->airArm=0;
    }''','ramp lip takeoff')
    # 60 simulation steps (DT=1/60), then +30 units per simulated second.
    # Ground contact resets the delay; no charge while upside-down or dead.
    once('static void updatePlay(u32 held,u32 down)','''#ifndef AIR_NITRO_DELAY
#define AIR_NITRO_DELAY 60
#endif
#ifndef AIR_NITRO_PER_SEC
#define AIR_NITRO_PER_SEC 30.0f
#endif
static void airNitroStep(Car *c){
    if(!c->alive||!c->air){c->airNitroTicks=0;return;}
    if(c->airNitroTicks<AIR_NITRO_DELAY)c->airNitroTicks++;
    else c->nitro=clampf(c->nitro+AIR_NITRO_PER_SEC*DT,0.0f,100.0f);
}
static void updatePlay(u32 held,u32 down)''','air nitro helper')
    once('        vertStep(c);\n        if(c->isPlayer){ float kmh=', '        vertStep(c);\n        airNitroStep(c);\n        if(c->isPlayer){ float kmh=','air nitro update')
    # Prevent the legacy flat ground from poking through the lowest section. The V9
    # shoulder mesh spans the complete road/sidewalk/ramp corridor at the correct elevation.
    once('mtxT(inttof32(i*24+12),floattof32(-0.25f),inttof32(j*24+12));','mtxT(inttof32(i*24+12),floattof32(mapId==3?-0.9f:-0.25f),inttof32(j*24+12));','base terrain')
    once('        hrect((int)(mapOx+roadX[0]*mapS)-2,(int)(mapOy+roadZ[0]*mapS)-2,5,5,COL_WHITE);','''        if(mapId==3){int k,j;for(k=0;k<DT_BRANCHES;k++)for(j=0;j<npts;j+=2){
            float f=(float)j/npts,off=dtBranchOff(k,f);if(fabsf(off)<.3f)continue;
            hdisc((int)(mapOx+(roadX[j]+nrmX[j]*off)*mapS),(int)(mapOy+(roadZ[j]+nrmZ[j]*off)*mapS),1,C15(206,174,102));
        }}
        hrect((int)(mapOx+roadX[0]*mapS)-2,(int)(mapOy+roadZ[0]*mapS)-2,5,5,COL_WHITE);''','alternate routes on minimap')
    # Do not fit a long title in a 104 px card at x+8 (11 characters + shadow fit).
    return m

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

#!/usr/bin/env python3
"""V10 changes on top of V9. Pure text patch; refuses unexpected source."""
import re
SPEEDS = (36.0,37.3,41.6,58.4,70.0,55.8,38.0,100.0,68.3,61.8,40.3,39.0,51.5,34.3,46.3,51.5,46.8,45.9,46.3,36.0,54.5)

def apply_v10(m):
    if '/* V10_MENU_STATS */' in m:
        if not all(x in m for x in ('v10HudTrack();','v10BestLap','v10LapCross','V10_ACCEL_SCALE')): raise RuntimeError('Incomplete V10 patch')
        return m
    def once(old,new,label):
        nonlocal m
        n=m.count(old)
        if n!=1:raise RuntimeError(f'V10 {label}: expected one source anchor, got {n}')
        m=m.replace(old,new,1)
    # Preserve the original physics calibration scale; change only the per-model caps.
    m,n=re.subn(r'\bstatic const float carVmax\[NCARDEF\]\s*=\s*\{[^}]+\};', '/* V10_MENU_STATS */\n#define V10_ACCEL_SCALE 0.90f\nstatic const float carVmax[NCARDEF]={'+','.join(f'{v:.1f}f' for v in SPEEDS)+'};',m)
    if n!=1:raise RuntimeError('V10 speed table missing/duplicated')
    once('c->kAcc=0.70f+0.06f*d->acc;', 'c->kAcc=(0.70f+0.06f*d->acc)*V10_ACCEL_SCALE;', 'acceleration calibration')
    once("c->awd=(d->drive[0]=='4');", "c->awd=(d->drive[0]=='4'||d->drive[0]=='A');", 'AWD label matches drivetrain')
    once('siprintf(b,"%d.%d",(int)v[i],(int)(v[i]*10.0f)%10);', ' { int tenth=(int)(v[i]*10.0f+0.5f); siprintf(b,"%d.%d",tenth/10,tenth%10); }', 'correct decimal display')
    # Session best lap; a clean full lap starts at the line and passes all three sectors.
    once('static int   lapsN=3, sndOn=1;', '''static int   lapsN=3, sndOn=1;
static int v10TrackDetail=0;
static int v10BestLap[3],v10LapTicks,v10LapStarted,v10LapGate;
static void v10LapReset(void){v10LapTicks=0;v10LapStarted=0;v10LapGate=0;}
static void v10LapCross(int slot,int forward){
    if(!forward){v10LapReset();return;}
    if(v10LapStarted && v10LapGate==3 && v10LapTicks>0 && slot>=0 && slot<3){
        if(!v10BestLap[slot]||v10LapTicks<v10BestLap[slot])v10BestLap[slot]=v10LapTicks;
    }
    v10LapTicks=0;v10LapStarted=1;v10LapGate=0;
}
static void v10LapSector(int sector){if(v10LapStarted && sector==v10LapGate+1)v10LapGate=sector;}''','lap state')
    once('if(prev>npts*3/4 && best<npts/4) c->lap++;\n        else if(prev<npts/4 && best>npts*3/4) c->lap--;','''if(prev>npts*3/4 && best<npts/4){
            c->lap++;
            if(c->isPlayer && state==ST_PLAY && c->alive && !c->finished)v10LapCross(mapId-2,1);
        } else if(prev<npts/4 && best>npts*3/4){
            c->lap--;
            if(c->isPlayer)v10LapCross(mapId-2,0);
        }
        if(c->isPlayer && state==ST_PLAY && c->alive && !c->finished){
            if(best>=npts/4 && best<npts/2)v10LapSector(1);
            else if(best>=npts/2 && best<npts*3/4)v10LapSector(2);
            else if(best>=npts*3/4)v10LapSector(3);
        }''','lap crossings')
    once('static void placeOnTrack(Car *c,int i,float lane)\n{','static void placeOnTrack(Car *c,int i,float lane)\n{\n    if(c->isPlayer)v10LapReset();','invalidate reset lap')
    once('    frameNo=0; finishCount=0; wrecks=0; shake=0.0f; hudTimer=0; maxKmh=0.0f;', '    frameNo=0; finishCount=0; wrecks=0; shake=0.0f; hudTimer=0; maxKmh=0.0f;\n    v10LapReset();','start timing')
    once('static void updatePlay(u32 held,u32 down)\n{\n    int i,j,k;', '''static void updatePlay(u32 held,u32 down)
{
    int i,j,k;
    if(state==ST_PLAY && gmode==GM_RACE){
        if(!cars[playerIdx].alive)v10LapReset();
        else if(!cars[playerIdx].finished && v10LapStarted && v10LapTicks<2160000)v10LapTicks++;
    }''','simulation time')
    # The game map indices stay 0=forest 1=desert 2=harvest. Only the carousel changes order.
    once('static void hudSettings(void);\nstatic void hudMaps(void)', '''#include "track_menu_art.h"
static const unsigned char v10TrackOrder[3]={0,2,1};
static const unsigned short * const v10TrackPics[3]={v10_pic_forest,v10_pic_desert,v10_pic_harvest};
static const unsigned short * const v10TrackThumbs[3]={v10_thumb_forest,v10_thumb_desert,v10_thumb_harvest};
static const char * const v10TrackDesc[3][5]={
    {"DIRT ROADS","NARROW GORGES","TALL PINES AND","ROUGH BENDS",""},
    {"CANYON CURVES","DIRT SHORTCUTS","WAREHOUSE LANES","AND JUMP RAMPS",""},
    {"ROLLING FARMS","GRAIN YARDS","FIELDS AND A","COVERED BRIDGE",""}
};
static int v10NextTrack(int step){int j;for(j=0;j<3;j++)if(v10TrackOrder[j]==mapSel)return v10TrackOrder[(j+step+3)%3];return 0;}
static void v10HudTrack(void){
    int i,m,sel,x,y,t; char b[32];
    hcopy(menuBg,0,HUDH);
    hHeader(setOpen?"RACE SETTINGS":(v10TrackDetail?"SELECT RACE":"SELECT TRACK"));
    hrect(176,5,74,14,C15(110,40,24));hframe(176,5,74,14,COL_EDGE);
    htextS(181,8,setOpen?"Y CLOSE":"Y SET",COL_WHITE,1);
    hrect(6,29,108,68,C15(106,80,30));
    hCarPic(8,31,V10_PIC_W,V10_PIC_H,v10TrackPics[mapSel],0);
    hrect(119,28,133,88,C15(27,30,35));hframe(119,28,133,88,COL_EDGE);
    htextC(185,31,mapName[2+mapSel],COL_YEL,1);
    if(setOpen){
        static const char * const lab[4]={"BOTS","AI LEVEL","LAPS","TEST DRIVE"};
        for(i=0;i<4;i++){
            y=44+i*17;
            hrect(120,y-2,131,15,setSel==i?C15(94,66,21):C15(49,51,55));
            htextS(123,y,lab[i],COL_YEL,1);
            if(i==0){if(testMode)siprintf(b,"NONE");else siprintf(b,"%d",botsN);}
            else if(i==1)siprintf(b,"%s",diffName[diff]);
            else if(i==2)siprintf(b,"%d",lapsN);
            else siprintf(b,"%s",testMode?"ON":"OFF");
            htextR(249,y,b,COL_WHITE,1);
        }
        htextS(8,102,"UP/DOWN ROW",COL_CREAM,1);
        htextS(8,111,"LEFT/RIGHT",COL_CREAM,1);
    }else{
        for(i=0;i<4;i++)htextS(123,44+i*10,v10TrackDesc[mapSel][i],COL_CREAM,1);
        if(v10TrackDetail){
            htextS(123,88,"BEST LAP",COL_YEL,1);t=v10BestLap[mapSel];
            if(t>0)siprintf(b,"%d:%02d.%02d",t/3600,(t/60)%60,(t%60)*100/60);else siprintf(b,"--:--.--");
            htextR(249,99,b,COL_WHITE,1);
        } else {siprintf(b,"%d M",(int)(trackLen[mapSel]+.5f));htextR(249,99,b,COL_WHITE,1);}
        siprintf(b,testMode?"TEST DRIVE":"LAPS: %d",lapsN);htextS(8,104,b,COL_CREAM,1);
    }
    for(i=0;i<3;i++){
        m=v10TrackOrder[i];sel=m==mapSel;x=8+i*82;
        hrect(x,122,78,44,sel?COL_YEL:C15(91,100,114));
        hrect(x+2,124,74,40,C15(19,20,24));
        hCarPic(x+7,124,64,40,v10TrackThumbs[m],sel?0:3);
    }
    hFooter(setOpen?"DONE":(v10TrackDetail?"SELECT":"DETAILS"),"BACK",'B');
}
static void hudSettings(void);
static void hudMaps(void)''','track selection renderer')
    once('    int i,race=(modeSel==0); char b[32];\n    if(setOpen){ hudSettings(); return; }','    int i,race=(modeSel==0); char b[32];\n    if(race){v10HudTrack();return;}\n    if(setOpen){ hudSettings(); return; }','race menu integration')
    once('modeSel=mainSel; mapSel=0; menuScr=SC_MAPS; setOpen=0;','modeSel=mainSel; mapSel=0; menuScr=SC_MAPS; setOpen=0; v10TrackDetail=0;','menu entry')
    once('        lastMap=(modeSel==0)?2+mapSel:mapSel;','        if(modeSel==0 && !v10TrackDetail){v10TrackDetail=1;hudTimer=0;return;}\n        lastMap=(modeSel==0)?2+mapSel:mapSel;','track details stage')
    once('    if(menuScr!=SC_MAIN){ sndUi(2); menuScr=(menuScr==SC_CAR)?SC_MAPS:SC_MAIN; hudTimer=0; } }','    if(menuScr==SC_MAPS && modeSel==0 && v10TrackDetail){sndUi(2);v10TrackDetail=0;hudTimer=0;return;}\n    if(menuScr!=SC_MAIN){ sndUi(2); menuScr=(menuScr==SC_CAR)?SC_MAPS:SC_MAIN; hudTimer=0; } }','back navigation')
    once('''    } else if(menuScr==SC_MAPS){
        if(setOpen){
            int rows=setRows();''','''    } else if(menuScr==SC_MAPS){
        if(modeSel==0){
            if(tx>=176 && ty<22){setOpen^=1;setSel=0;sndUi(1);hudTimer=0;return;}
            if(setOpen){
                if(tx>=120 && ty>=42 && ty<110){setSel=(ty-42)/17;setChange(tx<196?-1:1);sndUi(0);}
                return;
            }
            if(ty>=122 && ty<165){
                for(i=0;i<3;i++)if(tx>=8+i*82 && tx<86+i*82){
                    int m=v10TrackOrder[i];if(m==mapSel)menuOk();else{mapSel=m;sndUi(0);hudTimer=0;}return;
                }
            }
            if(ty>=29 && ty<116)menuOk();
            return;
        }
        if(setOpen){
            int rows=setRows();''','touch layout')
    once('if(modeSel==0){ if(left||up) mapSel=(mapSel+2)%3; else mapSel=(mapSel+1)%3; }','if(modeSel==0){ mapSel=v10NextTrack((left||up)?-1:1); }','carousel order')
    return m


def apply_fo2(m):
    """V17: keep the six CarDef menu bars; use a separate FO2 physics table."""
    marker='/* V17_FO2_PHYSICS */'
    if marker in m:
        if not all(s in m for s in ('fo2Spec[c->model]', 'fo2GearTop3', 'g<ng', 'spec->accK')):
            raise RuntimeError('Incomplete V17 physics patch')
        return m
    def once(old,new,label):
        nonlocal m
        if m.count(old)!=1: raise RuntimeError(f'V17 {label}: expected one source anchor, got {m.count(old)}')
        m=m.replace(old,new,1)
    once('        c->kHit=modelHit[c->model];', '''        c->kHit=modelHit[c->model];
        /* V17_FO2_PHYSICS */
        { const Fo2DriveSpec *spec=&fo2Spec[c->model];
          if(spec->valid){
              c->kTop=spec->kmh/(SPD_KMH*MAXSPD);
              c->kAcc=spec->accK;
              c->kHan=0.80f+0.04f*spec->han;
              c->kStr=1.35f-0.07f*spec->str;
              c->mass=0.60f+0.12f*spec->wgt;
              c->kNit=0.60f+0.08f*spec->nit;
          }
        }''','physical ratings')
    once('if(gmode==GM_RACE){                              /* retain normal race speed calibration */','if(gmode==GM_RACE && !fo2Spec[c->model].valid){ /* legacy caps only for cars without FO2 reference */','legacy speed override')
    once('static const float gearTop[6]={0.0f,0.17f,0.33f,0.51f,0.72f,1.0f};', '''static const float fo2GearTop3[4]={0.0f,0.33f,0.65f,1.0f};
static const float fo2GearTop4[5]={0.0f,0.23f,0.45f,0.70f,1.0f};
static const float gearTop[6]={0.0f,0.17f,0.33f,0.51f,0.72f,1.0f};''','gear tables')
    once('    float power=0.55f+0.45f*(c->hp*0.01f);','''    const Fo2DriveSpec *spec=&fo2Spec[c->model];
    const int ng=spec->valid?spec->gears:5;
    const float *gtop=ng==3?fo2GearTop3:(ng==4?fo2GearTop4:gearTop);
    float power=0.55f+0.45f*(c->hp*0.01f);''','select drivetrain ratios')
    once('dragK=0.27f*acc/fmaxf(c->vtop*c->topK,30.0f);','dragK=spec->valid?0.276f*acc/fmaxf(maxsp,10.0f):0.27f*acc/fmaxf(c->vtop*c->topK,30.0f);','terminal speed calibration')
    once('        int g=c->gear;','        int g=c->gear; if(g<1) g=1; if(g>ng) g=ng;','gear bounds')
    once('while(gt<5 && f>gearTop[gt]*0.985f)','while(gt<ng && f>gtop[gt]*0.985f)','gear catchup')
    once('if(g<5 && f>gearTop[g]*0.985f && thr>0.0f)','if(g<ng && f>gtop[g]*0.985f && thr>0.0f)','upshift')
    once('else if(g>1 && f<gearTop[g-1]*0.80f)','else if(g>1 && f<gtop[g-1]*0.80f)','downshift')
    once('tr=clampf(f/gearTop[g],0.0f,1.08f);','tr=clampf(f/gtop[g],0.0f,1.08f);','rpm range')
    once('dt=DT/(float)nsub; slock=steerLock(fabsf(c->spd));','dt=DT/(float)nsub; slock=steerLock(fabsf(c->spd));\n    if(spec->valid) slock*=c->kHan;','handling rating')
    return m

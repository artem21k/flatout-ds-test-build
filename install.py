#!/usr/bin/env python3
"""Install generated model pack into a local copy of the matching FlatOut DS repository.
No dependencies beyond Python 3. Backups and exact-pattern checks before any files are written.
"""
import argparse, pathlib, re, shutil, sys
from desert_patch import apply_desert
from menu_patch import apply_v10, apply_fo2
from gas_patch import apply_gas
from depth_patch import apply_depth
from v18_patch import apply_v18
from v19_patch import apply_v19
from watercanal_patch import apply_watercanal
from derby_bsp_patch import apply_derby_bsp
P=pathlib.Path(__file__).resolve().parent
parser=argparse.ArgumentParser();parser.add_argument('repo',nargs='?',default='.');parser.add_argument('--check',action='store_true');parser.add_argument('--staged',action='store_true');a=parser.parse_args();R=pathlib.Path(a.repo).resolve()
def read(n):return (R/n).read_text(encoding='utf-8')
def once(s,old,new,label):
 if new in s:return s
 if s.count(old)!=1:raise RuntimeError(f'{label}: expected exactly one matching block, found {s.count(old)}. No files changed.')
 return s.replace(old,new,1)
try:
 m=read('main.c');d=read('drivers.h');au=read('audio.h');original=read('cars.h')
 if not re.search(r'^#define NCARDEF (10|21|25|26)\b',original,re.M):raise RuntimeError('Unexpected model count')
 # New base models and custom skins must not overlap. Keep 8 VRAM texture slots.
 m=once(m,'if(id>=16) return skinData[id-16];','if(id>=64 && id-64<SK_COUNT) return skinData[id-64];','skinPtr custom IDs')
 m=once(m,'?16+dv->skin[m3]:c->model','?64+dv->skin[m3]:c->model','initCar skin IDs')
 if '/* V10_MENU_STATS */' not in m: m=once(m,'{ 30.0f,36.0f,52.0f,58.0f,70.0f,64.0f,38.0f,100.0f,73.0f,69.0f }','{ 30.0f,36.0f,52.0f,58.0f,70.0f,64.0f,38.0f,100.0f,73.0f,69.0f,36.0f,30.0f,58.0f,36.0f,69.0f,69.0f,58.0f,58.0f,36.0f,36.0f,69.0f }','carVmax')
 m=once(m,'{ 1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.3f,1.0f }','{ 1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.3f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f }','modelHit')
 # Only Vexter XS is reserved; all other cars selectable. Keep garage indicator on-screen.
 for old,new,n in [('(carSel+i+NCARDEF)%NCARDEF','(carSel+i+NCARPLAY)%NCARPLAY',1),('(carSel+NCARDEF-1)%NCARDEF','(carSel+NCARPLAY-1)%NCARPLAY',2),('(carSel+1)%NCARDEF','(carSel+1)%NCARPLAY',2)]:
  if m.count(new)==n:continue
  if m.count(old)!=n:raise RuntimeError('Unexpected garage source: '+old)
  m=m.replace(old,new)
 m=once(m,'for(i=0;i<NCARDEF;i++) hrect(90+i*10,164,6,3,i==carSel?COL_YEL:C15(96,96,102));','for(i=0;i<NCARPLAY;i++) hrect(48+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102));','garage indicator')
 # Restore the original truck rendering if the V3 floor patch was installed.
 floor_start='    if(c->model==6 && !ov){\n        int prev=-1;'
 if floor_start in m:
  start=m.index(floor_start); end=m.index('    for(q=0;q+1<rn;q++){',start); m=m[:start]+m[end:]
 # Keep all garage indicators and arrow glyphs inside the 256-pixel HUD.
 m=once(m,'htextS(4,137,"<",COL_YEL,2); htextS(244,137,">",COL_YEL,2);','htextS(1,140,"<",COL_YEL,1); htextS(247,140,">",COL_YEL,1);','garage arrows')
 m=once(m,'if(strlen(d->name)<=9) htextR(248,94,d->name,COL_YEL,2);','if(strlen(d->name)<=8) htextR(248,94,d->name,COL_YEL,2);','garage name width')
 # Preserve driver characteristics, including all per-class multipliers. Change only car and paint references.
 d=once(d,'MD_ROADKING, MD_SUNRAY };','MD_ROADKING, MD_SUNRAY, MD_BANGER, MD_BLASTER_XL, MD_BULLET_RACE, MD_CHILI, MD_CHILI_PEPPER, MD_CTR_SPORT, MD_INSETTA_SPORT, MD_LANCEA, MD_SPLITTER, MD_VENOM, MD_VEXTER_XS };','driver enum')
 pairs=[
 ('{MD_ROAMER, MD_NEVADA, MD_CANYON}, {SK_FRANK_ROAMER, SK_FRANK_NEVADA, SK_FRANK_CANYON}','{MD_BLASTER_XL, MD_NEVADA, MD_CANYON}, {-1, SK_FRANK_NEVADA, SK_FRANK_CANYON}'),
 ('{MD_MALICE, MD_INSETTA, MD_SUNRAY}, {SK_JACK_MALICE, SK_JACK_INSETTA, SK_JACK_SUNRAY}','{MD_BANGER, MD_INSETTA, MD_SUNRAY}, {-1, SK_JACK_INSETTA, SK_JACK_SUNRAY}'),
 ('{MD_INSETTA, MD_INSETTA, MD_CANYON}, {SK_SOFIA_INSETTA, SK_SOFIA_INSETTA, SK_SOFIA_CANYON}','{MD_CHILI, MD_INSETTA, MD_CANYON}, {-1, SK_SOFIA_INSETTA, SK_SOFIA_CANYON}'),
 ('{MD_MALICE, MD_BULLET, MD_BULLET}, {SK_RAY_MALICE, SK_RAY_BULLET, SK_RAY_BULLET}','{MD_MALICE, MD_BULLET_RACE, MD_BULLET}, {SK_RAY_MALICE, -1, SK_RAY_BULLET}'),
 ('{MD_MALICE, MD_BULLET, MD_BULLET}, {SK_JASON_MALICE, SK_JASON_BULLET, SK_JASON_BULLET}','{MD_MALICE, MD_BULLET_RACE, MD_BULLET}, {SK_JASON_MALICE, -1, SK_JASON_BULLET}'),
 ('{MD_MALICE, MD_INSETTA, MD_FLAT}, {SK_KATYA_MALICE, SK_KATYA_INSETTA, SK_KATYA_FLAT}','{MD_MALICE, MD_LANCEA, MD_CHILI_PEPPER}, {SK_KATYA_MALICE, -1, -1}'),
 ]
 for old,new in pairs:d=once(d,old,new,'driver mapping')
 # Eight original sample loops reused for all new cars. Index table has one entry per model.
 au=au.replace('static const u16 engHi[10]', 'static const unsigned char engHi[10]')
 au=once(au,'static const unsigned char engHi[10]={235,250,245,280,265,240,205,285,268,276};','static const u16 engHi[NCARDEF]={235,250,245,280,265,240,205,285,268,276,250,235,265,250,276,276,280,280,250,250,276};\nstatic const unsigned char engModel[NCARDEF]={0,1,2,3,4,5,6,7,4,3,1,0,4,1,3,3,3,3,1,1,3};','engine tables')
 au=once(au,'((p->model==8)?4:((p->model==9)?3:p->model))','engModel[p->model]','race engine mapping')
 au=once(au,'((model==8)?4:((model==9)?3:model))','engModel[model]','garage engine mapping')
 # V6: separate 21 engine pictures, shared paletted texture, filled damage openings.
 # Keep the old engine texture's 2048-byte VRAM allocation; only a 32-byte palette is new.
 m=once(m,'    vramSetBankB(VRAM_B_TEXTURE);\n    for(i=0;i<TX_COUNT;i++){','    vramSetBankB(VRAM_B_TEXTURE);\n    vramSetBankE(VRAM_E_TEX_PALETTE); /* V6 shared engine palette */\n    for(i=0;i<TX_COUNT;i++){','engine atlas palette bank')
 m=once(m,'        glTexImage2D(0,0,GL_RGBA,szlog(texDefs[i].w),szlog(texDefs[i].h),0,\n                     TEXGEN_TEXCOORD|GL_TEXTURE_WRAP_S|GL_TEXTURE_WRAP_T,texDefs[i].data);','        if(i==TX_ENGINE){\n            glTexImage2D(0,0,GL_RGB16,szlog(ENGINE_ATLAS_W),szlog(ENGINE_ATLAS_H),0,\n                         TEXGEN_TEXCOORD,engineAtlas4);\n            glColorTableEXT(0,0,16,0,0,engineAtlasPal);\n        } else {\n            glTexImage2D(0,0,GL_RGBA,szlog(texDefs[i].w),szlog(texDefs[i].h),0,\n                         TEXGEN_TEXCOORD|GL_TEXTURE_WRAP_S|GL_TEXTURE_WRAP_T,texDefs[i].data);\n        }','engine atlas texture load')
 # Keep exact detach boundaries at every LOD, so the deck and missing body share edges.
 station_anchor='static void bodyQuads(const Car *c,const CarDef *d,int (*P)[NRING][2][3],int C,int S,int tr,int tg,int tb,int ov,int lod)'
 station_helper='/* V6: preserve damage boundaries when reducing model detail. */\nstatic inline int carDamageStation(const Car *c,const CarDef *d,int i,int need)\n{\n    int mask=c->gone&(DP_HOOD|DP_TRUNK|DP_DOORL|DP_DOORR);\n    if(d->st[i].lod>=need) return 1;\n    if(!mask) return 0;\n    if(i==0 || i==d->nst-1) return 1;\n    if((mask&DP_HOOD) && (i==d->hoodA || i==d->hoodB)) return 1;\n    if((mask&DP_TRUNK) && (i==d->trunkA || i==d->trunkB)) return 1;\n    if((mask&(DP_DOORL|DP_DOORR)) && (i==d->doorA || i==d->doorB)) return 1;\n    return 0;\n}\n'
 m=once(m,station_anchor,station_helper+station_anchor,'damage LOD boundary helper')
 m=once(m,'        if(d->st[i].lod<need) continue;','        if(!carDamageStation(c,d,i,need)) continue;','damage LOD station filter')
 m=once(m,'                    if(gl){ if(!ov) glColor3b(tr*82/100,tg*82/100,tb*82/100); }','                    if(goneT && !bed) continue; /* V6: also remove misflagged glass on the hood */\n                    if(gl){ if(!ov) glColor3b(tr*82/100,tg*82/100,tb*82/100); }','detachable hood upper edge')
 if '#include "carinterior.h"' not in m:
  start=m.find('static void bayQuads('); end=m.find('static void drawCarBody(',start)
  if start<0 or end<=start:raise RuntimeError('V6: original bayQuads block not found')
  m=m[:start]+'#include "carinterior.h"\n\n'+m[end:]
 m=once(m,'    if(c->gone&DP_HOOD){ useTex(TX_ENGINE); glBegin(QUADS_MODE); bayQuads(c,d,P,C,S,f100,0); glEnd(); }\n    if(!hoodOnly && (c->gone&(DP_TRUNK|DP_DOORL|DP_DOORR))){ useTex(TX_BLACK); glBegin(QUADS_MODE); bayQuads(c,d,P,C,S,f100,1); glEnd(); }','    if((c->gone&(DP_HOOD|DP_TRUNK|DP_DOORL|DP_DOORR)) && (!hoodOnly || (c->gone&DP_HOOD))){\n        useTex(TX_ENGINE);\n        glBegin(QUADS_MODE); drawCarInterior(c,d,P,C,S,f100,lod); glEnd();\n    }','interior draw pass')
 m=apply_desert(m)
 m=apply_v10(m)
 m=apply_gas(m)
 m,maps=apply_depth(m,read('maps.h'))
 m=apply_fo2(m)
 m,d,au=apply_v18(m,d,au)
 m,d,au=apply_v19(m,d,au)
 m=apply_watercanal(m)
 m=apply_derby_bsp(m)
 m=once(m,'        vertStep(c);\n        airNitroStep(c);','''        /* Distant bots on the flat driving line only need the road plane.
           Keep full suspension for the player, jumps, impacts and side roads. */
        if(mapId==3 && !c->isPlayer && !c->tumb && !c->air && !c->hitT &&
           c->nearD<23 && c->ar<.23f && c->ar>-.23f && c->ap<.23f && c->ap>-.23f &&
           (fabsf(c->x-cars[playerIdx].x)>27 || fabsf(c->z-cars[playerIdx].z)>27) &&
           !dtNearBranch(c->idx)){
            int i=c->idx,j=i+1==npts?0:i+1;
            float dx=c->x-roadX[i],dz=c->z-roadZ[i];
            float t=clampf((dx*(roadX[j]-roadX[i])+dz*(roadZ[j]-roadZ[i]))/seg2[i],-.7f,1);
            float bank=dtBank((float)i/npts);
            float y=roadH[i]+t*(roadH[j]-roadH[i])+bank*(dx*nrmX[i]+dz*nrmZ[i]);
            c->gyInit=1;c->y=c->gyPrev=c->gy=y;c->vyL=c->vy=c->wr=c->wp=0;
            c->ap=roadSl[i];c->ar=bank;
        }else vertStep(c);
        airNitroStep(c);''','Desert distant cars')
 m=once(m,'    for(i=0;i<ncars;i++) for(j=i+1;j<ncars;j++) carVsCar(&cars[i],&cars[j]);','''    for(i=0;i<ncars;i++) for(j=i+1;j<ncars;j++){
        if(mapId==3 && (fabsf(cars[i].x-cars[j].x)>12 || fabsf(cars[i].z-cars[j].z)>12))continue;
        carVsCar(&cars[i],&cars[j]);
    }''','Desert broad phase')
 m=once(m,'static void dtBuild(void);','static int dtNearest(int,float,float,float*);\nstatic void dtBuild(void);','Desert nearest declaration')
 m=once(m,'if(mapId==WC_MAP && !global){','if(mapId==3 && !global){best=dtNearest(prev,c->x,c->z,&bd);}else if(mapId==WC_MAP && !global){','Desert nearest')
 m=once(m,'if(mapId==3 && dtNearBranch(best))','if(mapId==3 && bd>25 && dtNearBranch(best))','Desert side lanes')
 m=once(m,'if(mapId==3 && dtNearBranch(i)){','if(mapId==3 && dtNearBranch(i) && (fabsf(c->x-roadX[i])>5 || fabsf(c->z-roadZ[i])>5)){','Desert ramp pitch')
 m=once(m,'if(mapId==WC_MAP){wcStep++;wcMoveLoose();}','if(mapId==3||mapId==4)wcStep++;else if(mapId==WC_MAP){wcStep++;wcMoveLoose();}','Desert bot cadence')
 m=once(m,'if(mapId==WC_MAP ? ((wcStep+k)','if((mapId==WC_MAP||mapId==3||mapId==4) ? ((wcStep+k)','Desert AI')
 m=once(m,'wcLongTick=(mapId==WC_MAP && !c->isPlayer','wcLongTick=((mapId==WC_MAP||mapId==3||mapId==4) && !c->isPlayer','Desert remote drive')
 m=once(m,'    daTexture(0);wcTexture(0);\n    setBrightness','    daTexture(0);wcTexture(0);dtRoadTexture(0);\n    setBrightness','Desert restore')
 # V26: room and branch are drivable without changing lap progress.
 m=once(m,'static float wcSurface(int i,float x,float z);','static float wcSurface(int i,float x,float z);\nstatic float wcDriveDistance2(int i,float x,float z,float original);','V26 drive-area prototype')
 m=once(m,'c->nearD=bd;','c->nearD=bd;\n    if(mapId==WC_MAP)c->nearD=wcDriveDistance2(best,c->x,c->z,bd);','V26 branch and room grip')
 # V23 HUD and DS-specific renderer load shedding (race map IDs unchanged).
 m=once(m,'"WATER CANAL 1"','"WATER CANAL"','Water Canal name')
 m=once(m,'else siprintf(b,"%s  %s",TESTRUN?"TEST":"RALLY",mapName[mapId]);','else siprintf(b,"%s",mapName[mapId]);','race HUD map name only')
 m=once(m,'if(gmode!=GM_DERBY)drawGround(ex,ez);','if(gmode!=GM_DERBY && mapId!=WC_MAP)drawGround(ex,ez);','Water Canal low-cost backing')
 m=once(m,'if(lodArr[k]==0) lodArr[k]=1;','if(lodArr[k]==0) lodArr[k]=1;\n            if((mapId==4 || mapId==3 || mapId==WC_MAP || (DA_IS_MAP(mapId) && (d2>18.0f*18.0f || perfLevel>=1))) && lodArr[k]<2) lodArr[k]=2;','Water Canal and Derby opponents low-poly LOD')

 # V27: clearly visible ROM revision, branch lines on map, and avoid multi-step catchup on expensive maps.
 m=once(m,'BUILD 8','V44 BUILD','V27 visible revision')
 m=once(m,'static int perfLevel, perfLag=1, perfBad, perfGood, perfMin, perfProbe;','static int perfLevel, perfLag=1, perfBad, perfGood, perfMin, perfProbe;\nstatic int v27FrameTicks=547;','V27 frame measurement')
 m=once(m,'if(lag<1) lag=1; else if(lag>4) lag=4;','if(tk>0) v27FrameTicks=(v27FrameTicks*3+tk)/4;\n            if(lag<1) lag=1; else if(lag>4) lag=4;','V27 raw timer')
 m=once(m,'    hArrow(mapOx+p->x*mapS','    if(mapId==WC_MAP||mapId==3||gmode==GM_DERBY){siprintf(b,"V44 %d FPS",32800/(v27FrameTicks>0?v27FrameTicks:1));htextS(10,145,b,COL_CREAM,1);}\n    hArrow(mapOx+p->x*mapS','V27 HUD FPS')
 m=once(m,'        for(i=0;i<npts;i++) hdisc((int)(mapOx+roadX[i]*mapS),(int)(mapOy+roadZ[i]*mapS),2,','''        static u16 wcMini[112][116];
        static int wcCached;
        if((mapId==WC_MAP||mapId==3) && wcCached==mapId){
            for(i=0;i<112;i++) memcpy(hudBuf+(28+i)*HUDW+8,wcMini[i],sizeof wcMini[i]);
        }else{
        for(i=0;i<npts;i++) hdisc((int)(mapOx+roadX[i]*mapS),(int)(mapOy+roadZ[i]*mapS),2,''','Cache road')
 m=once(m,'/* start / finish */','''/* start / finish */
        if(mapId==WC_MAP||mapId==3){
            for(i=0;i<112;i++) memcpy(wcMini[i],hudBuf+(28+i)*HUDW+8,sizeof wcMini[i]);
            wcCached=mapId;
        }
        }''','Cache complete')
 m=once(m,'hudGameB(); hudPresent(); hudStage=0; hudTimer=4;', '''hudGameB();
            if(mapId==WC_MAP||mapId==3) hudStage=2;
            else {hudPresent(); hudStage=0; hudTimer=4;}
        } else if(hudStage==2){
            hudPresent(); hudStage=0; hudTimer=3;''','Spread HUD cost')

 m=once(m,'if(perfLevel>=PERF_CATCHUP && perfLag>=2){ int ex=perfLag-1; if(ex>2) ex=2;','if(perfLevel>=PERF_CATCHUP && perfLag>=2){ int ex=perfLag-1; if(ex>((mapId==WC_MAP||mapId==3||mapId==4||gmode==GM_DERBY)?1:2)) ex=((mapId==WC_MAP||mapId==3||mapId==4||gmode==GM_DERBY)?1:2);','V27 catch-up cap')
 # V28 fence reuses Harvest atlas; its declarations must precede the arena renderer.
 m=once(m,'#include "derby_bsp_render.h"\nstatic void drawArena(void){daDrawArena();}\n\n#include "maps.h"','static void daDrawArena(void);\nstatic void drawArena(void){daDrawArena();}\n\n#include "maps.h"\n#include "derby_bsp_render.h"','V28 renderer dependency order')
 m=once(m,'static void fmBuild(void);','static void hTexture(int active);\nstatic void fmBuild(void);',"Harvest V40 0")
 m=once(m,'daTexture(0);wcTexture(0);dtRoadTexture(mapId==3);','hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(mapId==3);hTexture(mapId==4);',"Harvest V40 1")
 m=once(m,'daTexture(0);wcTexture(0);dtRoadTexture(0);','hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(0);',"Harvest V40 2")
 m=once(m,'if(which==2) h*=1.0f-yardMask((float)i/(float)npts);','if(which==2){h*=1.0f-yardMask((float)i/(float)npts);if(i>=143&&i<=170)h=0;}',"Harvest V40 3")
 m=once(m,'if(mapId==3 && !c->air && !c->tumb && c->spd>8.0f','if(mapId==4 && !c->air && !c->tumb && c->spd>7 && c->vyL>.48f && vyG<-5 && (i>=150&&i<=159 || i>=264&&i<=270)){\n        c->air=1;c->vy=fmaxf(c->vyL,1.8f);c->airArm=0;\n    }\n    if(mapId==3 && !c->air && !c->tumb && c->spd>8.0f',"Harvest V40 4")
 m=once(m,'if(mapId==WC_MAP && !fpEff)wcCamera(p,&ex,&ey,&ez,&ly);','if(mapId==WC_MAP && !fpEff)wcCamera(p,&ex,&ey,&ez,&ly);\n        if(mapId==4&&!fpEff&&((p->idx>=154&&p->idx<=165)||(p->idx>=264&&p->idx<=289))){\n            ey=fminf(ey,4.84f);ly=fminf(ly,4.18f);\n            ex=p->x+.82f*(ex-p->x);ez=p->z+.82f*(ez-p->z);\n        }',"Harvest V40 5")
 m=once(m,'    useTex(TX_WHITE);\n    for(i=0;i<nobs;i++){\n        const Obs *o=&obs[i]; int dx,dz;','    useTex(TX_PINE);\n    for(i=0;i<nobs;i++){\n        const Obs *o=&obs[i]; int dx,dz;',"Harvest V40 6")
 m=once(m,'255,222,92},{255,222,92},{255,252,120},{66,116,172},{248,224,150','194,192,116},{182,185,108},{255,240,99},{53,108,129},{235,224,186',"Harvest V40 7")
 m=once(m,'if(mapId==3 && !c->isPlayer && !c->tumb && !c->air && !c->hitT &&','if((mapId==3 || (mapId==4 && (c->idx<147||c->idx>166) && (c->idx<256||c->idx>275))) && !c->isPlayer && !c->tumb && !c->air && !c->hitT &&',"Harvest V40 8")
 m=once(m,'!dtNearBranch(c->idx)){','(mapId==4 || !dtNearBranch(c->idx))){',"Harvest V40 9")
 m=once(m,'float bank=dtBank((float)i/npts);','float bank=mapId==4?0:dtBank((float)i/npts);',"Harvest V40 10")
 m=once(m,'if(mapId==3 && (fabsf(cars[i].x-cars[j].x)>12','if((mapId==3 || mapId==4) && (fabsf(cars[i].x-cars[j].x)>12',"Harvest V40 11")
 m=once(m,'if((mapId==WC_MAP||mapId==3) && wcCached==mapId){','if((mapId==WC_MAP||mapId==3||mapId==4) && wcCached==mapId){',"Harvest V40 12")
 m=once(m,'if(mapId==WC_MAP||mapId==3){\n            for(i=0;i<112','if(mapId==WC_MAP||mapId==3||mapId==4){\n            for(i=0;i<112',"Harvest V40 13")
 m=once(m,'return h*k+((mapId==4)?fmRampH(x,z):0.0f);','return h*k+((mapId==4 && ((i>=145&&i<=163)||(i>=257&&i<=273)))?fmRampH(x,z):0.0f);',"Harvest V40 14")
 oakStart=m.index("static void oakDraw(int tx,int ty,int tz,int sc,int var,int salt)")
 b=m.index("static void drawOakObs",oakStart)
 m=m[:oakStart]+'static void oakDraw(int tx,int ty,int tz,int sc,int var,int salt)\n{\n    static const unsigned char tint[5][3]={{247,214,132},{228,239,138},{194,220,136},{255,186,95},{226,204,153}};\n    unsigned seed=(unsigned)salt*2137u+(unsigned)var*31u;\n    const unsigned char *p=tint[seed%5];int top=(seed&2)?1029:5;\n    int s=14200+(seed%3041),x=(s*camRxi)>>12,z=(s*camRzi)>>12,l=seed&1?4:1019,r=1023-l;\n    glPushMatrix();mtxT(tx,ty,tz);mtxS(sc,sc,sc);\n    glBegin(QUADS_MODE);glColor3b(p[0],p[1],p[2]);\n    tv(l,top+1014,-x,-1500,-z);tv(r,top+1014,x,-1500,z);\n    tv(r,top,x,31700,z);tv(l,top,-x,31700,-z);\n    glEnd();glPopMatrix(1);\n}\n'+m[b:]
 m=once(m,'static void fmBuild(void);','static void forestTex(int active);\nstatic float forestContact(int,float,float);\nstatic void fmBuild(void);',"Forest V40 0")
 m=once(m,'hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(mapId==3);','forestTex(0);hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(mapId==3);forestTex(mapId==2);',"Forest V40 1")
 m=once(m,'hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(0);','forestTex(0);hTexture(0);daTexture(0);wcTexture(0);dtRoadTexture(0);',"Forest V40 2")
 m=once(m,'if(mapId==3)return dtSurface(i,x,z);','if(mapId==3)return dtSurface(i,x,z);\n    if(mapId==2 && fabsf((x-roadX[i])*nrmX[i]+(z-roadZ[i])*nrmZ[i])>6)return forestContact(i,x,z);',"Forest V40 3")
 m=once(m,'if(c->nearD>lim*lim){','if(mapId==2&&c->isPlayer)lim=80;\n                if(c->nearD>lim*lim){',"Forest V40 4")
 m=once(m,'if(mapId==3 && dtNearBranch(i) &&','if(mapId==2 && ad>6){\n            pitchG=clampf((forestContact(i,c->x+c->sn,c->z-c->cs)-forestContact(i,c->x-c->sn,c->z+c->cs))*.5f,-.39f,.39f);\n            rollG=clampf((forestContact(i,c->x+c->cs,c->z+c->sn)-forestContact(i,c->x-c->cs,c->z-c->sn))*.5f,-.36f,.36f);\n        }\n        if(mapId==3 && dtNearBranch(i) &&',"Forest V40 5")
 m=once(m,'vf+=dvf*dt; vf-=vf*dragK*dt;','if(mapId==2&&!onRoad&&!c->air&&!c->tumb){\n            dvf-=8.8f*c->ap;\n            dvl-=7.5f*c->ar*sdyn;\n        }\n        vf+=dvf*dt; vf-=vf*dragK*dt;',"Forest V40 6")
 m=once(m,'drvRoad=(!onRoad && gk!=2 && gk!=3)?1:onRoad;','drvRoad=mapId==2?onRoad:((!onRoad && gk!=2 && gk!=3)?1:onRoad);',"Forest V40 8")
 m=once(m,'mapId==3?-0.9f:-0.55f','mapId==3?-0.9f:mapId==2?-.225f:-0.55f',"Forest V40 9")
 m=once(m,'if(mapId==WC_MAP && !fpEff)wcCamera','if(mapId==2 && p->nearD>36){\n            ey=fmaxf(ey,forestContact(p->idx,ex,ez)+(fpEff?.48f:1.6f));\n            ly+=clampf(forestContact(p->idx,lx,lz)-p->y,-1.5f,1.8f)*.72f;\n        }\n        if(mapId==WC_MAP && !fpEff)wcCamera',"Forest V40 10")
 m=once(m,'if(!onRoad){ maxsp*=0.6f; dragK+=0.9f; }','if(!onRoad && mapId==2){maxsp*=.92f;dragK+=.095f;mu*=1.14f;}else if(!onRoad){ maxsp*=0.6f; dragK+=0.9f; }',"Forest V40 11")
 m=m.replace("mapId==WC_MAP||mapId==3||mapId==4","mapId==WC_MAP||mapId==3||mapId==4||mapId==2").replace("if(mapId==3||mapId==4)wcStep++","if(mapId==3||mapId==4||mapId==2)wcStep++").replace("if((mapId==4 || mapId==3 || mapId==WC_MAP","if((mapId==2 || mapId==4 || mapId==3 || mapId==WC_MAP")
 m=once(m,'gluPerspective(62.0f,256.0f/192.0f,0.4f,115.0f);','gluPerspective(62.0f,256.0f/192.0f,0.4f,gmode==GM_DERBY?190.0f:115.0f);',"derby distance")
 m=once(m,'mtxS(inttof32(100),inttof32(30),inttof32(100));','if(gmode==GM_DERBY)mtxS(inttof32(173),inttof32(44),inttof32(173));else mtxS(inttof32(100),inttof32(30),inttof32(100));',"derby distance")
 m=once(m,'if(d->st[i].lod>=need) return 1;','if((mask&DP_HOOD)&&(c->model==7||c->model==18)&&i>=d->hoodA&&i<=d->hoodB)return 1;\n    if(d->st[i].lod>=need) return 1;',"V40 0")
 m=once(m,'if(mapId==2&&c->isPlayer)lim=80;','if(mapId==2&&c->isPlayer){\n                    float side=(c->x-roadX[c->idx])*nrmX[c->idx]+(c->z-roadZ[c->idx])*nrmZ[c->idx];\n                    lim=(side>0&&c->idx<=27)?36.0f:24.0f;\n                }',"V40 1")
 m=once(m,'if(++c->offT>OFFTRACK_FR)','if(++c->offT>((mapId==2&&c->isPlayer)?7:OFFTRACK_FR))',"V40 2")
 m=once(m,'if(which==2){h*=1.0f-yardMask','if(which==0){\n                /* Roll down to the first bend, climb into the cutting, dip\n                   before the rock bridge, then climb to the forest straight. */\n                static const short profile[][2]={{0,0},{16,30},{32,6},{45,72},{57,28},{72,144},{85,50},{97,116},{108,42},{129,12},{142,88},{151,20},{164,148},{175,55},{184,9},{201,56},{212,12},{224,90},{238,48},{252,86},{266,12},{277,53},{291,0},{308,0}};\n                int a=0;while(a<24&&i>profile[a+1][0])a++;\n                float f=(float)(i-profile[a][0])/(profile[a+1][0]-profile[a][0]);\n                h+=(profile[a][1]+(profile[a+1][1]-profile[a][1])*f*f*(3-2*f))*.01f;\n            }\n            if(which==2){h*=1.0f-yardMask',"V40 3")
 m=once(m,'static void drawWheels(const Car *c,int pass)','/* One textured sidewall plus two tread faces per low-detail wheel.\n   Same axle table, detached-wheel bits and chassis attitude as the player. */\nstatic void rivalWheels(const Car *c){\n    const CarDef *d=carDefs+c->model;\n    int C=floattof32(c->cs),S=floattof32(c->sn);\n    bodyBig=fabsf(c->ar)>.40f||fabsf(c->ap)>.45f;\n    bodyRoll=floattof32(c->ar);bodyPitch=floattof32(c->ap);bodyHeave=0;ovMode=0;\n    if(bodyBig){bmCr=floattof32(cosf(c->ar));bmSr=floattof32(sinf(c->ar));bmCp=floattof32(cosf(c->ap));bmSp=floattof32(sinf(c->ap));}\n    glPushMatrix();mtxT(floattof32(c->x),floattof32(c->y),floattof32(c->z));\n    mtxS(floattof32(CAR_SCALE),floattof32(CAR_SCALE),floattof32(CAR_SCALE));\n    glBegin(QUADS_MODE);glColor3b(255,255,255);\n    for(int a=0;a<d->nax;a++){\n        const Axle *b=d->ax+a;\n        int r=b->rad,l=r*7/8;\n        for(int s=-1;s<=1;s+=2){\n            if(c->whLost&(1<<(2*a+(s>0))))continue;\n            int x=s*(b->wa+d->ww),u=s*(b->wa-d->ww);\n            int p[6][3]={{x,0,b->b-l},{x,0,b->b+l},{x,r*2,b->b+l},{x,r*2,b->b-l},{u,0,b->b-l},{u,0,b->b+l}};\n            VX(p[0],6,250);VX(p[1],250,250);VX(p[2],250,6);VX(p[3],6,6);\n            for(int k=0;k<2;k++){\n                int y[3]={u,r*2,p[k][2]};\n                VX(p[k],6,6);VX(p[k+4],6,6);VX(y,6,6);VX(p[3-k],6,6);\n            }\n        }\n    }\n    glEnd();glPopMatrix(1);\n}\nstatic void drawWheels(const Car *c,int pass)',"V40 4")
 m=once(m,'for(k=0;k<ncars;k++) if(lodArr[k]<=((perfLevel>=2&&k!=playerIdx)?0:1) && !(k==playerIdx && fpEff && state!=ST_MENU)) drawWheels(&cars[k],0);','for(k=0;k<ncars;k++){\n        if(lodArr[k]>=3||(k==playerIdx&&fpEff&&state!=ST_MENU))continue;\n        if(k!=playerIdx&&state!=ST_MENU&&lodArr[k]>=1)rivalWheels(&cars[k]);\n        else if(lodArr[k]<=1)drawWheels(&cars[k],0);\n    }',"V40 5")
 m=once(m,'if(mapId==2 && p->nearD>36){','if(mapId==2&&!fpEff){\n            for(int a=-2;a<=2;a++){\n                int i=(p->idx+npts+a)%npts;\n                float side=(ex-roadX[i])*nrmX[i]+(ez-roadZ[i])*nrmZ[i];\n                float bound=fmSolid[side>0][i];\n                if(bound>0&&fabsf(side)>bound-.5f){\n                    float off=(side>0?1:-1)*(bound-.5f)-side;\n                    ex+=nrmX[i]*off;ez+=nrmZ[i]*off;\n                }\n            }\n        }\n        if(mapId==2 && p->nearD>36){',"V40 6")
 m=once(m,'botsN=7, testMode=0,','botsN=7, autoReset=1, testMode=0,',"V40 fix 0")
 m=once(m,'lab[4]={"BOTS","AI LEVEL","LAPS","TEST DRIVE"};','lab[5]={"BOTS","AI LEVEL","LAPS","TEST DRIVE","AUTO RESET"};',"V40 fix 1")
 m=once(m,'for(i=0;i<4;i++){\n            y=44+i*17;','for(i=0;i<5;i++){\n            y=44+i*14;',"V40 fix 2")
 m=once(m,'hrect(120,y-2,131,15','hrect(120,y-2,131,13',"V40 fix 3")
 m=once(m,'else siprintf(b,"%s",testMode?"ON":"OFF");','else siprintf(b,"%s",(i==3?testMode:autoReset)?"ON":"OFF");',"V40 fix 4")
 m=once(m,'ty>=42 && ty<110){setSel=(ty-42)/17','ty>=42 && ty<112){setSel=(ty-42)/14',"V40 fix 5")
 m=once(m,'return (modeSel==0)?4:3;','return (modeSel==0)?5:3;',"V40 fix 6")
 m=once(m,'else if(race && setSel==3) testMode^=1;','else if(race && setSel==3) testMode^=1;\n    else if(race && setSel==4) autoReset^=1;',"V40 fix 7")
 m=once(m,'if(gmode==GM_RACE) placeOnTrack(c,c->idx,0.0f);','if(gmode==GM_RACE && (!c->isPlayer||autoReset)) placeOnTrack(c,c->idx,0.0f);',"V40 fix 8")
 m=once(m,'if(c->nearD>lim*lim){','if(c->isPlayer && (mapId==3||mapId==4))lim=fmaxf(lim,25);\n                if((!c->isPlayer||autoReset)&&c->nearD>lim*lim){',"V40 fix 9")
 m=once(m,'if(mapId==2 && fabsf((x-roadX','if((mapId==2||mapId==4) && fabsf((x-roadX',"V40 fix 10")
 m=once(m,'if(mapId==2 && ad>6){','if((mapId==2||mapId==4) && ad>6){',"V40 fix 11")
 m=once(m,'if(mapId==3 && dtNearBranch(i) && (fabsf','if(mapId==3 && (ad>8||dtNearBranch(i)) && (fabsf',"V40 fix 12")
 m=once(m,'aG=(vyG-c->vyL)/DT;','int banked=(gmode==GM_DERBY&&daRound()) || (gmode==GM_RACE&&(mapId==3||mapId==4||mapId==2)&&c->nearD>49);\n    if(banked){\n        pitchG=clampf(pitchG/(1+.23f*pitchG*pitchG),-.88f,.88f);\n        rollG=clampf(rollG/(1+.23f*rollG*rollG),-.82f,.82f);\n    }\n    aG=(vyG-c->vyL)/DT;',"V40 fix 13")
 m=once(m,'if(da<0.40f && da>-0.40f)','if((banked&&!c->tumb&&fabsf(rollG)>.12f)||(da<0.40f && da>-0.40f))',"V40 fix 14")
 m=once(m,'if(da<0.45f && da>-0.45f)','if((banked&&!c->tumb&&fabsf(pitchG)>.12f)||(da<0.45f && da>-0.45f))',"V40 fix 15")
 m=once(m,'if(gmode==GM_DERBY){ ex=clampf','if(gmode==GM_DERBY&&daRound()){\n            float d=ex*ex+ez*ez;\n            if(d>61*61){float sc=61/sqrtf(d);ex*=sc;ez*=sc;}\n            ey=fmaxf(ey,daHeight(ex,ez)+1.8f);\n        }\n        if(gmode==GM_DERBY){ ex=clampf',"V40 fix 16")
 m=once(m,'    dt=(wcLongTick?','    /* Resolve support in the horizontal plane of the bicycle model.\n   dH/dr and d2H/dr2 come from the ramp section used to draw the bowls. */\nfloat bankF=0,bankL=0,camber=0,support=1;\nif(gmode==GM_DERBY && daRound() && !c->air && !c->tumb){\n    float rr=c->x*c->x+c->z*c->z;\n    if(rr>49*49){\n        float r=sqrtf(rr),nx=c->x/r,nz=c->z/r;\n        float u=clampf((r-49)*(1.f/16),0,1);\n        float slope=.3125f*u*(.8f+1.8f*u),curve=.01953125f*(.8f+3.6f*u);\n        float along=nx*fx+nz*fz,side=nx*rx+nz*rz;\n        float radial=vf*along+vl*side,across=vf*side-vl*along;\n        float load=(G_AIR+curve*radial*radial+slope*across*across/r)/(1+slope*slope);\n        float force=-slope*load;\n        support+=.024f*fmaxf(0,load-G_AIR);\n        bankF=force*along;\n        bankL=force*side;\n        /* Front tyre camber thrust and suspension loading under compression. */\n        camber=side*clampf(slope+.29f*curve*radial,0,1)*.18f;\n    }\n}\n\n    mu*=support;\n    dt=(wcLongTick?',"Bowl contact 0")
 m=once(m,'if(c->isPlayer && !hb && v>6.0f)','if(c->isPlayer && !hb && v>6.0f && camber==0)',"Bowl contact 1")
 m=once(m,'Fyf=tireF(vaf/vfs,Gyf,10.0f); m=0.5f*fabsf(vaf)/dt;','float camSlip=camber*clampf((vf-2)*.2f,0,1);\n            Fyf=tireF(vaf/vfs+camSlip,Gyf,10.0f); m=0.5f*fabsf(vaf+camSlip*vfs)/dt;',"Bowl contact 2")
 m=once(m,'vf+=dvf*dt; vf-=vf*dragK*dt;','vf+=(dvf+bankF)*dt; vf-=vf*dragK*dt;',"Bowl contact 3")
 m=once(m,'vl+=dvl*dt;','vl+=(dvl+bankL)*dt;',"Bowl contact 4")
 m=once(m,'TX_SAND,TX_SAND,TX_SAND,TX_WHITE,TX_SAND','TX_SAND,TX_SAND,TX_GRASS,TX_WHITE,TX_ROAD_SAND',"V40 routes")
 m=once(m,'194,192,116},{182,185,108},{255,240,99},{53,108,129},{235,224,186','255,255,255},{255,249,235},{255,255,255},{63,104,111},{220,207,182',"V40 routes")
 m=once(m,'247,214,132},{228,239,138},{194,220,136},{255,186,95},{226,204,153','255,244,197},{244,255,216},{203,234,191},{255,215,169},{239,240,207',"V40 routes")
 m=m.replace("ex=p->x+.82f*(ex-p->x);ez=p->z+.82f*(ez-p->z);","float pull43=(p->idx>=264&&p->idx<=289)?.54f:.82f;ex=p->x+pull43*(ex-p->x);ez=p->z+pull43*(ez-p->z);")
 def ex(a,b):
  global m
  if a not in m:raise ValueError('V44 missing '+a)
  m=m.replace(a,b)
 ex('mapId-2','RACE_SLOT')
 ex('2+mapSel','RACE_ID(mapSel)')
 ex('static const char *mapName[10]', '''#define X_MAP (mapId==10||mapId==11)
 #define RACE_ID(k) ((k)<4?2+(k):6+(k))
 #define RACE_SLOT (X_MAP?mapId-6:mapId-2)
 static const char *mapName[12]''')
 ex('"SKYSCRAPER" };','"SKYSCRAPER","CITY CENTRAL","RIVERBAY CIRCUIT" };')
 ex('map>=10','map>=12')
 ex('v10BestLap[4]','v10BestLap[6]')
 ex('slot>=0 && slot<4','slot>=0 && slot<6')
 ex('static void buildTrack(int which)','''#include "extra42_data.h"
 static void xBuild(void),xDraw(void),xTexture(int),xCollide(Car*);
 static void buildTrack(int which)''')
 ex('&trackDefs[which]','&trackDefs[which<4?which:0]')
 ex('which<=3);','which<=5);')
 ex('if(which==3){npts=WC_N','if(which>=4){npts=392;for(i=0;i<npts;i++){roadX[i]=xPath[which-4][i][0]/64.f;roadZ[i]=xPath[which-4][i][1]/64.f;}}else if(which==3){npts=WC_N')
 ex('if(which==3){for(i=0;i<npts;i++)roadH','if(which>=4){for(i=0;i<npts;i++)roadH[i]=xPath[which-4][i][2]/64.f;}else if(which==3){for(i=0;i<npts;i++)roadH')
 ex('if(mapId==WC_MAP){wcBuild','if(X_MAP){xBuild();return;}if(mapId==WC_MAP){wcBuild')
 ex('if(mapId==3||mapId==WC_MAP','if(X_MAP||mapId==3||mapId==WC_MAP')
 ex('h0=roadH[(i+npts-1)%npts];','if(X_MAP)return roadH[i]+t*(roadH[j]-roadH[i]);h0=roadH[(i+npts-1)%npts];')
 ex('if(mapId==3){\n            pitchG','if(X_MAP){pitchG=roadSl[i]*(c->sn*nrmZ[i]+c->cs*nrmX[i]);rollG=0;}if(mapId==3){\n            pitchG')
 ex('forestTex(0);hTexture(0);','xTexture(0);forestTex(0);hTexture(0);')
 ex('daTexture(DA_IS_MAP(mapId));','daTexture(DA_IS_MAP(mapId));xTexture(mapId);')
 ex('if(mapId==3||mapId==4||mapId==2)wcStep','if(X_MAP||mapId==3||mapId==4||mapId==2)wcStep')
 ex('mapId==WC_MAP||mapId==3||','X_MAP||mapId==WC_MAP||mapId==3||')
 ex('if(mapId==3) dtCollide','if(X_MAP)xCollide(&cars[i]);if(mapId==3) dtCollide')
 ex('useTex(themeSky[mapId])','useTex(X_MAP?TX_SKY_FOREST:themeSky[mapId])')
 ex('mapId!=WC_MAP)drawGround','mapId!=WC_MAP && !X_MAP)drawGround')
 ex('if(mapId==WC_MAP){wcDrawRoad','if(X_MAP){xDraw();return;}if(mapId==WC_MAP){wcDrawRoad')
 ex('mapId==3?roadH[0]','(mapId==3||X_MAP)?roadH[0]')
 ex('#include "deserttown.h"','#include "deserttown.h"\n#include "extra42.h"')
 ex('if(mapId==WC_MAP)wcDrawScene();','if(X_MAP){}else if(mapId==WC_MAP)wcDrawScene();')
 ex('if((mapId==2 || mapId==4 || mapId==3','if((X_MAP || mapId==2 || mapId==4 || mapId==3')
 ex('trackLen[4];','trackLen[6];')
 ex('trackLen[3]=trackTotal;','trackLen[3]=trackTotal;buildTrack(4);trackLen[4]=trackTotal;buildTrack(5);trackLen[5]=trackTotal;')
 ex('v10TrackOrder[4]={0,2,1,3}','v10TrackOrder[6]={0,2,1,3,4,5}')
 ex('v10TrackDesc[4][5]','v10TrackDesc[6][5]')
 ex('"TIGHT CORNERS",""}','''"TIGHT CORNERS",""},
     {"DOWNTOWN","EXPRESSWAY","SHOPPING MALL","AND TUNNEL",""},
     {"RACE CIRCUIT","PIT STRAIGHT","HAIRPIN AND","RIVER BRIDGE",""}''')
 ex('j<4;j++)if(v10TrackOrder','j<6;j++)if(v10TrackOrder')
 ex('(j+step+4)%4','(j+step+6)%6')
 ex('static void wcThumbDraw','''static void xPreview(int m,int x,int y,int w,int h){
  int a,b,i;
  hrect(x,y,w,h,C15(25,34,42));
  for(i=0;i<w;i+=8)hrect(x+i,y,1,h,C15(38,48,56));
  for(i=0;i<h;i+=8)hrect(x,y+i,w,1,C15(38,48,56));
  for(i=391;i>=0;i--){
   const short *p=xPath[m-4][i];
   a=x+w/2+p[0]*(h-7)/41000;b=y+h/2+p[1]*(h-7)/41000;
   hdisc(a,b,i?(w>40?1:0):2,i?COL_CREAM:COL_YEL);
  }
 }
 static void wcThumbDraw''')
 ex('j<40;j++)for(i=0;i<56;i++)','j<40;j++)for(i=0;i<36;i++)')
 ex('src[j*64+i*64/56]','src[j*64+i*64/36]')
 ex('hCarPic(8,31,V10_PIC_W','if(mapSel>=4)xPreview(mapSel,8,31,104,64);else hCarPic(8,31,V10_PIC_W')
 ex('i<4;i++){\n        m=v10TrackOrder','i<6;i++){\n        m=v10TrackOrder')
 ex('x=4+i*63;','x=3+i*42;')
 ex('x,122,60,44','x,122,40,44')
 ex('x+2,124,56,40','x+2,124,36,40')
 ex('wcThumbDraw(x+2,124','if(m>=4)wcThumbDraw(x+2,124,xThumb[m-4],sel?0:3);else wcThumbDraw(x+2,124')
 ex('i<4;i++)if(tx>=4+i*63 && tx<64+i*63','i<6;i++)if(tx>=3+i*42 && tx<43+i*42')

 outputs={'main.c':m,'maps.h':maps,'drivers.h':d,'audio.h':au}
 if not a.staged:
  for n in ('extra42.h','extra42_data.h','cars.h','skins.h','carimgs.h','carinterior.h','track_menu_art.h','gasstation.h','gasstation_render.h','gasstation_art.h','arena_score.h','parkinglot.h','parkinglot_render.h','parkinglot_art.h','roof_metal.h','watercanal_data.h','watercanal_art.h','watercanal.h','derby_bsp.h','derby_bsp_data.h','derby_bsp_art.h','derby_bsp_render.h','desertdata.h','deserttown.h'):outputs[n]=(P/n).read_text(encoding='utf-8')
 if a.check:print('All source patterns matched; no files written.');sys.exit(0)
 if not a.staged:
  backup=R/'before_v10';backup.mkdir(exist_ok=False)
  for n in outputs:
   if (R/n).exists():shutil.copy2(R/n,backup/n)
 for n,v in outputs.items():(R/n).write_text(v,encoding='utf-8')
 print('V44 applied: native map revisions, branches and visible build ID.')
except (OSError,RuntimeError) as e:print('ERROR:',e,file=sys.stderr);sys.exit(1)

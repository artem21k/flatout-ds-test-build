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
 # V26: room and branch are drivable without changing lap progress.
 m=once(m,'static float wcSurface(int i,float x,float z);','static float wcSurface(int i,float x,float z);\nstatic float wcDriveDistance2(int i,float x,float z,float original);','V26 drive-area prototype')
 m=once(m,'c->nearD=bd;','c->nearD=bd;\n    if(mapId==WC_MAP)c->nearD=wcDriveDistance2(best,c->x,c->z,bd);','V26 branch and room grip')
 # V23 HUD and DS-specific renderer load shedding (race map IDs unchanged).
 m=once(m,'"WATER CANAL 1"','"WATER CANAL"','Water Canal name')
 m=once(m,'else siprintf(b,"%s  %s",TESTRUN?"TEST":"RALLY",mapName[mapId]);','else siprintf(b,"%s",mapName[mapId]);','race HUD map name only')
 m=once(m,'if(gmode!=GM_DERBY)drawGround(ex,ez);','if(gmode!=GM_DERBY && mapId!=WC_MAP)drawGround(ex,ez);','Water Canal low-cost backing')
 m=once(m,'if(lodArr[k]==0) lodArr[k]=1;','if(lodArr[k]==0) lodArr[k]=1;\n            if((mapId==WC_MAP || (DA_IS_MAP(mapId) && (d2>18.0f*18.0f || perfLevel>=1))) && lodArr[k]<2) lodArr[k]=2;','Water Canal and Derby opponents low-poly LOD')

 # V27: clearly visible ROM revision, branch lines on map, and avoid multi-step catchup on expensive maps.
 m=once(m,'BUILD 8','V31 BUILD','V27 visible revision')
 m=once(m,'static int perfLevel, perfLag=1, perfBad, perfGood, perfMin, perfProbe;','static int perfLevel, perfLag=1, perfBad, perfGood, perfMin, perfProbe;\nstatic int v27FrameTicks=547;','V27 frame measurement')
 m=once(m,'if(lag<1) lag=1; else if(lag>4) lag=4;','if(tk>0) v27FrameTicks=(v27FrameTicks*3+tk)/4;\n            if(lag<1) lag=1; else if(lag>4) lag=4;','V27 raw timer')
 m=once(m,'    hArrow(mapOx+p->x*mapS','    if(mapId==WC_MAP||gmode==GM_DERBY){siprintf(b,"V31 %d FPS",32800/(v27FrameTicks>0?v27FrameTicks:1));htextS(10,145,b,COL_CREAM,1);}\n    hArrow(mapOx+p->x*mapS','V27 HUD FPS')
 m=once(m,'        for(i=0;i<npts;i++) hdisc((int)(mapOx+roadX[i]*mapS),(int)(mapOy+roadZ[i]*mapS),2,','''        static u16 wcMini[112][116];
        static int wcCached;
        if(mapId==WC_MAP && wcCached){
            for(i=0;i<112;i++) memcpy(hudBuf+(28+i)*HUDW+8,wcMini[i],sizeof wcMini[i]);
        }else{
        for(i=0;i<npts;i++) hdisc((int)(mapOx+roadX[i]*mapS),(int)(mapOy+roadZ[i]*mapS),2,''','Cache road')
 m=once(m,'/* start / finish */','''/* start / finish */
        if(mapId==WC_MAP){
            for(i=0;i<112;i++) memcpy(wcMini[i],hudBuf+(28+i)*HUDW+8,sizeof wcMini[i]);
            wcCached=1;
        }
        }''','Cache complete')
 m=once(m,'hudGameB(); hudPresent(); hudStage=0; hudTimer=4;', '''hudGameB();
            if(mapId==WC_MAP) hudStage=2;
            else {hudPresent(); hudStage=0; hudTimer=4;}
        } else if(hudStage==2){
            hudPresent(); hudStage=0; hudTimer=3;''','Spread HUD cost')

 m=once(m,'if(perfLevel>=PERF_CATCHUP && perfLag>=2){ int ex=perfLag-1; if(ex>2) ex=2;','if(perfLevel>=PERF_CATCHUP && perfLag>=2){ int ex=perfLag-1; if(ex>((mapId==WC_MAP||gmode==GM_DERBY)?1:2)) ex=((mapId==WC_MAP||gmode==GM_DERBY)?1:2);','V27 catch-up cap')
 # V28 fence reuses Harvest atlas; its declarations must precede the arena renderer.
 m=once(m,'#include "derby_bsp_render.h"\nstatic void drawArena(void){daDrawArena();}\n\n#include "maps.h"','static void daDrawArena(void);\nstatic void drawArena(void){daDrawArena();}\n\n#include "maps.h"\n#include "derby_bsp_render.h"','V28 renderer dependency order')
 outputs={'main.c':m,'maps.h':maps,'drivers.h':d,'audio.h':au}
 if not a.staged:
  for n in ('cars.h','skins.h','carimgs.h','carinterior.h','track_menu_art.h','gasstation.h','gasstation_render.h','gasstation_art.h','arena_score.h','parkinglot.h','parkinglot_render.h','parkinglot_art.h','roof_metal.h','watercanal_data.h','watercanal_art.h','watercanal.h','derby_bsp.h','derby_bsp_data.h','derby_bsp_art.h','derby_bsp_render.h','desertdata.h','deserttown.h'):outputs[n]=(P/n).read_text(encoding='utf-8')
 if a.check:print('All source patterns matched; no files written.');sys.exit(0)
 if not a.staged:
  backup=R/'before_v10';backup.mkdir(exist_ok=False)
  for n in outputs:
   if (R/n).exists():shutil.copy2(R/n,backup/n)
 for n,v in outputs.items():(R/n).write_text(v,encoding='utf-8')
 print('V31 applied: native map revisions, branches and visible build ID.')
except (OSError,RuntimeError) as e:print('ERROR:',e,file=sys.stderr);sys.exit(1)

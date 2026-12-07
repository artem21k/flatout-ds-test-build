#!/usr/bin/env python3
"""Install generated model pack into a local copy of the matching FlatOut DS repository.
No dependencies beyond Python 3. Backups and exact-pattern checks before any files are written.
"""
import argparse, pathlib, re, shutil, sys
P=pathlib.Path(__file__).resolve().parent
parser=argparse.ArgumentParser();parser.add_argument('repo',nargs='?',default='.');parser.add_argument('--check',action='store_true');a=parser.parse_args();R=pathlib.Path(a.repo).resolve()
def read(n):return (R/n).read_text(encoding='utf-8')
def once(s,old,new,label):
 if s.count(old)!=1:raise RuntimeError(f'{label}: expected exactly one matching block, found {s.count(old)}. No files changed.')
 return s.replace(old,new,1)
try:
 m=read('main.c');d=read('drivers.h');au=read('audio.h');original=read('cars.h')
 if '#define NCARDEF 10' not in original:raise RuntimeError('Expected original 10-car cars.h. Restore original headers before installing.')
 # New base models and custom skins must not overlap. Keep 8 VRAM texture slots.
 m=once(m,'if(id>=16) return skinData[id-16];','if(id>=64 && id-64<SK_COUNT) return skinData[id-64];','skinPtr custom IDs')
 m=once(m,'?16+dv->skin[m3]:c->model','?64+dv->skin[m3]:c->model','initCar skin IDs')
 m=once(m,'{ 30.0f,36.0f,52.0f,58.0f,70.0f,64.0f,38.0f,100.0f,73.0f,69.0f }','{ 30.0f,36.0f,52.0f,58.0f,70.0f,64.0f,38.0f,100.0f,73.0f,69.0f,36.0f,30.0f,58.0f,36.0f,69.0f,69.0f,58.0f,58.0f,36.0f,36.0f,69.0f }','carVmax')
 m=once(m,'{ 1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.3f,1.0f }','{ 1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.3f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f,1.0f }','modelHit')
 # Only Vexter XS is reserved; all other cars selectable. Keep garage indicator on-screen.
 for old,new,n in [('(carSel+i+NCARDEF)%NCARDEF','(carSel+i+NCARPLAY)%NCARPLAY',1),('(carSel+NCARDEF-1)%NCARDEF','(carSel+NCARPLAY-1)%NCARPLAY',2),('(carSel+1)%NCARDEF','(carSel+1)%NCARPLAY',2)]:
  if m.count(old)!=n:raise RuntimeError('Unexpected garage source: '+old)
  m=m.replace(old,new)
 m=once(m,'for(i=0;i<NCARDEF;i++) hrect(90+i*10,164,6,3,i==carSel?COL_YEL:C15(96,96,102));','for(i=0;i<NCARPLAY;i++) hrect(48+i*8,164,5,3,i==carSel?COL_YEL:C15(96,96,102));','garage indicator')
 # Distinct central nose on Bullet GT and Bullet (two mirrored quads per ring).
 m=once(m,'P[i][r][sd][2]=s->b;','P[i][r][sd][2]=s->b; if(i==0 && r==5 && (c->model==4 || c->model==12)) P[i][r][sd][2]+=190;','nose crown')
 old='VX(p0,FU(p0),FV(p0)); VX(p1,FU(p1),FV(p1)); VX(p2,FU(p2),FV(p2)); VX(p3,FU(p3),FV(p3));'
 new='''if(!e && (c->model==4 || c->model==12)){
                int q0[3]={0,(p0[1]+p1[1])/2,d->st[0].b+190};
                int q1[3]={0,(p2[1]+p3[1])/2,d->st[0].b+190};
                VX(p0,FU(p0),FV(p0)); VX(q0,FU(q0),FV(q0)); VX(q1,FU(q1),FV(q1)); VX(p3,FU(p3),FV(p3));
                VX(q0,FU(q0),FV(q0)); VX(p1,FU(p1),FV(p1)); VX(p2,FU(p2),FV(p2)); VX(q1,FU(q1),FV(q1));
            } else { '''+old+' }'
 m=once(m,old,new,'nose cap')
 # Close truck underside with low-cost quads. Do not draw underside again in damage overlay.
 old='if(hoodOnly) return;\n    for(q=0;q+1<rn;q++){'
 new='''if(hoodOnly) return;
    if(c->model==6 && !ov){
        int prev=-1;
        glColor3b(34,34,37);
        for(i=0;i<n;i++){
            if(d->st[i].lod<need) continue;
            if(prev>=0){ VX(P[prev][0][0],1920,960); VX(P[prev][0][1],1920,960); VX(P[i][0][1],1920,960); VX(P[i][0][0],1920,960); }
            prev=i;
        }
    }
    for(q=0;q+1<rn;q++){'''
 m=once(m,old,new,'truck floor')
 # Known spoiler extras: first 3 boxes are blade and supports. Other extras still use original damage logic.
 m=once(m,'if(x->b1>bF-300) g=BG_BUMPF; else if(x->b0<bR+300) g=BG_BUMPR;','if((m==3 || m==8 || m==9 || m==14 || m==16) && k<3) g=BG_SPOIL;\n            else if(x->b1>bF-300) g=BG_BUMPF; else if(x->b0<bR+300) g=BG_BUMPR;','spoiler detachment')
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
 au=once(au,'static const unsigned char engHi[10]={235,250,245,280,265,240,205,285,268,276};','static const u16 engHi[NCARDEF]={235,250,245,280,265,240,205,285,268,276,250,235,265,250,276,276,280,280,250,250,276};\nstatic const unsigned char engModel[NCARDEF]={0,1,2,3,4,5,6,7,4,3,1,0,4,1,3,3,3,3,1,1,3};','engine tables')
 au=once(au,'((p->model==8)?4:((p->model==9)?3:p->model))','engModel[p->model]','race engine mapping')
 au=once(au,'((model==8)?4:((model==9)?3:model))','engModel[model]','garage engine mapping')
 outputs={'main.c':m,'drivers.h':d,'audio.h':au}
 for n in ('cars.h','skins.h','carimgs.h'):outputs[n]=(P/n).read_text(encoding='utf-8')
 if a.check:print('All source patterns matched; no files written.');sys.exit(0)
 backup=R/'before_cars_v3';backup.mkdir(exist_ok=False)
 for n in outputs:shutil.copy2(R/n,backup/n)
 for n,v in outputs.items():(R/n).write_text(v,encoding='utf-8')
 print('Installed 21 car definitions (20 in garage), 39 skins and compatibility fixes. Backups:',backup)
except (OSError,RuntimeError) as e:print('ERROR:',e,file=sys.stderr);sys.exit(1)

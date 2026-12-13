/* Galaxy Mall: 16 independently palettised materials, decoded directly into
   three VRAM slots. The original contents are restored on leaving City. */
static const int mallSlots[3]={TX_PINE,TX_ROAD_DIRT,TX_BLOCK};
static void mallUpload(int active){
 for(int b=0;b<3;b++){
  int id=mallSlots[b],count=b?4:8;
  volatile unsigned short *dst=glGetTexturePointer(texId[id]);
  if(!active){
   DC_FlushRange(texDefs[id].data,count*2048);
   dmaCopy(texDefs[id].data,(void*)dst,count*2048);
   continue;
  }
  for(int k=0;k<count;k++){
   int t=k+(b==0?0:b==1?8:12),off=(k&1)*32+(k>>1)*2048;
   const unsigned short *pal=mallPal+t*16;
   const unsigned char *src=mallTex+t*512;
   for(int y=0;y<32;y++)for(int x=0;x<32;x+=2){
    int v=*src++;dst[off+y*64+x]=pal[v&15];dst[off+y*64+x+1]=pal[v>>4];
   }
  }
 }
}
/* V42. Both courses reuse the active scenery buffer and four existing VRAM slots. */
static const int xSlots[]={TX_ROAD_SAND,TX_GRASS,TX_DIRT,TX_SAND};
static void xTexture(int m){
 static int on;
 if(m<10)m=0;
 if(on==m)return;
 u32 old=vramSetPrimaryBanks(VRAM_A_LCD,VRAM_B_LCD,VRAM_C_LCD,VRAM_D_LCD);
 for(int j=0;j<4;j++){
  int id=xSlots[j];
  const void *src=m?xTiles[4*(m-10)+j]:texDefs[id].data;
  DC_FlushRange(src,8192);dmaCopy(src,glGetTexturePointer(texId[id]),8192);
 }
 if(on==10||m==10)mallUpload(m==10);
 vramRestorePrimaryBanks(old);curTex=-1;on=m;
}
static int xCount;
static inline float edge43(int i,int s){
 return (mapId==10?cEdge:rEdge)[i+(s>0?392:0)][0]*.125f;
}
static void xp42(short *p,int i,float w,float h){
 float aw=fabsf(w),lim=mapId==10?10:9;
 if(aw>6){float e=edge43(i,w>0?1:-1);w=(w<0?-1:1)*(aw>=lim?e+aw-lim:6+(aw-6)*(e-6)/(lim-6));}
 p[0]=(roadX[i]+w*nrmX[i])*64;p[2]=(roadZ[i]+w*nrmZ[i])*64;p[1]=(roadH[i]+h)*64;
}
static void xs42(int i,int j,float a,float b,float c,float d,int t,int l){
 if(xCount>=5800)return;
 XQuad *q=&routeCache.ex.q[xCount++];q->tile=t;q->light=l;
 xp42(q->p[0],i,a,b);xp42(q->p[1],j,a,b);xp42(q->p[2],j,c,d);xp42(q->p[3],i,c,d);
}
static void xf42(int i,float a,float b,float c,float d,int t,int l){
 if(xCount>=5800)return;
 xs42(i,i,a,b,c,d,t,l);
 XQuad *q=&routeCache.ex.q[xCount-1];xp42(q->p[1],i,c,b);xp42(q->p[3],i,a,d);
}
static unsigned char mallBroken[90],mallSeats[90];
static int mallKey(int i,int side){return 2*(i-160)+(side>0);}
static int mallHasSeat(int i,int side){return i>=162&&i<=201&&(i-162)%5==0&&side==((i/5)%2?1:-1);}
static int mallHasGlass(int i,int side){return i>=160&&i<205&&((i-160)/2+(side>0)*3)%7!=5;}
/* Object corners in the local frame of the aisle. */
static void mallPt(short *p,int i,float x,float y,float z){
 p[0]=(roadX[i]+x*nrmX[i]+z*nrmZ[i])*64;
 p[1]=(roadH[i]+y)*64;
 p[2]=(roadZ[i]+x*nrmZ[i]-z*nrmX[i])*64;
}
static void mallQuad(int i,int t,int l,const float *v){
 if(xCount>=5800)return;
 XQuad *q=&routeCache.ex.q[xCount++];q->tile=t;q->light=l;
 for(int a=0;a<4;a++)mallPt(q->p[a],i,v[a*3],v[a*3+1],v[a*3+2]);
}
#define MALLQ(T,L,...) mallQuad(i,T,L,(const float[]){__VA_ARGS__})
static void mallBench(int i,int s){
 int id=mallKey(i,s);
 float x=s*7.6f,z=s*8.42f;
 MALLQ(254,id,x,.58,-1.65,x,.58,1.65,z,.58,1.65,z,.58,-1.65);
 MALLQ(253,id,x,.40,-1.65,x,.40,1.65,x,.58,1.65,x,.58,-1.65);
 MALLQ(254,id,z,.62,-1.65,z,.62,1.65,z,1.25,1.65,z,1.25,-1.65);
 for(int a=-1;a<=1;a+=2){
  float y=a*1.28f;
  MALLQ(252,id,x,-.22,y,z,-.22,y,z,.58,y,x,.58,y);
  MALLQ(252,id,z,.43,y,z,.43,y+.14,z,1.28,y+.14,z,1.28,y);
 }
}
static void mallPlanet(int i){
 /* Banded sphere and tilted annulus. The lowest point is 4.8 m up. */
 static const float r[]={.06f,.98f,1.25f,.98f,.06f},h[]={4.8f,5.31f,6.05f,6.79f,7.3f};
 for(int k=0;k<10;k++){
  float a=k*.62831853f,b=a+.62831853f,x=cosf(a),y=sinf(a),u=cosf(b),v=sinf(b);
  for(int j=0;j<4;j++){
   float A=r[j],B=r[j+1];
   MALLQ(255,12+j,A*x,h[j],A*y,A*u,h[j],A*v,B*u,h[j+1],B*v,B*x,h[j+1],B*y);
  }
  MALLQ(255,16,1.5*x,6+.45*x,1.5*y,1.5*u,6+.45*u,1.5*v,2.25*u,6+.675*u,2.25*v,2.25*x,6+.675*x,2.25*y);
 }
 xf42(i,-.045,7.3,.045,10.1,-1,8);
}
static void mallBuild(int i){
 int j=i+1,n=i-160,atrium=(n>=15&&n<40);
 float H=atrium?10:8;
 xs42(i,j,-6,0,6,0,12,(n%6<3)?214:184);
 xs42(i,j,-6,H,6,H,atrium?-1:13,atrium?9:255);
 for(int s=-1;s<=1;s+=2){
  int bay=n/2+(s>0?3:0),key=mallKey(i,s),facade=bay%7;
  int tx=facade==5?22:(facade==6?20:16+((bay*3+n%2)%4));
  xs42(i,j,6*s,0,10*s,0,12,163+20*(n%2));
  xs42(i,j,6*s,H,10*s,H,13,249);
  xs42(i,j,10*s,0,10*s,3.5,tx,facade==5?166:239);
  if(facade!=5)xs42(i,j,9.47*s,0,9.47*s,.42,23,165);
  if(mallHasGlass(i,s))xs42(i,j,9.4*s,.02,9.4*s,3.5,27,key);
  xs42(i,j,10*s,3.5,9.25*s,3.5,14,201);
  xs42(i,j,9.25*s,3.5,9.25*s,4.38,facade==5?23:24+(bay%3),255);
  xs42(i,j,9.25*s,4.38,8.8*s,4.38,13,235);
  xs42(i,j,8.8*s,4.38,8.8*s,5.25,23,255);
  xs42(i,j,10*s,5.25,10*s,H,(bay%3)?21:14,205);
  xs42(i,j,8.8*s,5.25,10*s,5.25,14,215);
  if(!(n%2))xf42(i,9.4*s,0,10*s,3.5,14,217);
  if(!(n%4)){
   xf42(i,8.8*s,4.38,9.3*s,H,14,238);
   xs42(i,j,8.8*s,5.25,8.8*s,H,14,210);
   xf42(i,5.95*s,H-.45,6.12*s,H,-1,8);
  }
  if(mallHasSeat(i,s))mallBench(i,s);
 }
 if(atrium&&n%3==0)xf42(i,-6,H-.28,6,H,-1,8);
 if(n==15||n==40)xf42(i,-10,8,10,10,23,220);
 if(n==20||n==34)mallPlanet(i);
 else if(n%4==1){
  float dx=(n%8==1?-1.75f:1.75f);xf42(i,dx-1.05,H-3.55,dx+1.05,H-.12,15,255);
  xf42(i,dx-1.13,H-.15,dx+1.13,H,-1,8);
 }
 if(n==0||n==44){
  int end=n?j:i;
  xf42(end,-10,5.7,10,8,23,251);
  for(int s=-1;s<=1;s+=2)xf42(end,9.4*s,0,10*s,5.7,14,222);
 }
}
#undef MALLQ
static void mallHit(Car *c,int i,float d,float along){
 if(i<159||i>205||fabsf(d)<5.6f)return;
 int side=d>0?1:-1;
 int k=along<0?i-1:i,glass=0,seat=0;
 if(mallHasGlass(k,side)&&c->y<roadH[k]+3.5f){
  int key=mallKey(k,side);
  float a=edge43(k,side),b=edge43(k+1,side);
  float limit=6+.85f*(a+(b-a)*clampf((along<0?1:0)+along*.174f,0,1)-6);
  if(!mallBroken[key]&&fabsf(d)+c->cr>=limit){mallBroken[key]=1;glass=1;}
 }
 if(mallHasSeat(i,side)&&fabsf(along)<1.65f+c->cr&&fabsf(fabsf(d)-8.01f)<.41f+c->cr&&c->y<roadH[i]+1.26f){
  int key=mallKey(i,side);
  if(!mallSeats[key]){mallSeats[key]=1;seat=1;}
 }
 if(glass||seat){
  float f=seat?.91f:.975f;c->vx*=f;c->vz*=f;
  for(int a=-2;a<=2;a++)spawnPart(glass?PT_SPARK:PT_DUST,c->x,c->y+.8f,c->z,a*1.9f,3+a*.6f,-a*1.4f,.38f);
#ifndef HOST_TEST
  sfxAt(glass?SFX_IMPACT_PARTICLE_4:SFX_IMPACT_WOOD_1,c->x,c->z,90.f,36.f);
#endif
 }
}
static void xBuild(void){
 memset(mallBroken,0,sizeof mallBroken);memset(mallSeats,0,sizeof mallSeats);
 int city=mapId==10;
 int wall=0;xCount=0;
 for(int i=0;i<npts;i++){
  int j=(i+1)%npts,k=(i+4)%npts;
  int tunnel=(i>=337&&i<380),mall=i>=160&&i<205,fly=i>=54&&i<143;
  int bridge=i>=274&&i<294;
  routeCache.ex.first[i]=xCount;
  if(city)while(wall<sizeof(cBlocks)/sizeof(cBlocks[0]) && cBlocks[wall][0]==i){
   const short *v=cBlocks[wall++];
   if(xCount>=5800)break;
   XQuad *q=&routeCache.ex.q[xCount++];q->tile=v[6];q->light=162+wall%5*17;
   for(int a=0;a<4;a++){
    int b=(a==1||a==2)?3:1;
    q->p[a][0]=v[b]*4;q->p[a][2]=v[b+1]*4;q->p[a][1]=a<2?-384:v[5]*64;
   }
  }
  if(city&&mall){mallBuild(i);continue;}
  for(int s=-1;s<=1;s+=2){
   int high=(city?cEdge:rEdge)[i+(s>0?392:0)][1];
   int stand=s<0?(i<25||i>=352||(i>=32&&i<51)||(i>133&&i<155)):((i>318&&i<390)||(i>=55&&i<77)||(i>=24&&i<=44));
   int pit=s>0&&(i<22||i>=390);
   if(city){
    int park=(i>=31&&i<46&&s<0)||(i>=290&&i<311&&s>0);
    int w=10*s;
    xs42(i,j,6*s,0,w,0,4,tunnel?111:155);
    xs42(i,j,w,0,w,tunnel?5:1.2,tunnel?5:4,tunnel?172:230);
    if(tunnel){
     if(!(i%3))xf42(i,w,0,w+s*.42f,5,4,180);
    }else if(park){
     xs42(i,j,w,1.2,w*2,2,4,180);
     xf42(i,10*s,1,18*s,10+i%4,10,233);
    }else if(fly){
     xs42(i,j,w,0,w,-1,5,132);
     if(i%5==0){
      float top=13+((i/5)%4)*6;
      xs42(i,(i+5)%npts,32*s,-11,32*s,top,2,139);
      xf42(i,32*s,-11,43*s,top,0,151);
     }
     if(i%6==0){
      xf42(i,10*s,1,10.25*s,7,4,160);
      xf42(i,10*s,6.7,8.6*s,7,4,196);
     }
    }else if(i%14<11||i<22||i>380){
     int t=(i/6+(s>0))%3,H=10+high/3;
     xs42(i,j,w,1.2,w,5,i%6<4?8:6,236);
     xs42(i,j,w,5,w,H,t,205);
     if(i%14==0||i%14==10)xf42(i,w,1,16*s,H,t,154);
     if(i%7==0)xf42(i,w,5,8.5*s,9,i%2?3:11,255);
     if(i>=257&&i<267&&s<0){
      xs42(i,j,w,4,8*s,4,4,205);
      xs42(i,j,8*s,4,8*s,4.65,11,241);
     }
    }else{
     xs42(i,j,w,1.2,24*s,1.2,4,178);
     xs42(i,j,w,1.2,w,1.45,5,171);
    }
   }else{
    int w=9*s,curve=fabsf(wrapa(trkH[k]-trkH[i]))>.18f;
    xs42(i,j,6*s,0,6.44f*s,.035,curve?-1:4,curve?(i%2?1:2):230);
    int sand=(i>38&&i<95)||(i>128&&i<163)||(i>174&&i<220)||(i>249&&i<273)||(i>295&&i<314);
    xs42(i,j,6.44f*s,.035,w,0,sand?-1:4,sand?5:191);
    xs42(i,j,w,0,w,1.25,(i%7<2)?3:5,238);
    if(pit){
     xs42(i,j,w,0,18*s,0,4,187);
     xs42(i,j,18*s,0,18*s,5,1,231);
     xs42(i,j,18*s,5,16*s,5,5,153);
     xs42(i,j,16*s,5,16*s,10,0,219);
     xs42(i,j,16*s,10,13*s,10,5,171);
     if(!(i%4))xf42(i,18*s,0,23*s,10,8,170);
    }else if(stand){
     xs42(i,j,10*s,9,10*s,9.6,3,220);
     xs42(i,j,10*s,1,20*s,7,2,225);
     xs42(i,j,20*s,7,20*s,10,9,190);
     xs42(i,j,20*s,10,10*s,9,5,149);
     if(i%3==0)xf42(i,10*s,1,10.3f*s,9,8,186);
    }else if((i>=54&&i<77)||(i>=108&&i<125)){
     xs42(i,j,10*s,0,10*s,5,1,226);
     xs42(i,j,10*s,5,10*s,10,0,215);
     xs42(i,j,10*s,10,8*s,10,5,165);
     if(i%4==0)xf42(i,10*s,0,17*s,10,8,164);
    }else if(bridge){
     xs42(i,j,w,-2,55*s,-2,-1,3);
     if(i%4==0)xf42(i,w,0,10*s,7,8,202);
    }else{
     xs42(i,j,w,0,22*s,3,-1,4);
     xs42(i,j,22*s,3,39*s,9,-1,6);
     if(high>7)xs42(i,j,39*s,9,53*s,10+high*.35f,-1,4);
     if(i%3==0)xf42(i,11*s,0,21*s,7+i%5,10,235);
     if(curve&&i%3==0)xs42(i,j,w,1.25,w,2.75,6,246);
    }
   }
  }
  if((city&&i>=269&&i<276)||(!city&&i>=380&&i<384)){
   xs42(i,j,-13,6,13,6,5,169);
   if(i==269||i==275||i==380||i==383)xf42(i,-13,6,13,city?8:10,city?4:0,210);
   for(int s=-1;s<=1;s+=2)xs42(i,j,11*s,0,11*s,7,4,174);
  }

  if(city&&tunnel){
   float h=tunnel?5:7;
   xs42(i,j,-10,h,10,h,tunnel?5:9,tunnel?176:228);
   if(i%4==0)xs42(i,j,-.45,h-.05,.45,h-.05,-1,2);
  }
  if(city&&(i==58||i==109||i==138)){
   xf42(i,-6,5,6,8,7,255);xf42(i,-10,4.7,10,5,4,158);
   for(int s=-1;s<=1;s+=2)xf42(i,9.65f*s,0,10*s,5,4,166);
  }
  if(!city&&bridge){
   for(int s=-1;s<=1;s+=2)xs42(i,j,9*s,6.5,9*s,7,8,203);
   if(i%4==0)xf42(i,-9,6.5,9,7,8,181);
  }
  if(!city&&(i==53||i==112||i==293)){
   xf42(i,-9,5,9,7,11,255);
   for(int s=-1;s<=1;s+=2)xf42(i,9*s,0,9.45f*s,7,8,198);
  }
 }
 routeCache.ex.first[npts]=xCount;
}
static void xCollide(Car *c){
 int i=c->idx;
 float nx=nrmX[i],nz=nrmZ[i],d=(c->x-roadX[i])*nx+(c->z-roadZ[i])*nz;
 int side=d>0?1:-1;
 float along=(c->x-roadX[i])*nz-(c->z-roadZ[i])*nx;
 if(mapId==10)mallHit(c,i,d,along);
 int j=(i+(along>0?1:npts-1))%npts;
 float t=clampf(fabsf(along)*.174f,0,1);
 float pen=fabsf(d)+c->cr-((1-t)*edge43(i,side)+t*edge43(j,side));
 if(pen<=0)return;
 if(d<0){nx=-nx;nz=-nz;}
 c->x-=nx*pen;c->z-=nz*pen;
 float v=c->vx*nx+c->vz*nz;
 if(v>0){
  c->vx-=1.22f*v*nx;c->vz-=1.22f*v*nz;
  if(v>4){hitSrc=SRC_WALL;tumbleHit(c,nx,nz,v*1.3f,.15f,WALL_FLIP);hitFx(c,(v-4)*.25f,nx,nz);}
 }
}
static void xDraw(void){
 int ids[52],n=0,p=cars[playerIdx].idx;
 useTex(TX_ROAD_SAND);
 for(int k=-24;k<=24;k++){
  int i=(p+npts+k)%npts;
  if(!inView(segCx[i],segCz[i],24))continue;
  ids[n++]=i;
  if(i && !(mapId==10&&i>=160&&i<205))drawRoadSeg(i);
 }
 useTex(TX_START);drawRoadSeg(0);
 glPushMatrix();mtxS(inttof32(64),inttof32(64),inttof32(64));
 for(int group=0;group<((mapId==10&&p>=136&&p<=228)?7:4);group++){
  useTex(group>=4?mallSlots[group-4]:group?xSlots[group]:TX_WHITE);glBegin(QUADS_MODE);
  for(int a=0;a<n;a++){
   int i=ids[a];
   for(int k=routeCache.ex.first[i];k<routeCache.ex.first[i+1];k++){
    XQuad *q=&routeCache.ex.q[k];int t=q->tile,l=q->light;
    if((t>=252?0:t>=24?6:t>=20?5:t>=12?4:1+(t>>2))!=group)continue;
    if(t==27){if(mallBroken[l])continue;l=182;}
    if(t>=252&&t<=254){
     if(mallSeats[l])continue;
     l=t==254?10:t==253?11:8;
    }
    if(!group&&l>=8){
     static const unsigned char rgb[][3]={{60,55,54},{93,139,162},{181,96,47},{110,48,24},{134,50,27},{206,96,41},{249,171,72},{255,215,140},{255,230,166}};
     const unsigned char *c=rgb[l-8];glColor3b(c[0],c[1],c[2]);
    }else if(!group){if(l==1)glColor3b(207,42,29);else if(l==3)glColor3b(50,122,161);else if(l==4)glColor3b(117,141,68);else if(l==5)glColor3b(176,149,104);else if(l==6)glColor3b(81,103,57);else glColor3b(234,231,219);}
    else glColor3b(l,l,l);
    int cell=group==4?t-12:t&3;int u=8+512*(cell&1),v=8+512*(cell>>1);
    for(int b=0;b<4;b++){short *r=q->p[b];tv(u+((b==1||b==2)?496:0),v+(b<2?496:0),r[0],r[1],r[2]);}
   }
  }
  glEnd();
 }
 glPopMatrix(1);
}

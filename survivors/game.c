typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed short s16; typedef int s32;
#define REG(a) (*(volatile u16*)(a))
#define DISPCNT REG(0x04000000)
#define VCOUNT REG(0x04000006)
#define KEYINPUT REG(0x04000130)
#define BGP ((volatile u16*)0x05000000)
#define OBP ((volatile u16*)0x05000200)
#define BG ((volatile u16*)0x06000000)
#define MAP ((volatile u16*)0x0600F800)
#define OBJ ((volatile u16*)0x06010000)
#define OAM ((volatile u16*)0x07000000)
#define A 1
#define B 2
#define SELECT 4
#define START 8
#define RIGHT 16
#define LEFT 32
#define UP 64
#define DOWN 128
#define R 256
#define L 512
#define EN 36
#define PN 32
#define WN 6
#define FXN 8
#define GN 36
#define RGB(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define ABS(x) ((x)<0?-(x):(x))
static const u8 font[37][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,4,4,0,4,4,0}};
static const char * const names[]={"BULBASAUR","CHARMANDER","SQUIRTLE"};
static const u8 species[]={1,4,7,19,41,16,25,94,2,5,8,3,6,9};
static u8 raw[2048], pix[1024];
static u16 shadow[128*4] __attribute__((aligned(4))), tilemap[32*32] __attribute__((aligned(4)));
typedef struct {s16 x,y; u8 hp,type,active,flash;} Enemy;
typedef struct {s16 x,y,dx,dy;u8 life,active,pierce,last,damage,kind;} Shot;
typedef struct {s16 x,y;u8 active,value;} Gem;
static Enemy e[EN]; static Shot p[PN]; static Gem g[GN];
static int px,py,hp,maxhp,level,xp,need,kills,ticks,cd,power,delay,speed,starter,form,iframes,selection,mode, boss_spawn,boss_dead,oi,prev,choice[3];
static u32 rng;
static u8 weapon[WN], passive[WN], evolved[WN], cooldown[WN];
static int choice_count, magnet, area_bonus, evolution_count;
typedef struct {s16 x,y; u8 life,kind;} Fx;
static Fx fx[FXN];
static const char * const weapon_names[]={"STARTER SHOT","SWIFT","THUNDERBOLT","RAZOR LEAF","ROCK SLIDE","SHADOW BALL"};
static const char * const starter_weapon[]={"SEED SHOT","EMBER","WATER GUN"};
static const char * const passive_names[]={"POWER BAND","QUICK CLAW","SWIFT BOOTS","FOCUS BAND","MAGNET","WIDE LENS"};
static const char * const evo_names[]={"ELEMENT BURST","STAR STORM","THUNDER CHAIN","LEAF CYCLONE","ROCK AVALANCHE","SHADOW NOVA"};
static const u8 base_delay[]={38,56,84,64,96,70};
static const u8 base_damage[]={2,2,3,2,4,3};
static int weapon_delay(int k){int d=base_delay[k]-(weapon[k]-1)*3-passive[1]*5-evolved[k]*8;if(k==0&&starter==0)d-=8;return d<10?10:d;}
static int weapon_damage(int k){return base_damage[k]+(k==0&&starter==1)+(weapon[k]-1)+passive[0]+evolved[k]*3;}
static const char *weapon_name(int k){return evolved[k]?evo_names[k]:k==0?starter_weapon[starter]:weapon_names[k];}
static void stats(void){power=weapon_damage(0);delay=weapon_delay(0);speed=2+passive[2];magnet=25+passive[4]*12;area_bonus=passive[5]*5;}

static u32 rng_next(void){rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;return rng;}
static void wait_vblank(void){while(VCOUNT>=160){} while(VCOUNT<160){}}
static void lz(const u8*s,u8*d){unsigned n=s[1]|(s[2]<<8)|(s[3]<<16),i=0;s+=4;while(i<n){unsigned f=*s++,j;for(j=0;j<8&&i<n;j++,f<<=1){if(f&128){unsigned a=*s++,b=*s++,len=(a>>4)+3,back=((a&15)<<8)+b+1;while(len--&&i<n){d[i]=d[i-back];i++;}}else d[i++]=*s++;}}}
static unsigned source_pixel(int x,int y){unsigned k=((y>>3)*8+(x>>3))*32+(y&7)*4+((x&7)>>1);return (raw[k]>>((x&1)*4))&15;}
static void load_mon(int slot,int id){const u32 *st=(const u32*)0x082350AC,*pt=(const u32*)0x0823730C;int x,y,l=64,r=0,t=64,b=0,w,h,ow,oh,ox,oy,k; lz((const u8*)st[id*2],raw);for(y=0;y<64;y++)for(x=0;x<64;x++)if(source_pixel(x,y)){if(x<l)l=x;if(x>r)r=x;if(y<t)t=y;if(y>b)b=y;} w=r-l+1;h=b-t+1; if(w<1||h<1)return;ow=(w+1)>>1;oh=(h+1)>>1;ox=(32-ow)>>1;oy=(32-oh)>>1;for(k=0;k<1024;k++)pix[k]=0;for(y=0;y<oh;y++)for(x=0;x<ow;x++)pix[(y+oy)*32+x+ox]=source_pixel(l+x*2,t+y*2);for(y=0;y<32;y++)for(x=0;x<32;x+=4){k=((y>>3)*4+(x>>3))*16+(y&7)*2+((x&7)>>2);OBJ[slot*256+k]=pix[y*32+x]|(pix[y*32+x+1]<<4)|(pix[y*32+x+2]<<8)|(pix[y*32+x+3]<<12);}lz((const u8*)pt[id*2],raw);for(k=0;k<16;k++)OBP[slot*16+k]=raw[k*2]|(raw[k*2+1]<<8);}
static void solid_tile(int id,int c){int i;u16 v=c*0x1111;for(i=0;i<16;i++)BG[id*16+i]=v;}
static void text(int x,int y,const char *s){while(*s&&x<30){int c=*s++,v=0;if(c>='A'&&c<='Z')v=c-'A'+1;else if(c>='0'&&c<='9')v=c-'0'+27;else if(c==':')v=37;tilemap[y*32+x++]=v;}}
static void num(int x,int y,int n,int digits){int i,j;for(i=0;i<digits;i++){int q=0;while(n>=10){n-=10;q++;}j=x+digits-i-1;tilemap[y*32+j]=27+n;n=q;}}
static void clear_map(int arena){int x,y;for(y=0;y<32;y++)for(x=0;x<32;x++)tilemap[y*32+x]=(arena&&y>=2&&y<20)?(38+((x^y)&1)):0;}
static void sprite(int x,int y,int tile,int pal,int size,int flip){if(oi>=128)return;int a=oi++*4;shadow[a]=(y&255);shadow[a+1]=(x&511)|(size<<14)|(flip?0x1000:0);shadow[a+2]=tile|(pal<<12);shadow[a+3]=0;}
static void mon(int x,int y,int slot,int flip){sprite(x-16,y-16,slot*16,slot,2,flip);}
static void tiny(int x,int y,int type){sprite(x-4,y-4,224+type,14,0,0);}
static void commit(void){int i;for(i=oi;i<128;i++){shadow[i*4]=0x200;shadow[i*4+1]=0;shadow[i*4+2]=0;shadow[i*4+3]=0;}wait_vblank();*(volatile u32*)0x040000D4=(u32)shadow;*(volatile u32*)0x040000D8=(u32)OAM;*(volatile u32*)0x040000DC=0x84000100;*(volatile u32*)0x040000D4=(u32)tilemap;*(volatile u32*)0x040000D8=(u32)MAP;*(volatile u32*)0x040000DC=0x84000140;}
static void init_video(void){int i,j,x;DISPCNT=0x80;REG(0x04000008)=31<<8;REG(0x04000010)=0;REG(0x04000012)=0;BGP[0]=RGB(2,5,7);BGP[1]=RGB(28,30,31);BGP[2]=RGB(5,11,8);BGP[3]=RGB(6,13,9);solid_tile(0,0);solid_tile(38,2);solid_tile(39,3);for(i=0;i<37;i++)for(j=0;j<8;j++){u32 v=0;if(j<7)for(x=0;x<5;x++)if(font[i][j]&(16>>x))v|=1u<<((x+1)*4);BG[(i+1)*16+j*2]=v;BG[(i+1)*16+j*2+1]=v>>16;}
 for(i=0;i<14;i++)load_mon(i,species[i]);OBP[14*16+1]=RGB(31,22,3);OBP[14*16+2]=RGB(4,31,24);OBP[14*16+3]=RGB(31,8,5);for(i=0;i<3;i++)for(j=0;j<8;j++){u32 v=0;for(x=0;x<8;x++){int d=ABS(x-3)+ABS(j-3);if(d<=(i==1?3:2))v|=(u32)(i+1)<<(x*4);}OBJ[(224+i)*16+j*2]=v;OBJ[(224+i)*16+j*2+1]=v>>16;}
 clear_map(0);oi=0;commit();DISPCNT=0x1140;}
static void start_game(void){int i;for(i=0;i<EN;i++)e[i].active=0;for(i=0;i<PN;i++)p[i].active=0;for(i=0;i<GN;i++)g[i].active=0;for(i=0;i<WN;i++){weapon[i]=passive[i]=evolved[i]=cooldown[i]=0;}for(i=0;i<FXN;i++)fx[i].life=0;weapon[0]=1;px=120;py=88;maxhp=hp=10;level=1;xp=0;need=5;kills=ticks=cd=iframes=evolution_count=0;stats();form=starter;boss_spawn=boss_dead=0;mode=1;}
static void spawn(int boss){int i,side;for(i=boss?EN-1:0;i<(boss?EN:EN-1);i++)if(!e[i].active){side=rng_next()&3;e[i].x=side==0?3:side==1?236:8+((rng_next()&255)%224);e[i].y=side==2?19:side==3?157:20+(rng_next()&127);e[i].type=boss?4:(ticks>=3600?rng_next()&3:rng_next()&1);e[i].hp=boss?100:2+(ticks>=3600)+(ticks>=7200)+(e[i].type==3);e[i].active=1;e[i].flash=0;if(boss)boss_spawn=1;return;}}
static void gem(int x,int y,int val){int i;for(i=0;i<GN;i++)if(!g[i].active){g[i].active=1;g[i].x=x;g[i].y=y;g[i].value=val;return;}xp+=val;}
static int nearest(int x,int y,int skip){int i,k=-1,best=10000;for(i=0;i<EN;i++)if(e[i].active&&i!=skip){int d=ABS(e[i].x-x)+ABS(e[i].y-y);if(d<best){k=i;best=d;}}return k;}
static void hit(int j,int damage){if(!e[j].active)return;if(e[j].hp<=damage){if(e[j].type==4)boss_dead=1;gem(e[j].x,e[j].y,e[j].type==4?10:1);e[j].active=0;kills++;}else{e[j].hp-=damage;e[j].flash=4;}}
static void effect(int x,int y,int kind){int i;for(i=0;i<FXN;i++)if(!fx[i].life){fx[i].x=x;fx[i].y=y;fx[i].kind=kind;fx[i].life=10;return;}}
static void projectile(int dx,int dy,int damage,int pierce,int kind){int i;for(i=0;i<PN;i++)if(!p[i].active){int m=ABS(dx)>ABS(dy)?ABS(dx):ABS(dy);if(!m){dx=1;m=1;}int vx=ABS(dx)*64/m,vy=ABS(dy)*64/m;p[i].x=px*16;p[i].y=py*16;p[i].dx=dx<0?-vx:vx;p[i].dy=dy<0?-vy:vy;p[i].life=65;p[i].last=255;p[i].pierce=pierce;p[i].damage=damage;p[i].kind=kind;p[i].active=1;return;}}
static void area_hit(int x,int y,int radius,int damage,int kind){int i;effect(x,y,kind);for(i=0;i<EN;i++)if(e[i].active){int dx=e[i].x-x,dy=e[i].y-y;if(dx*dx+dy*dy<=radius*radius)hit(i,damage);}}
static void fire_weapon(int w){int k=nearest(px,py,-1),i,damage=weapon_damage(w),ev=evolved[w],lv=weapon[w],dx,dy;if(k<0)return;dx=e[k].x-px;dy=e[k].y-py;
 switch(w){
 case 0:projectile(dx,dy,damage,(starter==2?2:1)+ev*2,starter==0?1:starter==1?2:0);if(ev){projectile(dx-dy,dy+dx,damage,2,2);projectile(dx+dy,dy-dx,damage,2,2);}break;
 case 1:{static const s16 dirs[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};int n=ev?8:2+(lv>=3)+(lv>=5),start=rng_next()&7;for(i=0;i<n;i++){int d=(start+i*(ev?1:2))&7;projectile(dirs[d][0],dirs[d][1],damage,ev?3:1,0);}break;}
 case 2:{int used[EN];for(i=0;i<EN;i++)used[i]=0;int n=1+(lv>=3)+(lv>=5)+ev*3,x=px,y=py;while(n--){int j,best=10000,b=-1;for(j=0;j<EN;j++)if(e[j].active&&!used[j]){int d=ABS(e[j].x-x)+ABS(e[j].y-y);if(d<best){best=d;b=j;}}if(b<0)break;used[b]=1;x=e[b].x;y=e[b].y;effect(x,y,0);hit(b,damage);}break;}
 case 3:area_hit(px,py,24+lv*3+area_bonus+ev*18,damage,1);break;
 case 4:area_hit(e[k].x,e[k].y,14+lv*3+area_bonus+ev*18,damage,2);break;
 case 5:projectile(dx,dy,damage,2+lv/2+ev*3,2);if(ev){projectile(-dy,dx,damage,4,2);projectile(dy,-dx,damage,4,2);projectile(-dx,-dy,damage,4,2);}break;
 }}
/* Choice IDs 0..5 weapons, 6..11 passives, 12..17 evolutions, 18 heal. */
static int eligible(int id){if(id<0||id>18)return 0;if(id<6)return weapon[id]<5;if(id<12)return passive[id-6]<3;if(id<18){int k=id-12;return weapon[k]==5&&passive[k]>0&&!evolved[k];}return 1;}
static void levelup(void){int i,n=0,pool[18];level++;xp-=need;need+=2;if(level==5)form=8+starter;if(level==10)form=11+starter;for(i=0;i<18;i++)if(eligible(i))pool[n++]=i;choice_count=0;/* Ready evolutions are always offered, up to three. */for(i=0;i<n&&choice_count<3;){if(pool[i]>=12){choice[choice_count++]=pool[i];pool[i]=pool[--n];}else i++;}while(n&&choice_count<3){int j=rng_next()%n;choice[choice_count++]=pool[j];pool[j]=pool[--n];}if(choice_count<3)choice[choice_count++]=18;selection=0;mode=2;}
static void choose(int n){if(n<0||n>=choice_count)return;int id=choice[n];if(!eligible(id))return;if(id<6)weapon[id]++;else if(id<12){int k=id-6;passive[k]++;if(k==3){maxhp+=3;hp+=3;}}else if(id<18){evolved[id-12]=1;evolution_count++;}else{hp+=4;if(hp>maxhp)hp=maxhp;}stats();mode=1;}
static void step(int keys){int i,j,dx,dy,interval;ticks++;if(keys&LEFT)px-=speed;if(keys&RIGHT)px+=speed;if(keys&UP)py-=speed;if(keys&DOWN)py+=speed;if(px<8)px=8;if(px>232)px=232;if(py<25)py=25;if(py>151)py=151;if(iframes)iframes--;interval=ticks<1800?55:ticks<3600?42:ticks<7200?30:22;if(ticks==1||ticks%interval==0)spawn(0);if(ticks>=9000&&!boss_spawn)spawn(1);for(i=0;i<FXN;i++)if(fx[i].life)fx[i].life--;for(i=0;i<WN;i++)if(weapon[i]){if(cooldown[i])cooldown[i]--;else{fire_weapon(i);cooldown[i]=weapon_delay(i);}}for(i=0;i<EN;i++)if(e[i].active){Enemy *a=&e[i];dx=px-a->x;dy=py-a->y;if(a->flash)a->flash--;if(((ticks+i)&(a->type==1?1:3))==0){if(dx>0)a->x++;if(dx<0)a->x--;if(dy>0)a->y++;if(dy<0)a->y--;}if(ABS(dx)<10&&ABS(dy)<10&&!iframes){hp-=a->type==4?2:1;iframes=60;if(hp<=0){hp=0;mode=3;return;}}}
 for(i=0;i<PN;i++)if(p[i].active){Shot *a=&p[i];a->x+=a->dx;a->y+=a->dy;int x=a->x>>4,y=a->y>>4;if(!(--a->life)||x<0||x>=240||y<16||y>=160){a->active=0;continue;}for(j=0;j<EN;j++)if(e[j].active&&j!=a->last&&ABS(e[j].x-x)<10&&ABS(e[j].y-y)<10){hit(j,a->damage);a->last=j;if(!--a->pierce)a->active=0;break;}}
 for(i=0;i<GN;i++)if(g[i].active){dx=px-g[i].x;dy=py-g[i].y;if(ABS(dx)<magnet&&ABS(dy)<magnet){g[i].x+=(dx>0?1:dx<0?-1:0)*2;g[i].y+=(dy>0?1:dy<0?-1:0)*2;}if(ABS(dx)<5&&ABS(dy)<5){xp+=g[i].value;g[i].active=0;}}
 if(ticks>=10800&&boss_dead){mode=4;return;}if(xp>=need)levelup();}
static void draw_choice(int y,int id){if(id<6){text(6,y,weapon_name(id));if(weapon[id]){text(23,y,"LV");num(26,y,weapon[id]+1,1);}else text(23,y,"NEW");}else if(id<12){text(6,y,passive_names[id-6]);text(23,y,"LV");num(26,y,passive[id-6]+1,1);}else if(id<18){text(6,y,evo_names[id-12]);text(24,y,"EVO");}else text(6,y,"HEAL 4 HP");}
static void draw(void){int i;oi=0;clear_map(mode==1||mode==2||mode==5);if(mode==0){text(6,2,"POKEMON SURVIVORS");text(6,4,"FIRERED V02");for(i=0;i<3;i++){mon(52+68*i,74,i,0);if(i==starter)text(5+8*i,12,"A");}text(10,14,names[starter]);text(3,16,"LEFT RIGHT   A START");text(2,18,"L R AT BOOT: ORIGINAL");}else if(mode==3||mode==4){text(8,5,mode==4?"SURVIVED":"GAME OVER");text(8,8,"KILLS");num(17,8,kills,4);text(8,10,"LEVEL");num(17,10,level,3);text(4,15,"A: RETRY  B: MENU");}else{ text(0,0,"HP");num(3,0,hp,2);text(6,0,"LV");num(9,0,level,2);text(12,0,"TIME");num(17,0,ticks/60,3);text(21,0,"KO");num(24,0,kills,4);text(0,1,"XP");num(3,1,xp,3);text(7,1,"NEED");num(12,1,need,3);if(boss_spawn&&!boss_dead)text(20,1,"BOSS");if(mode==1){if(!iframes||(ticks&4))mon(px,py,form,0);for(i=0;i<PN;i++)if(p[i].active)tiny(p[i].x>>4,p[i].y>>4,p[i].kind);for(i=0;i<FXN;i++)if(fx[i].life){tiny(fx[i].x,fx[i].y,fx[i].kind);tiny(fx[i].x-7,fx[i].y,fx[i].kind);}for(i=0;i<GN;i++)if(g[i].active)tiny(g[i].x,g[i].y,1);for(i=0;i<EN;i++)if(e[i].active)mon(e[i].x,e[i].y,e[i].type+3,e[i].x>px);}else{for(i=5;i<16;i++){int j;for(j=2;j<28;j++)tilemap[i*32+j]=0;}if(mode==5){text(1,3,"WEAPONS      PASSIVES");for(i=0;i<6;i++){text(0,5+i,weapon_name(i));num(16,5+i,weapon[i],1);text(18,5+i,passive_names[i]);num(29,5+i,passive[i],1);}text(1,13,"EVOLUTIONS");num(13,13,evolution_count,1);text(5,15,"START TO RESUME");}else{text(9,6,"LEVEL UP");for(i=0;i<choice_count;i++){if(selection==i)text(4,9+i*2,"A");draw_choice(9+i*2,choice[i]);}text(4,15,"UP DOWN   A SELECT");}}}commit();}
void game_main(void){int keys,pressed;init_video();rng=0x94F1132D;mode=0;while(1){keys=(~KEYINPUT)&1023;pressed=keys&~prev;prev=keys;if(mode==0){if(pressed&LEFT)starter=starter==0?2:starter-1;if(pressed&RIGHT)starter=starter==2?0:starter+1;if(pressed&(A|START))start_game();}else if(mode==1){if(pressed&START)mode=5;else step(keys);}else if(mode==2){if(pressed&UP)selection=selection==0?choice_count-1:selection-1;if(pressed&DOWN)selection=selection==choice_count-1?0:selection+1;if(pressed&A)choose(selection);}else if(mode==5){if(pressed&START)mode=1;}else{if(pressed&A)start_game();if(pressed&B)mode=0;}draw();}}

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "game.c"
static void target(int x,int y,int hp){e[0]=(Enemy){x,y,hp,0,1,0};}
static void pick(int id){assert(eligible(id));choice_count=1;choice[0]=id;choose(0);}
static void check_choices(void){int j,k;assert(choice_count>=1&&choice_count<=3);for(j=0;j<choice_count;j++){assert(eligible(choice[j]));for(k=j+1;k<choice_count;k++)assert(choice[j]!=choice[k]);}}
int main(void){
 rng=123; starter=0;start_game();assert(mode==1&&hp==10&&delay==30&&weapon[0]==1);step(RIGHT);assert(px==122&&e[0].active);
 starter=1;start_game();assert(power==3);starter=2;start_game();assert(power==2);
 target(px+15,py,2);fire_weapon(0);assert(p[0].active&&p[0].pierce==2&&p[0].damage==2);cooldown[0]=100;
 for(int i=0;i<10;i++)step(0);assert(kills==1);assert(xp==1 || g[0].active);
 /* Independent skill cooldowns and effects. */
 for(int w=0;w<6;w++){start_game();weapon[w]=1;target(px+10,py,100);fire_weapon(w);if(w==2||w==3||w==4){assert(e[0].hp<100&&fx[0].life);}else{assert(p[0].active&&p[0].damage==weapon_damage(w));}}
 start_game();weapon[1]=1;target(px+10,py,100);step(0);assert(cooldown[0]&&cooldown[1]);
 /* Each passive and its cap. */
 start_game();for(int k=0;k<6;k++){for(int i=0;i<3;i++)pick(6+k);assert(!eligible(6+k));}assert(power==5&&delay==23&&speed==5&&maxhp==19&&hp==19&&magnet==61&&area_bonus==15);
 /* All six recipes: must have max weapon and corresponding passive; ready evolution offered. */
 for(int w=0;w<6;w++){start_game();assert(!eligible(12+w));while(weapon[w]<5)pick(w);assert(!eligible(w)&&!eligible(12+w));pick(6+w);assert(eligible(12+w));xp=need;levelup();check_choices();int found=-1;for(int j=0;j<choice_count;j++)if(choice[j]==12+w)found=j;assert(found>=0);int damage=weapon_damage(w),delay_before=weapon_delay(w);choose(found);assert(evolved[w]&&evolution_count==1&&!eligible(12+w)&&weapon_damage(w)>damage&&weapon_delay(w)<delay_before);target(px+10,py,100);fire_weapon(w);if(w==2||w==3||w==4)assert(e[0].hp<100);else assert(p[0].active);}
 /* Fully maxed build: heal only, no infinite reroll. */
 start_game();for(int w=0;w<6;w++){while(weapon[w]<5)pick(w);while(passive[w]<3)pick(w+6);pick(w+12);}assert(evolution_count==6);hp=1;xp=need;levelup();check_choices();assert(choice_count==1&&choice[0]==18);choose(0);assert(hp==5);
 for(int n=3;n<=10;n++){xp=need;levelup();check_choices();choose(0);if(n==5)assert(form==10);if(n==10)assert(form==13);}
 start_game();for(int i=0;i<100;i++)spawn(0);assert(!e[EN-1].active);spawn(1);assert(e[EN-1].active&&boss_spawn&&e[EN-1].type==4);hit(EN-1,100);assert(boss_dead&&!e[EN-1].active);
 start_game();ticks=8999;step(0);assert(boss_spawn);boss_dead=1;ticks=10799;step(0);assert(mode==4);
 start_game();hp=1;target(px,py,2);step(0);assert(mode==3&&hp==0);
 /* Multiple seeds, all starters and capped late-game stress. */
 for(int s=0;s<3;s++)for(int seed=1;seed<=20;seed++){starter=s;rng=seed;start_game();for(int t=0;t<12000&&mode!=3&&mode!=4;t++){if(mode==2){check_choices();choose(t%choice_count);continue;}int k=(t/90)%4;step(k==0?RIGHT:k==1?DOWN:k==2?LEFT:UP);assert(px>=8&&px<=232&&py>=25&&py<=151);assert(hp>=0&&hp<=maxhp);}}
 start_game();for(int w=0;w<6;w++){while(weapon[w]<5)pick(w);while(passive[w]<3)pick(w+6);pick(w+12);}for(int t=0;t<11000&&mode!=3&&mode!=4;t++){if(mode==2){check_choices();choose(0);}else step(0);}assert(ticks>100);
 assert(1+EN+PN+GN+FXN*2<=128);
 puts("PASS: six independent skills, six passives and caps, six evolution recipes, unique choices, exhausted pool, evolution sprites, boss and win/loss, 60 simulations, full-build stress, OAM budget");
}

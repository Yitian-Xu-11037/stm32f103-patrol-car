typedef unsigned U;
#define R(a) (*(volatile U*)(a))
#define A 0x40010800u
#define B 0x40010c00u
#define C 0x40011000u
static inline void wait100(void){
 unsigned n=180;
 __asm volatile("1: subs %0, #1\n bne 1b" : "+r"(n) :: "cc");
}
#define KEYS ((~R(A+8)) & 15u)
// One sample per loop. No queued commands: the key must still be held.
static inline U control(U k,U *lock,U *open,U *last,U *count,U *prev,U *pause){
 if(*pause) --*pause;
 if(k & (k-1u)){*lock=1; *open=0;}
 if(!k){
  if(*open<400) ++*open;
  if(*open==400) *lock=0;
 }else *open=0;
 if(!k || *lock){*last=*count=0;return 0;}
 if(k!=*last){*last=k; *count=0;}
 if(*count<240) ++*count;
 if(*count<240 || (*pause && k!=*prev))return 0;
 *prev=k; *pause=3300;
 return k;
}
// 50 us ticks. Automatic mode requires PA4 held low, release to stop.
#define T 0x40000000u
#define NOW (R(T+36)&65535u)
#define ECHO (R(A+8)&512u)
enum {WAIT,FORWARD,BRAKE,BACK,REST,TURN,SCAN,RECOVER,FAULT};
static U patrol(U *state,U *time,U *tries,U *clear,U sample,U us){
 if(sample){
  // Only a missing/invalid echo is recoverable. Keep obstacle lockout latched.
  if(*state==FAULT)return 0;
  if(us<100 || us>23200){
   if(*state!=RECOVER)*time=0;
   *state=RECOVER; *clear=0;
  }else if(*state==RECOVER){
   if(us<1740)*clear=0;
   else if(*clear<3)++*clear;
  }
  else if(*state==WAIT || *state==FORWARD){
   if(us<=1450){
    *clear=0; *time=0;
    *state=++*tries>2?FAULT:BRAKE;
   }else if(*state==WAIT){
    if(us>=1740){if(++*clear>=3)*state=FORWARD;}
    else *clear=0;
   }else if(++*clear>30)*tries=0;
  }
 }
 if(*state==RECOVER && *clear>=3 && *time>=7000){*state=FORWARD;*clear=0;}
 ++*time;
 switch(*state){
 case FORWARD:return 1;
 case BRAKE:if(*time>=7000){*state=BACK;*time=0;}break;
 case BACK:if(*time<3600)return 2;*state=REST;*time=0;break;
 case REST:if(*time>=7000){*state=TURN;*time=0;}break;
 case TURN:if(*time<8000)return 8;*state=SCAN;*time=0;break;
 case SCAN:if(*time>=7000){*state=WAIT;*clear=0;}break;
 }
 return 0;
}
void reset(void);
__attribute__((section("RESET"),used))
const U vectors[16]={0x20001000,(U)reset};
void reset(void){
 R(0x40021018)|=28;
 (void)R(0x40021018);
 R(A+16)=0x1c0001f;
 R(A)=0x22488888;
 R(B+16)=0x03600000;
 R(B)=(R(B)&~0x0ff00000u)|0x02200000; // PB5 IN6, PB6 IN5
 R(B+4)=(R(B+4)&~0xffu)|0x22; // PB8 IN1, PB9 IN2
 R(C+16)=8192;
 R(C+4)=(R(C+4)&~0xf00000u)|0x200000;


 // PA0..3: active-low forward, reverse, left, right.
 // PA6 = left EN1, PA7 = right EN3. Turn by coasting the inside wheel.
 for(U j=0;j<6;j++){
  R(C+16)=j&1?8192u:8192u<<16;
  for(U i=0;i<2500;i++)wait100();
 }

 // TIM2 free runs at 1 MHz from reset HSI. PA8 Trig, PA9 Echo.
 R(A+4)=(R(A+4)&~255u)|0x82;
 R(0x4002101c)|=1;
 (void)R(0x4002101c);
 R(T+40)=7;R(T+44)=65535;R(T+20)=1;R(T)=1;
 U phase=0,lock=1,open=0,last=0,count=0,prev=0,pause=0,active=0,pwm=0,trim=0;
 U idle=0,mode=0,state=WAIT,tm=0,tries=0,clear=0;
 U sonar=0,rise=0,width=0,range=0,valid=0,held=0;
 for(;;){
  U start=NOW,sample=0;
  if(!sonar){
   width=0;rise=0;
   if(!ECHO){
    R(A+16)=256;
    U t=NOW;while(((NOW-t)&65535u)<14){}
    R(A+16)=256u<<16;
   }else rise=65537;
  }
  if(sonar<600){
   if(!rise && ECHO)rise=start+1;
   else if(rise && rise<=65536 && !ECHO && !width){
    width=((start+1-rise)&65535u);rise=65537;
   }
  }
  if(sonar==600){
   sample=1;range=width;valid=range>=100 && range<=23200;
  }
  if(++sonar==1600)sonar=0;
  U k=KEYS,autoKey=!(R(A+8)&16),key=0;
  if(!autoKey && !k){if(idle<7000)idle++;}
  if(autoKey || mode){
   lock=1;open=last=count=0;
   if(!autoKey){mode=held=idle=0;pause=6600;prev=16;}
   else if(k || idle<7000){mode=2;idle=0;}
   else if(mode!=2){
    if(!mode){
     if(++held>=600){mode=1;state=WAIT;tm=tries=clear=0;}
    }else key=patrol(&state,&tm,&tries,&clear,sample,range);
   }
  }else{
   held=0;if(k)idle=0;
   
   key=control(k,&lock,&open,&last,&count,&prev,&pause);
   if(key)pause=6600;
  }
  if(key!=active){
   R(A+16)=192u<<16;R(B+16)=0x03600000;
   if(key)R(B+16)=key==2?0x220u:key==4?0x40u:key==8?0x100u:0x140u;
   active=key;pwm=0;
  }
  if(key){
   U en=key==4?128u:key==8?64u:192u;
   // PA6 left, PA7 right. Shorten right forward by 7 ticks
   // per 100 ticks: 63% manual, 53% patrol.
   U duty=mode?12u:14u;
   U on=pwm<duty?en:0;
   if(key==1 && pwm+1u+(trim==0u || trim==2u)>=duty)on&=~128u;
   R(A+16)=on|((192u^on)<<16);
   if(++pwm==20){pwm=0;if(++trim==5)trim=0;}
  }
  U bad=!valid || mode==2 || (mode==1 && (state==FAULT || state==RECOVER));
  U led=bad?(phase%4000<2000):(range<=1450 || key || phase<3000);
  R(C+16)=led?8192u<<16:8192;
  if(++phase==40000)phase=0;
  while(((NOW-start)&65535u)<50){}
 }
}

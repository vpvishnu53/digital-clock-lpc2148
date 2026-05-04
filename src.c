/* ======================================================
   LPC2148 FINAL DIGITAL CLOCK + STOPWATCH version 1

   FEATURES:
   -----------------------------------------
   KEY F = Change Mode
      Clock -> Set Hour -> Set Minute -> Stopwatch -> Clock

   KEY A = Start / Stop Stopwatch
   KEY C = Reset Stopwatch
   KEY B = Increase Hour   (in Set Hour mode)
   KEY D = Increase Minute (in Set Minute mode)

   Display:
   Clock      = HH.MM
   Stopwatch  = MM.SS

   ---------------------------------------------------------
   7SEG Pins:
   P1.16 - P1.23 = Segments
   P0.15 - P0.18 = Digits

   Keypad:
   P1.24 - P1.27 = Rows
   P1.28 - P1.31 = Columns
========================================================= */

#include<lpc214x.h>

/* ---------------- SEGMENT DATA ---------------- */
const unsigned char seg_map[10] =
{
    0x3F,0x06,0x5B,0x4F,0x66,
    0x6D,0x7D,0x07,0x7F,0x6F
};

#define BLANK 0x00

/* ---------------- DIGITS ---------------- */
#define D1 15
#define D2 16
#define D3 17
#define D4 18

#define ALL_DIGITS ((1<<D1)|(1<<D2)|(1<<D3)|(1<<D4))

/* ---------------- KEYPAD ---------------- */
#define ROW1 24
#define ROW2 25
#define ROW3 26
#define ROW4 27

#define COL1 28
#define COL2 29
#define COL3 30
#define COL4 31

#define ALL_ROWS ((1<<ROW1)|(1<<ROW2)|(1<<ROW3)|(1<<ROW4))

#define KEY_NONE 255

/* ---------------- MODES ---------------- */
#define MODE_CLOCK     0
#define MODE_SET_HOUR  1
#define MODE_SET_MIN   2
#define MODE_SW        3

/* ---------------- GLOBALS ---------------- */
volatile unsigned char disp[4]={0,0,0,0};
volatile unsigned char colon=0;
volatile unsigned char scan=0;

volatile unsigned char flag10ms=0;
volatile unsigned char flag500ms=0;
volatile unsigned char flag1sec=0;

/* clock */
volatile unsigned char hh=12;
volatile unsigned char mm=0;
volatile unsigned char ss=0;

/* stopwatch */
volatile unsigned char sw_mm=0;
volatile unsigned char sw_ss=0;
volatile unsigned char sw_cs=0;
volatile unsigned char sw_run=0;

volatile unsigned char mode=MODE_CLOCK;

/* =========================================================
   Delay
========================================================= */
void delay_us(unsigned int d)
{
    unsigned int i;
    for(i=0;i<d*5;i++);
}

/* =========================================================
   TIMER ISR
========================================================= */
void timer0_ISR(void)__irq
{
    static unsigned short c1=0;
    static unsigned short c2=0;
    static unsigned short c3=0;

    T0IR=1;

    IO0CLR=ALL_DIGITS;
    IO1CLR=(0xFF<<16);

    IO1SET=((unsigned int)disp[scan]<<16);

    if(colon)
        IO1SET=(1<<23);
    else
        IO1CLR=(1<<23);

    switch(scan)
    {
        case 0: IO0SET=(1<<D1); break;
        case 1: IO0SET=(1<<D2); break;
        case 2: IO0SET=(1<<D3); break;
        case 3: IO0SET=(1<<D4); break;
    }

    scan++;
    if(scan>=4) scan=0;

    c1++;
    c2++;
    c3++;

    if(c1>=10)
    {
        c1=0;
        flag10ms=1;
    }

    if(c2>=500)
    {
        c2=0;
        flag500ms=1;
    }

    if(c3>=1000)
    {
        c3=0;
        flag1sec=1;
    }

    VICVectAddr=0;
}

/* =========================================================
   INIT
========================================================= */
void gpio_init(void)
{
    PINSEL0=0;
    PINSEL1=0;
    PINSEL2=0;

    IO0DIR|=ALL_DIGITS;

    IO1DIR|=(0xFF<<16);      /* segments */
    IO1DIR|=(0x0F<<24);      /* rows out */
    IO1DIR&=~(0x0F<<28);     /* cols in  */

    IO1SET=ALL_ROWS;
}

void timer0_init(void)
{
    T0TCR=0x02;
    T0PR=14;
    T0MR0=999;
    T0MCR=3;
    T0TCR=1;
}

void vic_init(void)
{
    VICVectAddr0=(unsigned long)timer0_ISR;
    VICVectCntl0=0x20|4;
    VICIntEnable=(1<<4);
}

/* =========================================================
   DISPLAY
========================================================= */
void show_clock(void)
{
    disp[0]=seg_map[hh/10];
    disp[1]=seg_map[hh%10];
    disp[2]=seg_map[mm/10];
    disp[3]=seg_map[mm%10];
}

void show_sw(void)
{
    disp[0]=seg_map[sw_mm/10];
    disp[1]=seg_map[sw_mm%10];
    disp[2]=seg_map[sw_ss/10];
    disp[3]=seg_map[sw_ss%10];
}

/* =========================================================
   TIME UPDATE
========================================================= */
void tick_clock(void)
{
    ss++;

    if(ss>=60)
    {
        ss=0;
        mm++;
    }

    if(mm>=60)
    {
        mm=0;
        hh++;
    }

    if(hh>=24)
        hh=0;
}

void tick_sw(void)
{
    if(!sw_run) return;

    sw_cs++;

    if(sw_cs>=100)
    {
        sw_cs=0;
        sw_ss++;
    }

    if(sw_ss>=60)
    {
        sw_ss=0;
        sw_mm++;
    }

    if(sw_mm>=100)
        sw_mm=0;
}

/* =========================================================
   KEYPAD
========================================================= */
unsigned char scan_key(void)
{
    unsigned char r,c,val;

    unsigned char table[4][4]=
    {
        {'1','2','3','A'},
        {'4','5','6','B'},
        {'7','8','9','C'},
        {'*','0','#','D'}
    };

    unsigned int rows[4]=
    {
        (1<<ROW1),(1<<ROW2),(1<<ROW3),(1<<ROW4)
    };

    for(r=0;r<4;r++)
    {
        IO1SET=ALL_ROWS;
        IO1CLR=rows[r];

        delay_us(30);

        val=(IO1PIN>>28)&0x0F;

        for(c=0;c<4;c++)
        {
            if(!(val&(1<<c)))
                return table[r][c];
        }
    }

    return KEY_NONE;
}

unsigned char get_key(void)
{
    static unsigned char old=KEY_NONE;
    unsigned char k=scan_key();

    if(k!=KEY_NONE && old==KEY_NONE)
    {
        old=k;
        return k;
    }

    if(k==KEY_NONE)
        old=KEY_NONE;

    return KEY_NONE;
}

/* =========================================================
   MAIN
========================================================= */
int main(void)
{
    unsigned char key;

    VPBDIV=0x00;

    gpio_init();
    timer0_init();
    vic_init();

    show_clock();

    __enable_irq();

    while(1)
    {
        /* every 10ms */
        if(flag10ms)
        {
            flag10ms=0;

            key=get_key();

            if(key!='\0' && key!=KEY_NONE)
            {
                /* MODE CHANGE */
                if(key=='D')
                {
                    mode++;

                    if(mode>MODE_SW)
                        mode=MODE_CLOCK;
                }

                /* SET HOUR */
                else if(mode==MODE_SET_HOUR && key=='B')
                {
                    hh++;
                    if(hh>=24) hh=0;
                }

                /* SET MIN */
                else if(mode==MODE_SET_MIN && key=='C')
                {
                    mm++;
                    if(mm>=60) mm=0;
                }

                /* Stopwatch */
                else if(mode==MODE_SW)
                {
                    if(key=='A')
                        sw_run^=1;

                    if(key=='C')
                    {
                        sw_run=0;
                        sw_mm=0;
                        sw_ss=0;
                        sw_cs=0;
                    }
                }
            }

            tick_sw();

            if(mode==MODE_SW)
                show_sw();
            else
                show_clock();
        }

        /* every 500ms */
        if(flag500ms)
        {
            flag500ms=0;

            if(mode==MODE_CLOCK)
                colon=!colon;
            else
                colon=0;
        }

        /* every 1 sec */
        if(flag1sec)
        {
            flag1sec=0;

            if(mode==MODE_CLOCK)
            {
                tick_clock();
                show_clock();
            }
        }
    }
}
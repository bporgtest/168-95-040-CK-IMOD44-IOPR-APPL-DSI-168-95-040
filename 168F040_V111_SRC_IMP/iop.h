/*
|=============================================================
|   IOP.H   -   Defines for IOP.C
|
|=============================================================
*/

#define USE_PLL      0      //0=Use Internal 24.5Mhz, 1=Use PLL=49.0Mhz


/*  Version numbers follow form of:  x.yy
 |      x = major version:  0..9
 |      y = minor version: 00..99
 */
#define Version_Name   "iMOD44 IO Processor"
#define Version_Major     1
#define Version_Minor    11   /* Ver 1.11 */
#define Version_Year      7   /* base year 2000 */
#define Version_Month    12   /* Dec */
#define Version_Day      19
#define Version_HwCfg     1   /* Hardware Config 0=TCI, 1=iMOD44 */

// *** Common Defines **
#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long DWORD;
  #define BYTE_DEF
#endif

#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
  /* note: this macro allows clean BYTE to WORD conversions (without hassles with sign extension */
  #define BTOW(msb, lsb)((((msb)&0xFF)<<8) | ((lsb)&0xFF))
#endif


#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif



//  *** Global Values ***
//  These values are owned by TM.C module and
//  are "extern" to other modules.
//
#if defined(IOP_C)
  #define  _EXTRN_            // inside CAMP.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif



#if 0
_EXTRN_  const BYTE xdata bit_mask[8]
    #ifdef IOP_C
    = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
    }
    #endif
    ;

_EXTRN_  const WORD xdata bit_mask16[16]
    #ifdef IOP_C
    = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080,
    0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000, 0x8000,
    }
    #endif
    ;
#endif

_EXTRN_ WORD xdata timer;    // inc every 1msec.

_EXTRN_ WORD xdata adc0_val[9];  // ADC0 values
   #define  ADC0_AI1        0   // Analog Input #1
   #define  ADC0_AI2        1   // Analog Input #2
   #define  ADC0_AI3        2   // Analog Input #3
   #define  ADC0_AI4        3   // Analog Input #4
   #define  ADC0_AI5        4   // Analog Input #5
   #define  ADC0_AI6        5   // Analog Input #6
   #define  ADC0_AI7        6   // Analog Input #7
   #define  ADC0_AI8        7   // Analog Input #8
   #define  ADC0_BTEMP      8   // Board Temperature

_EXTRN_ WORD xdata adc0_acc[9];      // filtered accumulator values
_EXTRN_ WORD xdata adc0_flt[9];      // filtered ADC values
_EXTRN_ WORD xdata adc0_scaled[9];   // filtered & scaled Analog Input values

_EXTRN_ BYTE xdata  ai_cal_cmd;      // AI CAL Cmd (ch + H/L)
_EXTRN_ WORD xdata  ai_cal_dat;      // AI CAL Cmd value 

_EXTRN_ bit  ea_flg;           // hold copy of EA flag bit
_EXTRN_ bit  sw_rst_flg;       // 1=execute full Software reset
_EXTRN_ bit  adc0_fault;       // 1=ADC0 fault has occurred (stuck)

_EXTRN_ BYTE xdata  di_1;      // debounced DI 21-24, DI37-DI40 (P1)
_EXTRN_ BYTE xdata  di_2;      // debounced DI 13-20 (P2)
_EXTRN_ BYTE xdata  di_3;      // debounced DI 41-44 (P3)

_EXTRN_ BYTE xdata  iop_stat;  // General IOP STatus values
  #define  IOST_CAL     0x01      // 1=CAL Operation in progress (0=complete)

_EXTRN_ BYTE xdata  iop_cntl;  // General IOP Control flags
  #define  IOCTL_RST      0x01      // 1=Execute software reset
  #define  IOCTL_RAWMODE  0x02      // 1=Report RAW (uncalibrated) AIN values


/*  Port Usage   */

/*     TX0         P0^0        RS-232 transmit  */
/*     RX0         P0^1        RS-232 receive */
/*     SCK         P0^2        SPI CLK In (From eZ80) */
/*     MISO        P0^3        SPI Data Out (to eZ80) */
/*     MOSI        P0^4        SPI Data In (from eZ80) */
/*     NSS         P0^5        SPI Slave Sleect (from eZ80) */
sbit   P0_6      = P0^6;     /* CT1 - Spare I/O (to/from eZ80) */
  #define  BLIP_TP21   P0_6     // 1msec timer
sbit   P0_7      = P0^7;     /* CT2 - Spare I/O (to/from eZ80) */
  #define  BLIP_TP22   P0_7     // SPI busy

sbit   DI21      = P1^0;    /* Digital Input #21 */
sbit   DI22      = P1^1;    /* Digital Input #22 */
sbit   DI23      = P1^2;    /* Digital Input #23 */
sbit   DI24      = P1^3;    /* Digital Input #24 */
sbit   DI41      = P1^4;    /* Digital Input #41 */
sbit   DI42      = P1^5;    /* Digital Input #42 */
sbit   DI43      = P1^6;    /* Digital Input #43 */
sbit   DI44      = P1^7;    /* Digital Input #44 */

sbit   DI13      = P2^0;    /* Digital Input #13 */
sbit   DI14      = P2^1;    /* Digital Input #14 */
sbit   DI15      = P2^2;    /* Digital Input #15 */
sbit   DI16      = P2^3;    /* Digital Input #16 */
sbit   DI17      = P2^4;    /* Digital Input #17 */
sbit   DI18      = P2^5;    /* Digital Input #18 */
sbit   DI19      = P2^6;    /* Digital Input #19 */
sbit   DI20      = P2^7;    /* Digital Input #20 */

sbit   ST1_LED   = P3^0;    /* ST1 LED (0=on) */
  #define  BLINK_LED   ST1_LED
sbit   ST2_LED   = P3^1;    /* ST2 LED (0=on) */
  #define  DBG_LED     ST2_LED
sbit   DI37      = P3^2;    /* Digital Input #37 */
sbit   DI38      = P3^3;    /* Digital Input #38 */
sbit   DI39      = P3^4;    /* Digital Input #39 */
sbit   DI40      = P3^5;    /* Digital Input #40 */
sbit   P3_6      = P3^6;    /* ** not used ** */
sbit   P3_7      = P3^7;    /* ** not used ** */

// Last known BLIP Usage:
//


// *** IOP.C Prototypes ***
void init(void);
void show_vers(void);
void delay(int dly);
void analog_init(void);
WORD adc0_convert(BYTE ch);
void adc_update(void);
BYTE get_board_temp(void);
BYTE cnv_board_temp(WORD adc);
void show_serno(void);
int min(int a, int b);
int max(int a, int b);

// *** DBG.C prototypes ***
void do_debug_menu(void);
void show_debug_data(void);
void do_sw_reset(void);
void shut_down(void);
BYTE get_int(int *val);
BYTE get_byte(BYTE *val);
void shw_onoff(BYTE on);
void do_debug_exit(void);
void ai_cal(BYTE sel, WORD val);  /* 0=Low, 1=High */
unsigned int vtoa(unsigned int mv);
unsigned int atov(unsigned int adc);

#undef _EXTRN_


/* end IOP.h */
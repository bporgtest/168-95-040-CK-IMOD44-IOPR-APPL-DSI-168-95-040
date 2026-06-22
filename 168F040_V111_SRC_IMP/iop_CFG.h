/*
|===========================================================
|  IOP_CFG.H   -   Config Parameter Defines
|===========================================================
*/


// *** Global Values ***
// Values defined here are owned by CFG.C module and
// are "extern" to other modules.
//
#ifdef  CFG_C
  #define   _EXTRN_          // inside CFG.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif

#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define BYTE_DEF
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif


//
//  Define an array in CODE space, starting at loc. 0 in 
//  scratch pad flash area.
//
//  This is the ScratchPad Flash sector of the 8051Cxxx.
//  It can then be read as a simple array:
//     val = cfg_dat_rd[i];
//  or written
//     cfg_dat_wr[i] = val;
//
//  Note special bits in PSCTL reg must be enabled for
//  access to be allowed.  When enabled, reads
//  are from CODE memory.  When enabled writes are to
//  XDATA memory.
//
//  Values can be READ from this sector
#define  cfg_dat_rd ((int code *) 0x0000)
//  Values can be WRITTEN to this sector (PSWE=1)
#define  cfg_dat_wr ((int xdata *) 0x0000)


//  config[] array holds parameter values which are
//  accessed by various program routines at run time.
//  They are initialized to the values stored in FLASH and
//  can be updated using enter_config() routines.
//
#define  CONFIG_SIZE   128
_EXTRN_  int xdata config[CONFIG_SIZE];

// Define locations of CONFIG[] array
#define  CFG_DB_RATE               0     /* debug screen refresh rate */
#define  CFG_DB_TERM_TYPE          1     /* debug screen type (0=TV920, 1=ANSI) */
#define  CFG_DB_PRT                2     /* debug printout enable flags */
  #define  DBPRT_DIGIO_01        0x01      /* 1=show DIGITAL Input/Output changes  */
  #define  DBPRT_02          0x02      /* 1=show  */

#define   CFG_ADC0_FILTER          3   /* ADC0 Filter (2^N) 0..4 */
// Note: next 32 must be in order
#define   CFG_AI1_ADC_L            4   /* AI1 Low CAL pt. ADC in */
#define   CFG_AI1_CAL_L            5   /* AI1 Low CAL Pt. output */
#define   CFG_AI1_ADC_H            6   /* AI1 High CAL pt. ADC in */
#define   CFG_AI1_CAL_H            7   /* AI1 High CAL Pt. output */
#define   CFG_AI2_ADC_L            8   /* AI2 Low CAL pt. ADC in */
#define   CFG_AI2_CAL_L            9   /* AI2 Low CAL Pt. output */
#define   CFG_AI2_ADC_H           10   /* AI2 High CAL pt. ADC in */
#define   CFG_AI2_CAL_H           11   /* AI2 High CAL Pt. output */
#define   CFG_AI3_ADC_L           12   /* AI3 Low CAL pt. ADC in */
#define   CFG_AI3_CAL_L           13   /* AI3 Low CAL Pt. output */
#define   CFG_AI3_ADC_H           14   /* AI3 High CAL pt. ADC in */
#define   CFG_AI3_CAL_H           15   /* AI3 High CAL Pt. output */
#define   CFG_AI4_ADC_L           16   /* AI4 Low CAL pt. ADC in */
#define   CFG_AI4_CAL_L           17   /* AI4 Low CAL Pt. output */
#define   CFG_AI4_ADC_H           18   /* AI4 High CAL pt. ADC in */
#define   CFG_AI4_CAL_H           19   /* AI4 High CAL Pt. output */
#define   CFG_AI5_ADC_L           20   /* AI5 Low CAL pt. ADC in */
#define   CFG_AI5_CAL_L           21   /* AI5 Low CAL Pt. output */
#define   CFG_AI5_ADC_H           22   /* AI5 High CAL pt. ADC in */
#define   CFG_AI5_CAL_H           23   /* AI5 High CAL Pt. output */
#define   CFG_AI6_ADC_L           24   /* AI6 Low CAL pt. ADC in */
#define   CFG_AI6_CAL_L           25   /* AI6 Low CAL Pt. output */
#define   CFG_AI6_ADC_H           26   /* AI6 High CAL pt. ADC in */
#define   CFG_AI6_CAL_H           27   /* AI6 High CAL Pt. output */
#define   CFG_AI7_ADC_L           28   /* AI7 Low CAL pt. ADC in */
#define   CFG_AI7_CAL_L           29   /* AI7 Low CAL Pt. output */
#define   CFG_AI7_ADC_H           30   /* AI7 High CAL pt. ADC in */
#define   CFG_AI7_CAL_H           31   /* AI7 High CAL Pt. output */
#define   CFG_AI8_ADC_L           32   /* AI8 Low CAL pt. ADC in */
#define   CFG_AI8_CAL_L           33   /* AI8 Low CAL Pt. output */
#define   CFG_AI8_ADC_H           34   /* AI8 High CAL pt. ADC in */
#define   CFG_AI8_CAL_H           35   /* AI8 High CAL Pt. output */


#define   CFG_DI_DB_CNT           36   /* Digital Input Debounce Count (x1msec) */
#define   CFG_CONFIG              37   /* Configuation Flags */
  #define   CFG_SPI_TEST         0x01     /* 1=Echo ADDR during SPI Reads */
#define   CFG_AIN_FS_MV           38   /* AIN Full Scale Voltage (mV) */


/* rest are spares... */
#define  CFG_SERNO            127     /* Unit Serial Number */

typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE   cfg_addr;    /* config[] addr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex byte (%02X) */
                        /* 3=hex word (%04X) */
    BYTE   action;      /* update action code */
} CFG_DEF;



/*
|-----------------------------------------------------
|  Each config parameter has these values:
|
|  typedef  struct {
|      char   desc[50];       prompt string
|      BYTE   size;           # of bytes:  1 or 2
|      BYTE   ee_addr;        EEPROM addr
|      int    min_data;       low limit
|      int    max_data;       high limit
|      BYTE   disp_format;    0=unsigned decimal (%6u)
|                             1=signed decimal (% 6d)
|                             2=hex byte (%02X)
|                             3=hex word (%04X)
|      BYTE   action;         update action code
|                                0=none
|                                1=set GG_ART
|  } CFG_DEF;
|
|-----------------------------------------------------
*/

_EXTRN_ CFG_DEF code cfg[]
    #ifdef CFG_C
    = {
   "ADC0 Filter..............................(2^N)",
   CFG_ADC0_FILTER,           /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Digital Input Debounce Count..........(x1msec)",
   CFG_DI_DB_CNT,             /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Analog Full Scale Voltage.................(mV)",
   CFG_AIN_FS_MV,             /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Configuration Flags.....................(bits)",
   CFG_CONFIG,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   2,                         /* disp format: hex byte */
   0,                         /* update action: none */

   "Debug Print Enable Flags................(bits)",
   CFG_DB_PRT,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   2,                         /* disp format: hex byte */
   0,                         /* update action: none */

   "Debug Terminal Type..........(0=TV920, 1=VT52)",
   CFG_DB_TERM_TYPE,          /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "Debug Refresh Rate......................(msec)",
   CFG_DB_RATE,               /* config addr */
   1,                         /* min data */
   10000,                     /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */



    }
    #endif
    ;


/* total number of config parameters */
_EXTRN_ const BYTE code NUM_CFG_DEF
   #ifdef CFG_C
   = sizeof(cfg)/
     sizeof(cfg[0])
   #endif
   ;


/*
|   Array of default values for CONFIG[]
|
|   This values are to be loaded into the config[] array once
|   when system is first initialized.
|
|   Unused locations are 0xFFFF to avoid extra FLASH writes.
*/
_EXTRN_ const int code cfg_def[CONFIG_SIZE]
    #ifdef CFG_C
     = {

/*  CFG_DB_RATE            0  */    250,     /* debug screen refresh rate */
/*  CFG_DB_TERM_TYPE       1  */      1,     /* 0=VT920 (XTALK), 1=ANSI debug terminal */
/*  CFG_DB_PRT             2  */   0x01,     /* debug printout enable flags */

/*  CFG_ADC0_FILTER        3  */      2,     /* ADC0 Filter (2^N) 0..4 */

/*  CFG_AI1_ADC_L          4  */    100,     /* AI1 Low CAL pt. ADC in */
/*  CFG_AI1_CAL_L          5  */    100,     /* AI1 Low CAL Pt. output */
/*  CFG_AI1_ADC_H          6  */   4000,     /* AI1 High CAL pt. ADC in */
/*  CFG_AI1_CAL_H          7  */   4000,     /* AI1 High CAL Pt. output */
/*  CFG_AI2_ADC_L          8  */    100,     /* AI2 Low CAL pt. ADC in */
/*  CFG_AI2_CAL_L          9  */    100,     /* AI2 Low CAL Pt. output */
/*  CFG_AI2_ADC_H         10  */   4000,     /* AI2 High CAL pt. ADC in */
/*  CFG_AI2_CAL_H         11  */   4000,     /* AI2 High CAL Pt. output */
/*  CFG_AI3_ADC_L         12  */    100,     /* AI3 Low CAL pt. ADC in */
/*  CFG_AI3_CAL_L         13  */    100,     /* AI3 Low CAL Pt. output */
/*  CFG_AI3_ADC_H         14  */   4000,     /* AI3 High CAL pt. ADC in */
/*  CFG_AI3_CAL_H         15  */   4000,     /* AI3 High CAL Pt. output */
/*  CFG_AI4_ADC_L         16  */    100,     /* AI4 Low CAL pt. ADC in */
/*  CFG_AI4_CAL_L         17  */    100,     /* AI4 Low CAL Pt. output */
/*  CFG_AI4_ADC_H         18  */   4000,     /* AI4 High CAL pt. ADC in */
/*  CFG_AI4_CAL_H         19  */   4000,     /* AI4 High CAL Pt. output */
/*  CFG_AI5_ADC_L         20  */    100,     /* AI5 Low CAL pt. ADC in */
/*  CFG_AI5_CAL_L         21  */    100,     /* AI5 Low CAL Pt. output */
/*  CFG_AI5_ADC_H         22  */   4000,     /* AI5 High CAL pt. ADC in */
/*  CFG_AI5_CAL_H         23  */   4000,     /* AI5 High CAL Pt. output */
/*  CFG_AI6_ADC_L         24  */    100,     /* AI6 Low CAL pt. ADC in */
/*  CFG_AI6_CAL_L         25  */    100,     /* AI6 Low CAL Pt. output */
/*  CFG_AI6_ADC_H         26  */   4000,     /* AI6 High CAL pt. ADC in */
/*  CFG_AI6_CAL_H         27  */   4000,     /* AI6 High CAL Pt. output */
/*  CFG_AI7_ADC_L         28  */    100,     /* AI7 Low CAL pt. ADC in */
/*  CFG_AI7_CAL_L         29  */    100,     /* AI7 Low CAL Pt. output */
/*  CFG_AI7_ADC_H         30  */   4000,     /* AI7 High CAL pt. ADC in */
/*  CFG_AI7_CAL_H         31  */   4000,     /* AI7 High CAL Pt. output */
/*  CFG_AI8_ADC_L         32  */    100,     /* AI8 Low CAL pt. ADC in */
/*  CFG_AI8_CAL_L         33  */    100,     /* AI8 Low CAL Pt. output */
/*  CFG_AI8_ADC_H         34  */   4000,     /* AI8 High CAL pt. ADC in */
/*  CFG_AI8_CAL_H         35  */   4000,     /* AI8 High CAL Pt. output */


/*  CFG_DI_DB_CNT         36  */      5,     /* Digital Input Debounce Count (x1msec) */

/*  CFG_CONFIG            37  */   0x00,     /* Configuration Flags */
/*  CFG_AIN_FS_MV         38  */  10000,     /* AIN Full Scale Voltage (mV) */
/*                        39  */      0,      /* */

/*                        40  */      0,      /* */
/*                        41  */      0,      /* */
/*                        42  */      0,      /* */
/*                        43  */      0,      /* */
/*                        44  */      0,      /* */
/*                        45  */      0,      /* */
/*                        46  */      0,      /* */
/*                        47  */      0,      /* */
/*                        48  */      0,      /* */
/*                        49  */      0,      /* */

/*                        50  */      0,      /* */
/*                        51  */      0,      /* */
/*                        52  */      0,      /* */
/*                        53  */      0,      /* */
/*                        54  */      0,      /* */
/*                        55  */      0,      /* */
/*                        56  */      0,      /* */
/*                        57  */      0,      /* */
/*                        58  */      0,      /* */
/*                        59  */      0,      /* */

/*                        60  */      0,      /* */
/*                        61  */      0,      /* */
/*                        62  */      0,      /* */
/*                        63  */      0,      /* */
/*                        64  */      0,      /* */
/*                        65  */      0,      /* */
/*                        66  */      0,      /* */
/*                        67  */      0,      /* */
/*                        68  */      0,      /* */
/*                        69  */      0,      /* */

/*                        70  */      0,      /* */
/*                        71  */      0,      /* */
/*                        72  */      0,      /* */
/*                        73  */      0,      /* */
/*                        74  */      0,      /* */
/*                        75  */      0,      /* */
/*                        76  */      0,      /* */
/*                        77  */      0,      /* */
/*                        78  */      0,      /* */
/*                        79  */      0,      /* */

/*                        80  */      0,      /* */
/*                        81  */      0,      /* */
/*                        82  */      0,      /* */
/*                        83  */      0,      /* */
/*                        84  */      0,      /* */
/*                        85  */      0,      /* */
/*                        86  */      0,      /* */
/*                        87  */      0,      /* */
/*                        88  */      0,      /* */
/*                        89  */      0,      /* */

/*                        90  */      0,      /* */
/*                        91  */      0,      /* */
/*                        92  */      0,      /* */
/*                        93  */      0,      /* */
/*                        94  */      0,      /* */
/*                        95  */      0,      /* */
/*                        96  */      0,      /* */
/*                        97  */      0,      /* */
/*                        98  */      0,      /* */
/*                        99  */      0,      /* */

/*                       100  */      0,      /* */
/*                       101  */      0,      /* */
/*                       102  */      0,      /* */
/*                       103  */      0,      /* */
/*                       104  */      0,      /* */
/*                       105  */      0,      /* */
/*                       106  */      0,      /* */
/*                       107  */      0,      /* */
/*                       108  */      0,      /* */
/*                       109  */      0,      /* */

/*                       110  */      0,      /* */
/*                       111  */      0,      /* */
/*                       112  */      0,      /* */
/*                       113  */      0,      /* */
/*                       114  */      0,      /* */
/*                       115  */      0,      /* */
/*                       116  */      0,      /* */
/*                       117  */      0,      /* */
/*                       118  */      0,      /* */
/*                       119  */      0,      /* */

/*                       120  */      0,      /* */
/*                       121  */      0,      /* */
/*                       122  */      0,      /* */
/*                       123  */      0,      /* */
/*                       124  */      0,      /* */
/*                       125  */      0,      /* */
/*                       126  */      0,      /* */

/*  CFG_SERNO            127   */     0       /* Serno */

}
#endif
;

// *** function prototypes ***
void cfg_enter(void);
void cfg_util(void);
void cfg_save(void);
void cfg_init(void);


#undef  _EXTRN_

/* end CFG.H */

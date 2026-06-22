/*
|===========================================================
|  IOP_SPI.H   -   SPI defines for SPI.C
|===========================================================
*/



//  *** Global Values ***
//  These values are owned by SPI.C module and
//  are "extern" to other modules.
//
#ifdef SPI_C
  #define  _EXTRN_            // inside SPI.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif



_EXTRN_ bit  spi_read_mode;        /* 1=Read Mode, 0=Write Mode */
_EXTRN_ BYTE spi_addr;             /* Register address of next Read/write */
_EXTRN_ BYTE spi_cnt;              /* Message BYTE count */



_EXTRN_ BYTE xdata spi_stat;
  #define  SPI_WCOL       0x40     // Write collision error
  #define  SPI_MODF       0x20     // Mode fault error
  #define  SPI_RXOVRN     0x10     // Rx overrun error
 

//
//    SPI Register Map
//
//   All data read/written via the SPI link are selected via
//   a 7-bit register address.
//  

#define   SPI_IOP_STAT       0x00     // IOP Status Register R/O
#define   SPI_IOP_CNTL       0x01     // IOP Control Register R/W
#define   SPI_DI1            0x02     // DI21-DI24, DI41-DI44
#define   SPI_DI2            0x03     // DI13-DI20
#define   SPI_DI3            0x04     // DI37-DI40
#define   SPI_AI1L           0x05     // AI1 LSB  R/O
#define   SPI_AI1H           0x06     // AI1 MSB  R/O
#define   SPI_AI2L           0x07     // AI2 LSB  R/O
#define   SPI_AI2H           0x08     // AI2 MSB  R/O
#define   SPI_AI3L           0x09     // AI3 LSB  R/O
#define   SPI_AI3H           0x0A     // AI3 MSB  R/O
#define   SPI_AI4L           0x0B     // AI4 LSB  R/O
#define   SPI_AI4H           0x0C     // AI4 MSB  R/O
#define   SPI_AI5L           0x0D     // AI5 LSB  R/O
#define   SPI_AI5H           0x0E     // AI5 MSB  R/O
#define   SPI_AI6L           0x0F     // AI6 LSB  R/O
#define   SPI_AI6H           0x10     // AI6 MSB  R/O
#define   SPI_AI7L           0x11     // AI7 LSB  R/O
#define   SPI_AI7H           0x12     // AI7 MSB  R/O
#define   SPI_AI8L           0x13     // AI8 LSB  R/O
#define   SPI_AI8H           0x14     // AI8 MSB  R/O
/* 0x15 - 0x1F free */

#define   SPI_TEST_A0        0x20     // Send 0xA0  R/O
#define   SPI_TEST_0A        0x21     // Send 0x0A  R/O
#define   SPI_VER_MIN        0x22     // Code Version Minor  ".YZ" (0-99)    R/O
#define   SPI_VER_MAJ        0x23     // Code Version Major "X."   (0-9)    R/O
#define   SPI_VER_DAY        0x24     // Code Version Day (0..31)    R/O
#define   SPI_VER_MON        0x25     // Code Version Month (1..12)    R/O
#define   SPI_VER_YR         0x26     // Code Version Year (0..99, base year 2000)    R/O
#define   SPI_VER_HW         0x27     // Hardware Config Version    R/O
#define   SPI_SERNO_L        0x28     // Unit Serial Number (LSB)    R/O
#define   SPI_SERNO_H        0x29     // Unit Serial Nubmer (MSB)   R/O
/* 0x2A - 0x3F free */

#define   SPI_AI1_ADC0_L     0x40     // AI1 Low ADC pt (LSB)  R/O
#define   SPI_AI1_ADC0_H     0x41     // AI1 Low ADC pt (MSB)  R/O
#define   SPI_AI1_CAL0_L     0x42     // AI1 Low Cal pt (LSB)  R/W
#define   SPI_AI1_CAL0_H     0x43     // AI1 Low Cal pt (MSB)  R/W
#define   SPI_AI1_ADC1_L     0x44     // AI1 Hi ADC pt (LSB)  R/O
#define   SPI_AI1_ADC1_H     0x45     // AI1 Hi ADC pt (MSB)  R/O
#define   SPI_AI1_CAL1_L     0x46     // AI1 Hi Cal pt (LSB)  R/W
#define   SPI_AI1_CAL1_H     0x47     // AI1 Hi Cal pt (MSB)  R/W

#define   SPI_AI2_ADC0_L     0x48     // AI2 Low ADC pt (LSB)  R/O
#define   SPI_AI2_ADC0_H     0x49     // AI2 Low ADC pt (MSB)  R/O
#define   SPI_AI2_CAL0_L     0x4A     // AI2 Low Cal pt (LSB)  R/W
#define   SPI_AI2_CAL0_H     0x4B     // AI2 Low Cal pt (MSB)  R/W
#define   SPI_AI2_ADC1_L     0x4C     // AI2 Hi ADC pt (LSB)  R/O
#define   SPI_AI2_ADC1_H     0x4D     // AI2 Hi ADC pt (MSB)  R/O
#define   SPI_AI2_CAL1_L     0x4E     // AI2 Hi Cal pt (LSB)  R/W
#define   SPI_AI2_CAL1_H     0x4F     // AI2 Hi Cal pt (MSB)  R/W

#define   SPI_AI3_ADC0_L     0x50     // AI3 Low ADC pt (LSB)  R/O
#define   SPI_AI3_ADC0_H     0x51     // AI3 Low ADC pt (MSB)  R/O
#define   SPI_AI3_CAL0_L     0x52     // AI3 Low Cal pt (LSB)  R/W
#define   SPI_AI3_CAL0_H     0x53     // AI3 Low Cal pt (MSB)  R/W
#define   SPI_AI3_ADC1_L     0x54     // AI3 Hi ADC pt (LSB)  R/O
#define   SPI_AI3_ADC1_H     0x55     // AI3 Hi ADC pt (MSB)  R/O
#define   SPI_AI3_CAL1_L     0x56     // AI3 Hi Cal pt (LSB)  R/W
#define   SPI_AI3_CAL1_H     0x57     // AI3 Hi Cal pt (MSB)  R/W

#define   SPI_AI4_ADC0_L     0x58     // AI4 Low ADC pt (LSB)  R/O
#define   SPI_AI4_ADC0_H     0x59     // AI4 Low ADC pt (MSB)  R/O
#define   SPI_AI4_CAL0_L     0x5A     // AI4 Low Cal pt (LSB)  R/W
#define   SPI_AI4_CAL0_H     0x5B     // AI4 Low Cal pt (MSB)  R/W
#define   SPI_AI4_ADC1_L     0x5C     // AI4 Hi ADC pt (LSB)  R/O
#define   SPI_AI4_ADC1_H     0x5D     // AI4 Hi ADC pt (MSB)  R/O
#define   SPI_AI4_CAL1_L     0x5E     // AI4 Hi Cal pt (LSB)  R/W
#define   SPI_AI4_CAL1_H     0x5F     // AI4 Hi Cal pt (MSB)  R/W

#define   SPI_AI5_ADC0_L     0x60     // AI5 Low ADC pt (LSB)  R/O
#define   SPI_AI5_ADC0_H     0x61     // AI5 Low ADC pt (MSB)  R/O
#define   SPI_AI5_CAL0_L     0x62     // AI5 Low Cal pt (LSB)  R/W
#define   SPI_AI5_CAL0_H     0x63     // AI5 Low Cal pt (MSB)  R/W
#define   SPI_AI5_ADC1_L     0x64     // AI5 Hi ADC pt (LSB)  R/O
#define   SPI_AI5_ADC1_H     0x65     // AI5 Hi ADC pt (MSB)  R/O
#define   SPI_AI5_CAL1_L     0x66     // AI5 Hi Cal pt (LSB)  R/W
#define   SPI_AI5_CAL1_H     0x67     // AI5 Hi Cal pt (MSB)  R/W

#define   SPI_AI6_ADC0_L     0x68     // AI6 Low ADC pt (LSB)  R/O
#define   SPI_AI6_ADC0_H     0x69     // AI6 Low ADC pt (MSB)  R/O
#define   SPI_AI6_CAL0_L     0x6A     // AI6 Low Cal pt (LSB)  R/W
#define   SPI_AI6_CAL0_H     0x6B     // AI6 Low Cal pt (MSB)  R/W
#define   SPI_AI6_ADC1_L     0x6C     // AI6 Hi ADC pt (LSB)  R/O
#define   SPI_AI6_ADC1_H     0x6D     // AI6 Hi ADC pt (MSB)  R/O
#define   SPI_AI6_CAL1_L     0x6E     // AI6 Hi Cal pt (LSB)  R/W
#define   SPI_AI6_CAL1_H     0x6F     // AI6 Hi Cal pt (MSB)  R/W

#define   SPI_AI7_ADC0_L     0x70     // AI7 Low ADC pt (LSB)  R/O
#define   SPI_AI7_ADC0_H     0x71     // AI7 Low ADC pt (MSB)  R/O
#define   SPI_AI7_CAL0_L     0x72     // AI7 Low Cal pt (LSB)  R/W
#define   SPI_AI7_CAL0_H     0x73     // AI7 Low Cal pt (MSB)  R/W
#define   SPI_AI7_ADC1_L     0x74     // AI7 Hi ADC pt (LSB)  R/O
#define   SPI_AI7_ADC1_H     0x75     // AI7 Hi ADC pt (MSB)  R/O
#define   SPI_AI7_CAL1_L     0x76     // AI7 Hi Cal pt (LSB)  R/W
#define   SPI_AI7_CAL1_H     0x77     // AI7 Hi Cal pt (MSB)  R/W

#define   SPI_AI8_ADC0_L     0x78     // AI8 Low ADC pt (LSB)  R/O
#define   SPI_AI8_ADC0_H     0x79     // AI8 Low ADC pt (MSB)  R/O
#define   SPI_AI8_CAL0_L     0x7A     // AI8 Low Cal pt (LSB)  R/W
#define   SPI_AI8_CAL0_H     0x7B     // AI8 Low Cal pt (MSB)  R/W
#define   SPI_AI8_ADC1_L     0x7C     // AI8 Hi ADC pt (LSB)  R/O
#define   SPI_AI8_ADC1_H     0x7D     // AI8 Hi ADC pt (MSB)  R/O
#define   SPI_AI8_CAL1_L     0x7E     // AI8 Hi Cal pt (LSB)  R/W
#define   SPI_AI8_CAL1_H     0x7F     // AI8 Hi Cal pt (MSB)  R/W



//  *** Function Prototypes ***
void spi_init(void);
void spi_chk_sel(void);

//   *** Useful Defines ***

#undef _EXTRN_   
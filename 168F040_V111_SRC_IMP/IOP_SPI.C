/*  IOP_SPI.C  -  8/07/06
|=========================================================================
|
|  IOP_SPI.C  - SPI routines for IOP
|
|  Routines to handle SPI Port task using Cygnal 8051C125 UART0.
|  The IOP is a SPI slave to the eZ80 master.   It generally reports
|  the status of all digital and analog inputs, as well as other
|  status and control issues.
|
|  Routines in this module:
|
|
|  Notes:
|
|
|  Created:  8/07/06  S. Taylor
|=========================================================================
*/

#include <regf120.h>     // SFR declarations
#include <ctype.h>       // isprint()
#include "iop.h"
#include "iop_cfg.h"     // CFG defines


#define SPI_C
#include "iop_spi.h"     // global defines
#undef  SPI_C

/*** local prototypes ***/
BYTE spi_read_dat(BYTE addr);
void spi_write_dat(BYTE addr, BYTE dat);


/*
|-------------------------------------------------------------------------
|   SPI_INIT()  -  initialize SPI HW & SW
|
|  The SPI peripheral is configured for:
|     Slave Mode
|     4W mode (uses NSS)
|     CLK Config:  CKPOL=0, CHPHA=0
|     Typical SCK rate is 100khz
|
|         __                                                       ______
|  NSS      \_____________________________________________________/
|                 __    __    __    __    __    __    __    __
|  SCK    _______| 1|__| 2|__| 3|__| 4|__| 5|__| 6|__| 7|__| 8|__________
|              _____ _____ _____ _____ _____ _____ _____ _____
|  MOSI  _____|_MSB_|_D6__|_D5__|_D4__|_D3__|_D2__|_D1__|_D0__|__________
|              _____ _____ _____ _____ _____ _____ _____ _____
|  MISO  _____|_MSB_|_D6__|_D5__|_D4__|_D3__|_D2__|_D1__|_D0__|__________
|
|
|  Note:  This routine affects the IO Crossbar assignments (because of
|         NSS enable), therfore call before enabling the Crossbar.
|--------------------------------------------------------------------------
*/
void spi_init(void)
{

    //   Setup for Slave Mode SPI.
    //  Note: do this before XBAR because SPI NSSMD1 is affected
    SFRPAGE = SPI0_PAGE;   // SPI page (0)

    SPI0CFG = 0x00;   // SlaveMode, NSS_pin/=HIGH (NSSMD0=1) and SCK_pin=LOW when idle.
                      // SDI is sampled on SCK's 1st edge (rising edge).
    SPI0CN  = 0x05;   // SPI enabled in 4-wire Slave Mode
    // Note: SPI0CKR is a don't care, since we are in slave mode


    spi_read_mode = 0;
    spi_cnt = 0;
    spi_addr = 0;
    spi_stat = 0;


    SPI0DAT = 0x00;   // load outgoing data - load Shift Reg
    SPI0DAT = 0x00;   // load outgoing data - load Holding Reg
    EIP1 |= 0x01;     // SPI interrupt = High Priority
    EIE1 |= 0x01;     // SPI interrupt is enabled
}



/*
|--------------------------------------------------------------------
|   SPI0_ISR()  -   SPI interrupt service routine
|
|   This routine executes after each byte has been sent/received
|   on the SPI link.   It will read the data received register
|   and process accordingly.   It will also load the next byte to
|   be sent in the outgoing data register.
|
|   The entire communication protocol is implemented here as follows:
|
|   ** CAUTION!! ** due to problems with the Zilog eZ80F91 CPU,
|   The MSB (leading) bit of each data byte transferred is 
|   unreliable.  This is the result of somewhat random setup
|   time before the first clock edge:
|
|                   ___     ___ 
|    SCK    _______| 1 |___| 2 |
|                ______ _______ _
|    MOSI  _____|_MSB__|___D6__|_
|               ^  ^
|               |--|  leading edge of data can occur as late as just before first
|                     clock rise, therefore setup requirement is violated.
|
|    It turns out that none of the 4 SPI clock modes are compatible with both
|    the Z80F91 and the 8051F125, therefore this protocol has been 
|    modified to handle this.  In general, the MSB of any write data is 
|    not used.
| 
|   The first byte received after a new slave select (NSS=0) is a Read/Write
|   command byte:
|         0x00 = READ
|         0x40 = WRITE
|     
|   The second byte received after a new slave select (NSS =0) is
|   a 7-bit register address, with the MSB as a don't care.
|
|   Addr Byte:
|      bit 7 [0x80] = {don't care}
|      bit 6 [0x40] = Reg Addr 6
|      bit 5 [0x20] = Reg Addr 5
|      bit 4 [0x10] = Reg Addr 4
|      bit 3 [0x08] = Reg Addr 3
|      bit 2 [0x04] = Reg Addr 2
|      bit 1 [0x02] = Reg Addr 1
|      bit 0 [0x01] = Reg Addr 0
|
|   All bytes which follow will either be Read or Write data,
|   according to the R/W cmd, starting at the specified address.
|
|   The data returned by the slave during the first addr byte
|   is typically 0x00, but is to be ingored by the Master.
|
|   The Master can transfer as many bytes as it wishes in one
|   burst.   The address will auto-increment, starting at the
|   specified address.   The burst is cancelled when the
|   slave select is removed (NSS = 1).
|
|   In WRITE mode, the slave will store the bytes as they arrive
|   by this routine in the designated locations.   Each location
|   will be treated uniquely and may have additional actions as
|   needed for the particular location.   The slave will return
|   0x00 data bytes for each write byte.
|
|   In READ mode, the slave will respond here with the next
|   requested location.
|
|
|   Notes:
|    1)  This routine must execute fairly fast.  It must load
|        the next byte to send before the current byte has
|        finished shifting out.   @100khz, this amounts to
|        about 80usec.
|
|    2)  Register Bank #1 is used, so all subroutines called
|        from here must also use bank1.
|
|    3)  This ISR is only HIGH PRIORITY interrupt, therefore
|        it will break into any other ISR, including TIMER
|        and UART.
|
|
|   Read Sequence:
|         __                                                   ______.._______
|   SS      \_________________________________________________/               \________________________________..
|
|   count     ____1_____2______3______4______5______6________________________________1______2______3______4_____
|              ______ ______ ______ ______ ______ ______                           ______ ______ ______ ______
|   MOSI    __|_R/W__|_Addr_|__00__|__00__|__00__|__00__|_________________________|_R/W__|_Addr_|__00__|__00__|..
|
|   ISR     __________||_____||_____||_____||_____||_____||_______________________________||_____||_____||_____..
|           ____________ ______ ______ ______ ______ ______ ________________________________ ______ ______ ______
|   TxDAT   _______x1___|__x2__|__D0__|__D1__|__D2__|__D3__|__D4__|____________________D5___|__D0__|__D1__|__D2__|..
|           _________ ______ ______ ______ ______ ______ _______________________________________ ______ ______ _
|   MISO    \____x2__|__x1__|__x0__|__D0__|__D1__|__D2__|__D3__|_D4_/                 \_____D4__|__D5__|__D0__|__D1__|_..
|
|  Read Operation Notes:
|   1)  Slave transmit register is double buffered.   Software loads the ISR0DAT register.   When the
|       next shift operation is complete, the ISR0DAT reg contents are copied to the shift register,
|       ready to be shifted out starting on the next SCK.
|   2)  ISR occurs after SPI0DAT is loaded into shift reg.  Software copies next value into SPI0DAT.
|   3)  The net effect is a two byte pipeline delay.   The first requested data bytes arrives at
|       the master during the third serial transfer.   The data received at the master during
|       the first two serial transfers are left over from the previous sequence and are ignored by
|       the master.
|   4)  After sending Addr+RD, master should send a pad byte, and then send the number of bytes
|       which it wishes to recieve.
|   5)  MISO is tri-stated between operations (SS = 1).   Further it appears to be an
|       open-drain driver (differs from documenation), and requires a pullup.
|
|
|--------------------------------------------------------------------
*/
void spi0_isr(void) interrupt 6 using 1  /* vector at 0x0033 */
{
    BYTE  dat;

    BLIP_TP22 = 1;
    SFRPAGE = SPI0_PAGE;   /* just to be safe (should be automatically set) */


    // check for fault interrupt conditions
    if(WCOL){  //Write Collision Fault - Attempted write to SPI0DAT while transfer in progress
        spi_stat |= SPI_WCOL;
        WCOL = 0;
    }
    if(MODF){   // Master Mode Collision Fault
        spi_stat |= SPI_MODF;
        MODF = 0;
//        BLIP_TP22 = 1;
    }
    if(RXOVRN){  // RX Overrun Fault - RX data not read before new byte received
        spi_stat |= SPI_RXOVRN;
        RXOVRN = 0;
    }

    if(SPIF){   // BYTE transfer complete
        SPIF = 0;

        dat = SPI0DAT;   // get RX byte
        if(spi_cnt == 0) {   /* Waiting for Start Byte */
            // This is first byte of sequence
            if(dat == 0x40)   // Write Command
                spi_read_mode = 0;  
            else
                spi_read_mode = 1;

            spi_addr = 0;
            spi_cnt++;

            SPI0DAT = dat;  // echo back command
            DBG_LED = 1;    // Signal start of sequence

        }
        else if(spi_cnt == 1){  // waiting for address byte
            // Store Address
            spi_addr = dat & 0x7F;
            spi_cnt++;

            // load first read byte
            if(spi_read_mode){  // 21H.5

                dat = spi_read_dat(spi_addr);
                spi_addr = (++spi_addr) & 0x7F;   // advance addr
            }
            else{  // write mode
                dat = 0x81;  // send back 0x81 - test byte
                // Note: hold addr until first write..
            }
            SPI0DAT = dat;
        }
        else {   // all BYTES after first and second
            if(spi_read_mode){
                // load next read byte
                dat = spi_read_dat(spi_addr);
                SPI0DAT = dat;
                // ignore RX byte
            }
            else{  // write mode
                SPI0DAT = 0;   //send back 0's in write mode
                // save write data
                spi_write_dat(spi_addr, dat);
            }
            // auto-increment addr
            spi_addr = (++spi_addr) & 0x7F;
            spi_cnt++;
        }
    }

    BLIP_TP22 = 0;

}


/*
|--------------------------------------------------------------------
|   SPI_CHK_SEL()  -  check if SPI slave is selected
|
|   This routine is called every 1.0msec from the timer interrupt
|   to check for the end of a SPI transfer sequence.
|
|   The first BYTE received from the master after the NSS line
|   is asserted low, will start a sequence.   After the sequence
|   is complete, the NSS line is driven OFF by the master and this
|   condition is detected here.
|
|   Without this logic, it is difficult to determine the start of
|   a new message.  Note: there must be at least 1msec of idle
|   time between messages for this logic to work properly.
|--------------------------------------------------------------------
*/
void spi_chk_sel(void)
{
    if(spi_cnt){   // message was started..
        // Test if Master has released the NSS line yet?
        if(!(SPI0CFG & 0x08)){   // SLVSEL, 0=not selected, 1=selected
            spi_cnt = 0;
            DBG_LED = 0;    // end of message   
        }
    }
}


/*
|--------------------------------------------------------------------
|   SPI_READ_DAT()  -  get SPI READ data to send
|
|   This routine will return the selected data to return
|   the the SPI Master, according to the selected addr.
|
|   It is called from the SPI ISR.
|
|   Notes:
|   1)  When 2-byte volatile values are requested, latch the
|       MSB when the LSB is requested, then send MSB on next
|       read.   This ensures the 16-bit values are atomic.
|   2)  A table driven scheme is used here to provide reasonably
|       fast response.  It was found that a simple switch
|       table was much slower (6usec versus 100usec), especially as
|       it reached the end of the switch table.
|--------------------------------------------------------------------
*/
BYTE spi_read_dat(BYTE addr) using 1
{
    BYTE dat;
    static BYTE nxt_dat;    // latch MSB at same time as LSB

    typedef  struct {
        BYTE   opt;
        void xdata  *xaddr;    /* xdata addr  */
    } RD_TBL;
    #define   XDAT   0x01     /* 1=Fetch XDATA value */
    #define   XLO    0x02     /* 1=Fetch LOWBYTE() of xdata, save HighByte */
    #define   XHI    0x04     /* 1=Send previously saved HighByte */
    #define   XCON   0x08     /* 1=Send Constant */


    static RD_TBL code rd_tbl[128]
    = {
       XDAT, &iop_stat,              /* 00: send: iop_stat */
       XDAT, &iop_cntl,              /* 01: send: iop_stat */
       XDAT, &di_1,                  /* 02: */
       XDAT, &di_2,                  /* 03: */
       XDAT, &di_3,                  /* 04: */
       XLO,  &adc0_scaled[0],        /* 05: send LSB, latch MSB */
       XHI,  0,                      /* 06: send latched MSB */
       XLO,  &adc0_scaled[1],        /* 07: send LSB, latch MSB */
       XHI,  0,                      /* 08: send latched MSB */
       XLO,  &adc0_scaled[2],        /* 09: send LSB, latch MSB */
       XHI,  0,                      /* 0A: send latched MSB */
       XLO,  &adc0_scaled[3],        /* 0B: send LSB, latch MSB */
       XHI,  0,                      /* 0C: send latched MSB */
       XLO,  &adc0_scaled[4],        /* 0D: send LSB, latch MSB */
       XHI,  0,                      /* 0E: send latched MSB */
       XLO,  &adc0_scaled[5],        /* 0F: send LSB, latch MSB */
       XHI,  0,                      /* 10: send latched MSB */
       XLO,  &adc0_scaled[6],        /* 11: send LSB, latch MSB */
       XHI,  0,                      /* 12: send latched MSB */
       XLO,  &adc0_scaled[7],        /* 13: send LSB, latch MSB */
       XHI,  0,                      /* 14: send latched MSB */
       0,    0,                      /* 15:  not used */
       0,    0,                      /* 16:  not used */
       0,    0,                      /* 17:  not used */
       0,    0,                      /* 18:  not used */
       0,    0,                      /* 19:  not used */
       0,    0,                      /* 1A:  not used */
       0,    0,                      /* 1B:  not used */
       0,    0,                      /* 1C:  not used */
       0,    0,                      /* 1D:  not used */
       0,    0,                      /* 1E:  not used */
       0,    0,                      /* 1F:  not used */
       XCON, (void xdata *)0xA0,          /* 20:  Constant A0 */
       XCON, (void xdata *)0x0A,          /* 21:  Constant 0A */
       XCON, (void xdata *)Version_Minor, /* 22: send constant */
       XCON, (void xdata *)Version_Major, /* 23: send constant */
       XCON, (void xdata *)Version_Day,   /* 24: send constant */
       XCON, (void xdata *)Version_Month, /* 25: send constant */
       XCON, (void xdata *)Version_Year,  /* 26: send constant */
       XCON, (void xdata *)Version_HwCfg, /* 27: send constant */
       XLO,  &config[CFG_SERNO],     /* 28: send LSB */
       XHI,  0,                      /* 29: send latched MSB */

       0,    0,                      /* 2A:  not used */
       0,    0,                      /* 2B:  not used */
       0,    0,                      /* 2C:  not used */
       0,    0,                      /* 2D:  not used */
       0,    0,                      /* 2E:  not used */
       0,    0,                      /* 2F:  not used */
       0,    0,                      /* 30:  not used */
       0,    0,                      /* 31:  not used */
       0,    0,                      /* 32:  not used */
       0,    0,                      /* 33:  not used */
       0,    0,                      /* 34:  not used */
       0,    0,                      /* 35:  not used */
       0,    0,                      /* 36:  not used */
       0,    0,                      /* 37:  not used */
       0,    0,                      /* 38:  not used */
       0,    0,                      /* 39:  not used */
       0,    0,                      /* 3A:  not used */
       0,    0,                      /* 3B:  not used */
       0,    0,                      /* 3C:  not used */
       0,    0,                      /* 3D:  not used */
       0,    0,                      /* 3E:  not used */
       0,    0,                      /* 3F:  not used */

       XLO,  &config[CFG_AI1_ADC_L], /* 40: send LSB */
       XHI,  0,                      /* 41: send latched MSB */
       XLO,  &config[CFG_AI1_CAL_L], /* 42: send LSB */
       XHI,  0,                      /* 43: send latched MSB */
       XLO,  &config[CFG_AI1_ADC_H], /* 44: send LSB */
       XHI,  0,                      /* 45: send latched MSB */
       XLO,  &config[CFG_AI1_CAL_H], /* 46: send LSB */
       XHI,  0,                      /* 47: send latched MSB */

       XLO,  &config[CFG_AI2_ADC_L], /* 48: send LSB */
       XHI,  0,                      /* 49: send latched MSB */
       XLO,  &config[CFG_AI2_CAL_L], /* 4A: send LSB */
       XHI,  0,                      /* 4B: send latched MSB */
       XLO,  &config[CFG_AI2_ADC_H], /* 4C: send LSB */
       XHI,  0,                      /* 4D: send latched MSB */
       XLO,  &config[CFG_AI2_CAL_H], /* 4E: send LSB */
       XHI,  0,                      /* 4F: send latched MSB */

       XLO,  &config[CFG_AI3_ADC_L], /* 50: send LSB */
       XHI,  0,                      /* 51: send latched MSB */
       XLO,  &config[CFG_AI3_CAL_L], /* 52: send LSB */
       XHI,  0,                      /* 53: send latched MSB */
       XLO,  &config[CFG_AI3_ADC_H], /* 54: send LSB */
       XHI,  0,                      /* 55: send latched MSB */
       XLO,  &config[CFG_AI3_CAL_H], /* 56: send LSB */
       XHI,  0,                      /* 57: send latched MSB */

       XLO,  &config[CFG_AI4_ADC_L], /* 58: send LSB */
       XHI,  0,                      /* 59: send latched MSB */
       XLO,  &config[CFG_AI4_CAL_L], /* 5A: send LSB */
       XHI,  0,                      /* 5B: send latched MSB */
       XLO,  &config[CFG_AI4_ADC_H], /* 5C: send LSB */
       XHI,  0,                      /* 5D: send latched MSB */
       XLO,  &config[CFG_AI4_CAL_H], /* 5E: send LSB */
       XHI,  0,                      /* 5F: send latched MSB */

       XLO,  &config[CFG_AI5_ADC_L], /* 60: send LSB */
       XHI,  0,                      /* 61: send latched MSB */
       XLO,  &config[CFG_AI5_CAL_L], /* 62: send LSB */
       XHI,  0,                      /* 63: send latched MSB */
       XLO,  &config[CFG_AI5_ADC_H], /* 64: send LSB */
       XHI,  0,                      /* 65: send latched MSB */
       XLO,  &config[CFG_AI5_CAL_H], /* 66: send LSB */
       XHI,  0,                      /* 67: send latched MSB */

       XLO,  &config[CFG_AI6_ADC_L], /* 68: send LSB */
       XHI,  0,                      /* 69: send latched MSB */
       XLO,  &config[CFG_AI6_CAL_L], /* 6A: send LSB */
       XHI,  0,                      /* 6B: send latched MSB */
       XLO,  &config[CFG_AI6_ADC_H], /* 6C: send LSB */
       XHI,  0,                      /* 6D: send latched MSB */
       XLO,  &config[CFG_AI6_CAL_H], /* 6E: send LSB */
       XHI,  0,                      /* 6F: send latched MSB */

       XLO,  &config[CFG_AI7_ADC_L], /* 70: send LSB */
       XHI,  0,                      /* 71: send latched MSB */
       XLO,  &config[CFG_AI7_CAL_L], /* 72: send LSB */
       XHI,  0,                      /* 73: send latched MSB */
       XLO,  &config[CFG_AI7_ADC_H], /* 74: send LSB */
       XHI,  0,                      /* 75: send latched MSB */
       XLO,  &config[CFG_AI7_CAL_H], /* 76: send LSB */
       XHI,  0,                      /* 77: send latched MSB */

       XLO,  &config[CFG_AI8_ADC_L], /* 78: send LSB */
       XHI,  0,                      /* 79: send latched MSB */
       XLO,  &config[CFG_AI8_CAL_L], /* 7A: send LSB */
       XHI,  0,                      /* 7B: send latched MSB */
       XLO,  &config[CFG_AI8_ADC_H], /* 7C: send LSB */
       XHI,  0,                      /* 7D: send latched MSB */
       XLO,  &config[CFG_AI8_CAL_H], /* 7E: send LSB */
       XHI,  0,                      /* 7F: send latched MSB */

    };

    if(rd_tbl[addr].opt & XDAT){
        dat = *((BYTE xdata *)rd_tbl[addr].xaddr);
    }
    else if(rd_tbl[addr].opt & XLO){
        dat = *(((BYTE xdata *)rd_tbl[addr].xaddr)+1);   // Fetch LSB
        nxt_dat =  *((BYTE xdata *)rd_tbl[addr].xaddr);  // Save MSB
    }
    else if(rd_tbl[addr].opt & XHI){
        dat = nxt_dat;
    }
    else if(rd_tbl[addr].opt & XCON){
        dat = (BYTE)rd_tbl[addr].xaddr;  // tread ADDR as constant
    }
    else {
        dat = 0;
    }


    return(dat);
}


/*
|--------------------------------------------------------------------
|   SPI_WRITE_DAT()  -  write SPI data to selected locations
|
|   This routine will write the new SPI data to the specified
|   locations.   In some cases this is a simple data memory write,
|   while in other cases this triggers further actions to complete
|   the require processing.
|--------------------------------------------------------------------
*/
void spi_write_dat(BYTE addr, BYTE dat) using 1
{
    static BYTE low_dat;    // latch MSB at same time as LSB

    switch(addr){
        case SPI_IOP_CNTL:
            iop_cntl = dat;
            break;

        //  AI Cal Commands
        //  Master writes the desired calibrated value to either
        //  the HIGH or LOW cal point for the desired channel.
        //  Here we store the values in globals and allow the main
        //  loop to process the command.
        //  Note:  Only one CAL operation is allowed at one time.
        case SPI_AI1_CAL0_L:     // AI1 Low Cal pt (LSB)
        case SPI_AI1_CAL1_L:     // AI1 Hi Cal pt (LSB)
        case SPI_AI2_CAL0_L:     // AI2 Low Cal pt (LSB)
        case SPI_AI2_CAL1_L:     // AI2 Hi Cal pt (LSB)
        case SPI_AI3_CAL0_L:     // AI3 Low Cal pt (LSB)
        case SPI_AI3_CAL1_L:     // AI3 Hi Cal pt (LSB)
        case SPI_AI4_CAL0_L:     // AI4 Lo Cal pt (LSB)
        case SPI_AI4_CAL1_L:     // AI4 Hi Cal pt (LSB)
        case SPI_AI5_CAL0_L:     // AI5 Low Cal pt (LSB)
        case SPI_AI5_CAL1_L:     // AI5 Hi Cal pt (LSB)
        case SPI_AI6_CAL0_L:     // AI6 Low Cal pt (LSB)
        case SPI_AI6_CAL1_L:     // AI6 Hi Cal pt (LSB)
        case SPI_AI7_CAL0_L:     // AI7 Low Cal pt (LSB)
        case SPI_AI7_CAL1_L:     // AI7 Hi Cal pt (LSB)
        case SPI_AI8_CAL0_L:     // AI8 Low Cal pt (LSB)
        case SPI_AI8_CAL1_L:     // AI8 Hi Cal pt (LSB)
            low_dat = dat;      //hold LSB until we get MSB
            iop_stat |= IOST_CAL;  // CAL busy
            break;

        case SPI_AI1_CAL0_H:     // AI1 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x01;   // execute Low Cal cmd Ch0
            break;

        case SPI_AI1_CAL1_H:     // AI1 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x81;   // execute Hi Cal cmd Ch0
            break;

        case SPI_AI2_CAL0_H:     // AI2 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x02;   // execute Lo Cal cmd Ch1
            break;

        case SPI_AI2_CAL1_H:     // AI2 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x82;   // execute Hi Cal cmd Ch1
            break;

        case SPI_AI3_CAL0_H:     // AI3 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x03;   // execute Lo Cal cmd Ch2
            break;

        case SPI_AI3_CAL1_H:     // AI3 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x83;   // execute Hi Cal cmd Ch2
            break;

        case SPI_AI4_CAL0_H:     // AI4 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x04;   // execute Lo Cal cmd Ch3
            break;

        case SPI_AI4_CAL1_H:     // AI4 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x84;   // execute Hi Cal cmd Ch3
            break;

        case SPI_AI5_CAL0_H:     // AI5 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x05;   // execute Lo Cal cmd Ch4
            break;

        case SPI_AI5_CAL1_H:     // AI5 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x85;   // execute Hi Cal cmd Ch4
            break;

        case SPI_AI6_CAL0_H:     // AI6 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x06;   // execute Lo Cal cmd Ch5
            break;

        case SPI_AI6_CAL1_H:     // AI6 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x86;   // execute Hi Cal cmd Ch5
            break;

        case SPI_AI7_CAL0_H:     // AI7 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x07;   // execute Lo Cal cmd Ch6
            break;

        case SPI_AI7_CAL1_H:     // AI7 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x87;   // execute Hi Cal cmd Ch6
            break;

        case SPI_AI8_CAL0_H:     // AI8 Low Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x08;   // execute Lo Cal cmd Ch7
            break;

        case SPI_AI8_CAL1_H:     // AI8 Hi Cal pt (MSB)
            ai_cal_dat = BTOW(dat, low_dat);
            ai_cal_cmd = 0x88;   // execute Hi Cal cmd Ch7
            break;

        default:
//        ** These locations are READ ONLY  - ignore WRITEs **
//        case SPI_IOP_STAT:
//        case SPI_DI1:        // DI21-DI24, DI41-DI44
//        case SPI_DI2:        // DI13-DI20
//        case SPI_DI3:        // DI37-DI40
//        case SPI_AI1L:       // AI1 LSB
//        case SPI_AI1H:       // AI1 MSB
//        case SPI_AI2L:       // AI2 LSB
//        case SPI_AI2H:       // AI2 MSB
//        case SPI_AI3L:       // AI3 LSB
//        case SPI_AI3H:       // AI3 MSB
//        case SPI_AI4L:       // AI4 LSB
//        case SPI_AI4H:       // AI4 MSB
//        case SPI_AI5L:       // AI5 LSB
//        case SPI_AI5H:       // AI5 MSB
//        case SPI_AI6L:       // AI6 LSB
//        case SPI_AI6H:       // AI6 MSB
//        case SPI_AI7L:       // AI7 LSB
//        case SPI_AI7H:       // AI7 MSB
//        case SPI_AI8L:       // AI8 LSB
//        case SPI_AI8H:       // AI8 MSB
//        case SPI_VER_MIN:    // Code Version Minor  ".YZ" (0-99)
//        case SPI_VER_MAJ:    // Code Version Major "X."   (0-9)
//        case SPI_VER_DAY:    // Code Version Day (0..31)
//        case SPI_VER_MON:    // Code Version Month (1..12)
//        case SPI_VER_YR:     // Code Version Year (0..99, base year 2000)
//        case SPI_VER_HW:     // Hardware Config Version
//        case SPI_SERNO_L:    // Unit Serial Number (LSB)
//        case SPI_SERNO_H:    // Unit Serial Nubmer (MSB)

//        case SPI_AI1_ADC0_L:     // AI1 Low ADC pt (LSB)
//        case SPI_AI1_ADC0_H:     // AI1 Low ADC pt (MSB)
//        case SPI_AI1_ADC1_L:     // AI1 Hi ADC pt (LSB)
//        case SPI_AI1_ADC1_H:     // AI1 Hi ADC pt (MSB)
//        case SPI_AI2_ADC0_L:     // AI2 Low ADC pt (LSB)
//        case SPI_AI2_ADC0_H:     // AI2 Low ADC pt (MSB)
//        case SPI_AI2_ADC1_L:     // AI2 Hi ADC pt (LSB)
//        case SPI_AI2_ADC1_H:     // AI2 Hi ADC pt (MSB)
//        case SPI_AI3_ADC0_L:     // AI3 Low ADC pt (LSB)
//        case SPI_AI3_ADC0_H:     // AI3 Low ADC pt (MSB)
//        case SPI_AI3_ADC1_L:     // AI3 Hi ADC pt (LSB)
//        case SPI_AI3_ADC1_H:     // AI3 Hi ADC pt (MSB)
//        case SPI_AI4_ADC0_L:     // AI4 Low ADC pt (LSB)
//        case SPI_AI4_ADC0_H:     // AI4 Low ADC pt (MSB)
//        case SPI_AI4_ADC1_L:     // AI4 Hi ADC pt (LSB)
//        case SPI_AI4_ADC1_H:     // AI4 Hi ADC pt (MSB)
//        case SPI_AI5_ADC0_L:     // AI5 Low ADC pt (LSB)
//        case SPI_AI5_ADC0_H:     // AI5 Low ADC pt (MSB)
//        case SPI_AI4_CAL0_L:     // AI5 Low Cal pt (LSB)
//        case SPI_AI5_ADC1_L:     // AI5 Hi ADC pt (LSB)
//        case SPI_AI5_ADC1_H:     // AI6 Hi ADC pt (MSB)
//        case SPI_AI6_ADC0_L:     // AI6 Low ADC pt (LSB)
//        case SPI_AI6_ADC0_H:     // AI6 Low ADC pt (MSB)
//        case SPI_AI6_ADC1_L:     // AI6 Hi ADC pt (LSB)
//        case SPI_AI6_ADC1_H:     // AI7 Hi ADC pt (MSB)
//        case SPI_AI7_ADC0_L:     // AI7 Low ADC pt (LSB)
//        case SPI_AI7_ADC0_H:     // AI7 Low ADC pt (MSB)
//        case SPI_AI7_ADC1_L:     // AI7 Hi ADC pt (LSB)
//        case SPI_AI7_ADC1_H:     // AI7 Hi ADC pt (MSB)
//        case SPI_AI8_ADC0_L:     // AI8 Low ADC pt (LSB)
//        case SPI_AI8_ADC0_H:     // AI8 Low ADC pt (MSB)
//        case SPI_AI8_ADC1_L:     // AI8 Hi ADC pt (LSB)
//        case SPI_AI8_ADC1_H:     // AI8 Hi ADC pt (MSB)
        break;
    }

}




/* end spi.c */

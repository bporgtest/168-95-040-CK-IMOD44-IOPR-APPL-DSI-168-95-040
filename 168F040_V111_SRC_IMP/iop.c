/*  8/05/06
|========================================================================
|
|  IOP.C -  TCI IO Processor
|
|  This is the "main" program for the IO processor on the Accuray
|  iMOD44 Interface board,  P/N: 168-91-074.
|
|  This processor handles the I/O tasks and feeds the latest port
|  status to the main eZ80 processor.   The eZ80 processor reports
|  test port states to the external system via an Ethernet link.
|
|  These I/O are handled here:
|     20 Digital Inputs:  DI13-DI24, DI37-DI44
|      8 Analog Inputs: AI1-AI8, each 0 to 10V, 12-bit
|
|  Communication with the eZ80 processor is via an SPI link.   This
|  IOP processor is a slave and will respond with the latested
|  I/O status whenever requested by the eZ80 SPI master.
|
|  Principal Procedures:
|    1) main:  
|       The main will initialize all hardware and software tasks, 
|       and then run in a polled "main loop".   Within this loop
|       various tasks are polled and updated as needed, including:
|           Blink status LED
|           RS-232 debug printouts
|           RS-232 debug command handler
|           Handle AI calibration tasks
|
|    2) Timer Interrupt:
|       The Timer interrupt fires every 1.0msec.   
|       Digital Inputs are polled and debounced.
|       Analog Inputs are sampled and filtered (each every 10msec)
|
|    3) SPI Interrupt:
|        Responds to queries from Master with current status
|        of all 16 digital inputs and 8 analog inputs.
|
|    4) UART Interrupts:
|        RS-232 RX and TX characters are FIFO buffered by interrupt
|        routine.
|
|
|  Created:  8/05/06   S. Taylor
|      Ported from TCI IOP 8/10/07
|
|  Processor:
|     SiLabs  C8051F125
|               25mips, 128K Flash
|
|  Tools:
|     Keil 8051 C-compiler, Silicon Labs IDE
|
|
|  Processor Resource Usage:
|    SYSCLK = 24.5Mhz internal Osc (2x PLL not used)
|    UART0 = RS232 Debug (timer 1 baudclk)
|    SPI = slave mode Interface to eZ80
|    SCL = not used
|    Timer0 = 1msec periodic interrupt
|    Timer1 = not used
|    Timer2 = UART0 baudclk (T2 output)
|    Timer3 = not used
|    Timer4 = not used
|    PCA0-5 = not used
|    SYSCLK output = not used
|    AIN0.0 = AIN1
|    AIN0.1 = AIN2
|    AIN0.2 = AIN3
|    AIN0.3 = AIN4
|    AIN0.4 = AIN5
|    AIN0.5 = AIN6
|    AIN0.6 = AIN7
|    AIN0.7 = AIN8
|    AIN0.8 = Chip Temperature
|    CP0 = not used
|    CP1 = not used
|    DAC0 = not used (test point)
|    DAC1 = not used (test point)
|    Simple I/O Pins = 16 Digital Inputs, 4 digital outputs
|
|
|  ** Routines Included in this module **
|   MAIN()  -  main processing loop
|   INIT() - system initialization
|   TIMER0_ISR()  -  Timer 0 interrupt service routine
|   SHOW_VERS()  - print program version string on debug port
|   SHOW_SERNO()  -  show unit serial number
|   DELAY() -  delay 10msec x N
|   ANALOG_INIT()  -  initialize Analog sub-systems
|   ADC0_CONVERT()  -  initiate an ADC conversion and return result
|   CNV_BOARD_TEMP()  -  convert board temp. ADC to DegC
|   SHUT_DOWN()  -   turn off everything
|=========================================================================
*/

#include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include "regf120.h"     // SFR declarations
#include "iop_uart.h"    // UART.C routines
#include "iop_cfg.h"     // CFG routines
#include "iop_spi.h"     // SPI routines

#define IOP_C            // We are inside IOP.C
#include "iop.h"         // global defines
#undef  IOP_C

//  *** Global Values ***
bit  task_flg;     /* set every 10msec */

extern bit db_show_flag;

// *** Local Prototypes ***
void init(void);
void show_vers(void);
void delay(int dly);

/*
|-------------------------------------------
|     MAIN  -  main processing loop
|-------------------------------------------
*/
void main (void) {
//     BYTE i;
//    WORD w_temp;
    static xdata BYTE task_num = 0;
    static xdata BYTE qsec_scaler = 0;
    static xdata BYTE sec_scaler = 0;
    static xdata BYTE old_di_1, old_di_2, old_di_3;
    BYTE btemp1;
//    , btemp2;
//    WORD wtemp;
//    bit bit_temp;

    // System Initialization
    init();

    // Leave all LED's on for 200msec 
    BLINK_LED = 0;  /* on */
    DBG_LED = 0;    /* on */
    delay(100);
    BLINK_LED = 1;  /* off */
    DBG_LED = 1;    /* off */

    show_serno();
    SFRPAGE = LEGACY_PAGE;  /* Default SFR page (0) */

    while(1){

        // Timer Tasks
        // These tasks run when triggered from the 1msec timer interrupt
        //
        // Most of the real activity is handled in the timer interrupts.
        // Here we mostly just do housekeeping, including printouts which
        // track activity.
        //
        if(task_flg){   /* every 10msec */
//            BLIP_TP17 = 1;
            task_flg = 0;

            // Execute next task every 50msec.
            // space out the tasks to minimize loading
            task_num++;
            switch(task_num){
                case 1:

                    // show Digital Input/Output Changes
                    if(config[CFG_DB_PRT] & DBPRT_DIGIO_01){
                        btemp1 = di_1;
                        if(btemp1 != old_di_1){
                           printf("\nDigIn_1: %02bX", btemp1);
                           old_di_1 = btemp1;
                        }
                        btemp1 = di_2;
                        if(btemp1 != old_di_2){
                            printf("\nDigIn_2: %02bX", btemp1);
                            old_di_2 = btemp1;
                        }
                        btemp1 = di_3;
                        if(btemp1 != old_di_3){
                            printf("\nDigIn_3: %02bX", btemp1);
                            old_di_3 = btemp1;
                        }
                    }
                    break;

                case 2:
                    // Show ADC fault
                    if(adc0_fault){
                        printf("\nADC0 Timeout.");
                        adc0_fault = 0;
                    }

                    // Execute CAL cmd from SPI master
                    // Note: at most one CAL cmd can be pending at once.
                    if(ai_cal_cmd){
                        ai_cal(ai_cal_cmd, ai_cal_dat);
                        ai_cal_cmd = 0;
                        iop_stat &= ~IOST_CAL;  // CAL idle
                    }
                    break;

                case 3:
                    break;

                case 4:
                    do_debug_menu();     /* Debug Menu */
                    break;

                case 5:

                    qsec_scaler++;
                    if(qsec_scaler >= 5){  /* every 250msec */
                        qsec_scaler = 0;
                        BLINK_LED = !BLINK_LED;   // toggle LED on/off


                    }   /* end 250msec tasks */

                    sec_scaler++;
                    if(sec_scaler >= 20){  /* every 1.0 sec */
                        sec_scaler = 0;
                    }

                    task_num = 0;  /* repeat sequence */
                    break;

            } /* end switch(task) */
//            BLIP_TP17 = 0;
        } /* end if(task) */

        /* Execute Software Reset if commanded */
        /* (first wait for SPI burst to complete) */
        if(  ( (sw_rst_flg) || (iop_cntl & IOCTL_RST) )
            && (spi_cnt==0) ){
             do_sw_reset();  /* Reset Whole System */
        }
    }
}

/*
|------------------------------------------------------------
|   INIT() - system initialization
|
|   This routine is called once immediately after wakeup to
|   initialize the processor and all required routines.
|
|   Note:  This routine is only executed once after a
|          cold reset, which is rare.  In normal operation
|          the unit runs on battery and enters sleep mode.
|
|------------------------------------------------------------
*/
void init(void){

    // disable watchdog timer
    WDTCN = 0xDE;
    WDTCN = 0xAD;

    // Disable all interrupts
    IE = 0x00;          /* EA = 0 */
    EIE1 = 0x00;
    EIE2 = 0x00;
    IP = 0x00;           /* all low priority */
    EIP1 = 0x00;
    EIP2 = 0x00;


    //  Setup External data bus
    SFRPAGE = 0;      // External Memory Interface page (0)
    EMI0CF = 0x00;    // disabled;

    SFRPAGE = CONFIG_PAGE;        //(0F)

    //  Configure I/O pins
    P0 = 0xFF;        // all outputs high (or input)
    P0MDOUT = 0xC9;   // 1:push-pull outputs, 0:open-drain/inputs
                      // P0.7 [0x80] = 1 CT2 = output (test blip)
                      // P0.6 [0x40] = 1 CT1 = output (test blip)
                      // P0.5 [0x20] = 0 NSS = input (slave mode)
                      // P0.4 [0x10] = 0 MOSI = input (slave mode)
                      // P0.3 [0x08] = 1 MISO = output (slave mode)
                      // P0.2 [0x04] = 0 SCK = input (slave mode)
                      // P0.1 [0x02] = 0 RX0 = input
                      // P0.0 [0x01] = 1 TX0 = output

    P1 = 0xFF;        // outputs high (or don't care)
    P1MDIN = 0xFF;    // All Digital Mode (1:Dig 0:Analog)
    P1MDOUT = 0x00;   // 1:push-pull outputs, 0:open-drain/inputs
                      // P1.7 [0x80] = 0 DI44 = input
                      // P1.6 [0x40] = 0 DI43 = input
                      // P1.5 [0x20] = 0 DI42 = input
                      // P1.4 [0x10] = 0 DI42 = input
                      // P1.3 [0x08] = 0 DI24 = input
                      // P1.2 [0x04] = 0 DI23 = input
                      // P1.1 [0x02] = 0 DI22 = input
                      // P1.0 [0x01] = 0 DI21 = input

    P2 = 0xFF;        // all outputs high (or inputs)
    P2MDOUT = 0x00;   // 1:push-pull outputs, 0:open-drain/inputs
                      // P2.7 [0x80] = 0 DI20 = input
                      // P2.6 [0x40] = 0 DI19 = input
                      // P2.5 [0x20] = 0 DI18 = input
                      // P2.4 [0x10] = 0 DI17 = input
                      // P2.3 [0x08] = 0 DI16 = input
                      // P2.2 [0x04] = 0 DI15 = input
                      // P2.1 [0x02] = 0 DI14 = input
                      // P2.0 [0x01] = 0 DI13 = input

    P3 = 0xFF;        // outputs high (or inputs)
    P3MDOUT = 0x03;   // 1:push-pull outputs, 0:open-drain/inputs
                      // P3.7 [0x80] = 0 unused input
                      // P3.6 [0x40] = 0 unused input
                      // P3.5 [0x20] = 0 DI40 = input
                      // P3.4 [0x10] = 0 DI39 = input
                      // P3.3 [0x08] = 0 DI38 = input
                      // P3.2 [0x04] = 0 DI37 = input
                      // P3.1 [0x02] = 1 CT1 output (blip)
                      // P3.0 [0x01] = 1 CT2 output (blip)


    //   Setup for Slave Mode SPI.  
    //  Note: do this before XBAR because SPI NSSMD1 is affected
    spi_init();

    //   Setup I/O pins and crossbar assignments
    SFRPAGE = CONFIG_PAGE;        //(0F)
    XBR0 = 0x06;      // bit 7 [0x80] = 0 CP0E disable CP0 output
                      // bit 6 [0x40] = 0 ECIOE disable Ext PCA input
                      // bit 5 [0x20] = 0  *000:no CEX, 001:CEX0, 010:CEX0+CEX1, 011:CEX0+CEX1+CEX2
                      // bit 4 [0x10] = 0   100:CEX0+CEX1+CEX2+CEX3, 101:CEX0+CEX1+CEX2+CEX3+CEX4
                      // bit 3 [0x08] = 0   110:CEX0+CEX1+CEX2+CEX3+CEX4+CEX5
                      // bit 2 [0x04] = 1 UART0EN enable UART0
                      // bit 1 [0x02] = 1 SPI0EN enable SPI
                      // bit 0 [0x01] = 0 SMB0EN disable I2C

    XBR1 = 0x00;      // bit 7 [0x80] = 0 SYSCKE disable SYSCLK output
                      // bit 6 [0x40] = 0 T2EXE disable T2EX input
                      // bit 5 [0x20] = 0 T2E  disable T2 pin
                      // bit 4 [0x10] = 0 INT1E disable INT1 pin
                      // bit 3 [0x08] = 0 T1E disable T1 pin
                      // bit 2 [0x04] = 0 INT0E disable INT0 pin
                      // bit 1 [0x02] = 0 TOE  disable T0 pin
                      // bit 0 [0x01] = 0 CP1E  disable CP1 output

    XBR2 = 0x40;      // bit 7 [0x80] = 0 WEAKPUD enable weak pullups
                      // bit 6 [0x40] = 1 XBARE enable Crossbar
                      // bit 5 [0x20] = 0 CNVST2E disable Ext Cnv Start input
                      // bit 4 [0x10] = 0 T4EXE disable T4EX input
                      // bit 3 [0x08] = 0 T4E disable T4 input
                      // bit 2 [0x04] = 0 UART1E disable UART1
                      // bit 1 [0x02] = 0 EMIFLE disable ext memory i/f
                      // bit 0 [0x01] = 0 CNVST0E disable Ext Cnv0 Start Input


    //  Set Initial Port Output Pins
    ST1_LED = 0;     /* init on */
    ST1_LED = 0;     /* init on */
    BLIP_TP21 = 0;   /* init low */
    BLIP_TP22 = 0;   /* init low */

    //  Configure SYSCLK
    //  SYSCLK = Internal Oscillator = 24.5mhz
    //  After power up, the CPU runs on the internal OSC / 8, so here
    //  we switch it to full speed (PLL not used at this time).
    //
    SFRPAGE = CONFIG_PAGE;    //(0F)
    OSCICN = 0x83;            //Enable Internal Osc, divide by 1
    CLKSEL = 0x00;            //Output=SYSCLK, SYSCLK=int OSC (no PLL yet)


    /* Setup Time Based Interrupt
     |    1.0 msec
     |    Timer 0 in 16-bit mode 1
     |    clk=sysclk/4=24.5mhz/4=6.125Mhz
     |    reload handled in ISR
     */
    SFRPAGE = TIMER01_PAGE;   /* 0 */
    CKCON = 0x11; // Timer1.clk=sysclk, timer0.clk=sysclk/4
    TMOD = 0x21;  // Timer1=8-bit autoreload (mode2)
                  // Timer0=16-bit timer (mode1)
    TL0 = TH0 = 0xFF;  // immediate reload
    ET0 = 0;      // Disable Timer 0 Interrupt (until later)
    TR0 = 1;      // start timer 0


    /* Setup UART */
    TB80 = 0;              //make sure ISR's vector to APP (see bootloader)
    uart_init();     /* setup UART for 56700 baud debug terminal */

    EA = 1;          /* from now on, interrupts enabled */
    show_vers();     
    analog_init();   /* Init ADC subsystem */
    cfg_init();      /* load config[] values */

    ET0 = 1;      // Enable Timer 0 Interrupt

    SFRPAGE = LEGACY_PAGE;  /* Default SFR page (0) */

}


/*
|-------------------------------------------------------------------------
|  TIMER0_ISR()  -  Timer 0 interrupt service routine
|
|  This routine is called every 1.0 msec as a result of Timer0 overflow.
|  Most of the "Real" control tasks execute from here including:
|    a)  Read and debounce all Digital Inputs
|    b)  Read and filter analog inputs
|
|  1msec reload = 65536-[(24.5E6/4)*1.0e-3] = 65536-6125=59416
|-------------------------------------------------------------------------
*/
#define  TIMER0_RELOAD  59416
void Timer0_ISR (void) interrupt 1
{
    static xdata BYTE tcyc;
    static xdata BYTE last_p1, last_p2, last_p3;
    static xdata BYTE p1_db_cnt, p2_db_cnt, p3_db_cnt;

    BYTE b_temp;
    int itemp;

    BLIP_TP21 = 1;   /* blip */

    // Note: SFR page is automatically set to TIMER0 page
    TR0 = 0;    /* stop timer 0 */
    TH0 = HIGHBYTE(TIMER0_RELOAD);
    TL0 = LOWBYTE(TIMER0_RELOAD);
    TR0 = 1;   /* start timer 0 */

    spi_chk_sel();   // check SPI Slave Select

    timer++;   /* global tick timer */
    tcyc++;
    switch(tcyc){

        case 1:
            itemp = adc0_convert(ADC0_AI1);
            adc0_val[ADC0_AI1] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI1] += itemp;
            adc0_flt[ADC0_AI1] = adc0_acc[ADC0_AI1] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI1] -= adc0_flt[ADC0_AI1];

            // Handle calibration
            //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI1] = adc0_flt[ADC0_AI1];
            }
            else {  // normal calibrated mode
                itemp = config[CFG_AI1_ADC_H]-config[CFG_AI1_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                   itemp = ( ((long)((int)adc0_flt[ADC0_AI1] - config[CFG_AI1_ADC_L]) 
                      * (long)(config[CFG_AI1_CAL_H]-config[CFG_AI1_CAL_L]) )
                    / itemp) + config[CFG_AI1_CAL_L];
                else
                    itemp = 0x4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI1] = itemp;
            }
            break;

        case 2:
            itemp = adc0_convert(ADC0_AI2);
            adc0_val[ADC0_AI2] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI2] += itemp;
            adc0_flt[ADC0_AI2] = adc0_acc[ADC0_AI2] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI2] -= adc0_flt[ADC0_AI2];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI2] = adc0_flt[ADC0_AI2];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI2_ADC_H]-config[CFG_AI2_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI2] - config[CFG_AI2_ADC_L]) 
                       * (long)(config[CFG_AI2_CAL_H]-config[CFG_AI2_CAL_L]) )
                     / itemp) + config[CFG_AI2_CAL_L];
                else
                    itemp = 0x4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI2] = itemp;
            }
            break;

        case 3:
            itemp = adc0_convert(ADC0_AI3);
            adc0_val[ADC0_AI3] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI3] += itemp;
            adc0_flt[ADC0_AI3] = adc0_acc[ADC0_AI3] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI3] -= adc0_flt[ADC0_AI3];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI3] = adc0_flt[ADC0_AI3];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI3_ADC_H]-config[CFG_AI3_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI3] - config[CFG_AI3_ADC_L]) 
                       * (long)(config[CFG_AI3_CAL_H]-config[CFG_AI3_CAL_L]) )
                     / itemp) + config[CFG_AI3_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI3] = itemp;
            }
            break;

        case 4:
            itemp = adc0_convert(ADC0_AI4);
            adc0_val[ADC0_AI4] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI4] += itemp;
            adc0_flt[ADC0_AI4] = adc0_acc[ADC0_AI4] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI4] -= adc0_flt[ADC0_AI4];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI4] = adc0_flt[ADC0_AI4];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI4_ADC_H]-config[CFG_AI4_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI4] - config[CFG_AI4_ADC_L]) 
                       * (long)(config[CFG_AI4_CAL_H]-config[CFG_AI4_CAL_L]) )
                     / itemp) + config[CFG_AI4_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI4] = itemp;
            }
            break;

        case 5:
            itemp = adc0_convert(ADC0_AI5);
            adc0_val[ADC0_AI5] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI5] += itemp;
            adc0_flt[ADC0_AI5] = adc0_acc[ADC0_AI5] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI5] -= adc0_flt[ADC0_AI5];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI5] = adc0_flt[ADC0_AI5];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI5_ADC_H]-config[CFG_AI5_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI5] - config[CFG_AI5_ADC_L]) 
                       * (long)(config[CFG_AI5_CAL_H]-config[CFG_AI5_CAL_L]) )
                     / itemp) + config[CFG_AI5_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI5] = itemp;
            }
            break;

        case 6:
            itemp = adc0_convert(ADC0_AI6);
            adc0_val[ADC0_AI6] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI6] += itemp;
            adc0_flt[ADC0_AI6] = adc0_acc[ADC0_AI6] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI6] -= adc0_flt[ADC0_AI6];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI6] = adc0_flt[ADC0_AI6];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI6_ADC_H]-config[CFG_AI6_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI6] - config[CFG_AI6_ADC_L]) 
                       * (long)(config[CFG_AI6_CAL_H]-config[CFG_AI6_CAL_L]) )
                     / itemp) + config[CFG_AI6_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI6] = itemp;
            }
            break;

        case 7:
            itemp = adc0_convert(ADC0_AI7);
            adc0_val[ADC0_AI7] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI7] += itemp;
            adc0_flt[ADC0_AI7] = adc0_acc[ADC0_AI7] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI7] -= adc0_flt[ADC0_AI7];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI7] = adc0_flt[ADC0_AI7];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI7_ADC_H]-config[CFG_AI7_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI7] - config[CFG_AI7_ADC_L]) 
                       * (long)(config[CFG_AI7_CAL_H]-config[CFG_AI7_CAL_L]) )
                     / itemp) + config[CFG_AI7_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI7] = itemp;
            }
            break;

        case 8:
            itemp = adc0_convert(ADC0_AI8);
            adc0_val[ADC0_AI8] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_AI8] += itemp;
            adc0_flt[ADC0_AI8] = adc0_acc[ADC0_AI8] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_AI8] -= adc0_flt[ADC0_AI8];

            if(iop_cntl & IOCTL_RAWMODE){
                adc0_scaled[ADC0_AI8] = adc0_flt[ADC0_AI8];
            }
            else {  // normal calibrated mode
                // Handle calibration
                //   solve equation:   y = mx+b = (newadc-ADC_L)(CAL_H-CAL_L)/(ADC_H-ADC_L) + CAL_L
                itemp = config[CFG_AI8_ADC_H]-config[CFG_AI8_ADC_L];
                if(itemp != 0)  /* don't allow divide by zero */
                    itemp = ( ((long)((int)adc0_flt[ADC0_AI8] - config[CFG_AI8_ADC_L]) 
                       * (long)(config[CFG_AI8_CAL_H]-config[CFG_AI8_CAL_L]) )
                     / itemp) + config[CFG_AI8_CAL_L];
                else
                    itemp = 4095;  // max pos value

                // limit to 12-bit range
                if(itemp < 0)
                    itemp = 0;
                else if(itemp > 4095)
                    itemp = 4095;
                adc0_scaled[ADC0_AI8] = itemp;
            }
            break;

        case 9:
            itemp = adc0_convert(ADC0_BTEMP);
            adc0_val[ADC0_BTEMP] = itemp;
       
            // Filtered ADC
            adc0_acc[ADC0_BTEMP] += itemp;
            adc0_flt[ADC0_BTEMP] = adc0_acc[ADC0_BTEMP] >> (BYTE)config[CFG_ADC0_FILTER];
            adc0_acc[ADC0_BTEMP] -= adc0_flt[ADC0_BTEMP];

            // convert to Degree C according to sensor 
            adc0_scaled[ADC0_BTEMP] = cnv_board_temp(adc0_flt[ADC0_BTEMP]);
            break;

        case 10:
            task_flg = 1;  /* time to execute next "10msec task" in main loop */
            tcyc = 0;
            break;
    }


    /* Poll and debounce Digital Inputs */
    b_temp = ~P1;
    if(b_temp != last_p1){
        last_p1 = b_temp;
        p1_db_cnt = config[CFG_DI_DB_CNT];
    }
    else if(p1_db_cnt > 0){
        /* wait for NN cycles the same */
        p1_db_cnt--;
    }
    else {
        // inputs have been stable for NN cycles
        // - copy to global value
        di_1 = b_temp;
    }

    b_temp = ~P2;
    if(b_temp != last_p2){
        last_p2 = b_temp;
        p2_db_cnt = config[CFG_DI_DB_CNT];
    }
    else if(p2_db_cnt > 0){
        /* wait for NN cycles the same */
        p2_db_cnt--;
    }
    else {
        // inputs have been stable for NN cycles
        // - copy to global value
        di_2 = b_temp;
    }

    b_temp = (~P3) & 0x3C;
    if(b_temp != last_p3){
        last_p3 = b_temp;
        p3_db_cnt = config[CFG_DI_DB_CNT];
    }
    else if(p3_db_cnt > 0){
        /* wait for NN cycles the same */
        p3_db_cnt--;
    }
    else {
        // inputs have been stable for NN cycles
        // - copy to global value
        di_3 = b_temp;
    }

    BLIP_TP21 = 0;   /* blip */
}




/*
|-------------------------------------------------------------------------
|   SHOW_VERS()  - print program version string on debug port
|--------------------------------------------------------------------------
*/
void show_vers(void)
{
    /* Show version string in format of
     |   "Version Name, 1.23 3/15/02 - Mar 15 08:19:50 2002"
     |   where Version Name and version #'s are defined
     |   in project.h file.
     */
    printf("\n\n%s, %bd.%02bd - %bd/%02bd/%02bd",
        Version_Name,
        Version_Major,
        Version_Minor,
        Version_Month,
        Version_Day,
        Version_Year);
    printf(" (%s %s)",
        __TIME__,
        __DATE__);
}

/*
|-----------------------------------------------
|   SHOW_SERNO()  -  show unit serial number
|-----------------------------------------------
*/
void show_serno(void)
{
    printf("\nUnit Serial Number: %u", config[CFG_SERNO]);
}


/*
|---------------------------------------
|   DELAY() -  delay 1msec x N
|---------------------------------------
*/
void delay(int dly)
{
    int stime;

    stime = timer;
    while(timer - stime < dly){ };
}




/*
|---------------------------------------------------------------
|  ANALOG_INIT()  -  initialize Analog sub-systems
|
|  ADC0 - 12-bit ADC
|  ADC2 -  8-bit ADC (not used)
|  DAC0/1 - DAC outputs (not used)
|  REF0 - Analog reference
|  CMP0 - Comparators
|---------------------------------------------------------------
*/
void analog_init(void){

    SFRPAGE = ADC0_PAGE;   /* 0 */
    REF0CN = 0x07;   /* use internal VREF, enable Temp sensor */


    /* 12-bit ADC0 */
    ADC0CF = 0x20;   /* use SYSCLK/5 (2.45mhz), PGA gain = 1 */
    ADC0CN = 0xC0;   /* ADC0 enabled, LP tracking mode, manual start, right justify */

    AMX0CF = 0x00;   /* all single-ended inputs */
    AMX0SL = 0x0F;   /* select MUX ch: 15 = temp sensor */

    /* 8-bit ADC2 */
    SFRPAGE = ADC2_PAGE;   /* 2 */
    ADC2CF = 0x00;   /* ADC2 disabled */


    SFRPAGE = DAC0_PAGE;   /* 0 */
    DAC0CN = 0x80;   /* Enable DAC0 - SW updates, right justified */
    DAC0L = 0;
    DAC0H = 0;

    SFRPAGE = DAC1_PAGE;   /* 0 */
    DAC1CN = 0x80;   /* Enable DAC1 - SW updates, right justified */
    DAC1L = 0;
    DAC1H = 0;


    /* Comparators
     | Not currentely used - change later when used...
     */
    SFRPAGE = CPT0_PAGE;   /* 1 */
    CPT0CN = 0x00;   /* CP0 disabled */
    SFRPAGE = CPT1_PAGE;   /* 2 */
    CPT1CN = 0x00;   /* CP1 disabled */


}

/*
|---------------------------------------------------------------
|  ANALOG_SHUTDOWN()  -  turn OFF Analog Devices
|
|  All analog peripherals are shut down to save power.
|
|  ADC0 - 12-bit ADC Disabled
|  ADC2 -  8-bit ADC Disabled
|  DAC0/1 - DAC outputs Disabled
|  REF0 - Analog reference Disabled
|  CMP0 - Comparators Disabled
|---------------------------------------------------------------
*/
#if 0  // not currently used
void analog_shutdown(void){

    SFRPAGE = ADC0_PAGE;   /* 0 */
    REF0CN = 0x00;   /* disable VREF, Temp sensor */
    ADC0CN = 0x00;   /* 12-bit ADC0 disabled */

    SFRPAGE = ADC2_PAGE;   /* 2 */
    ADC2CF = 0x00;   /* 8-bit ADC2 disabled */

    SFRPAGE = DAC0_PAGE;   /* 0 */
    DAC0CN = 0x00;   /* disable DAC0 */

    SFRPAGE = DAC1_PAGE;   /* 0 */
    DAC1CN = 0x00;   /* disable DAC1 */

    SFRPAGE = CPT0_PAGE;   /* 1 */
    CPT0CN = 0x00;   /* CP0 disabled */
    SFRPAGE = CPT1_PAGE;   /* 2 */
    CPT1CN = 0x00;   /* CP1 disabled */

}
#endif

/*
|-----------------------------------------------------------------------
|   ADC0_CONVERT()  -  initiate an ADC conversion and return result
|
|   This routine will initiate a conversion using ADC0, then
|   wait for and return the 12-bit result.
|
|   These channels are available:
|     0 = AIN1
|     1 = AIN2
|     2 = AIN3
|     3 = AIN4
|     4 = AIN5
|     5 = AIN6
|     6 = AIN7
|     7 = AIN8
|     8 = On-chip Temp Sensor
|
|   Result is returned as 16-bit unsigned value, left justified.
|
|------------------------------------------------------------------
*/
WORD  adc0_convert(BYTE ch)
{
    WORD  tick;

//    BLIP_TP13 = 1;   /* blip */
    SFRPAGE = ADC0_PAGE;   /* 0 */

    AMX0SL = ch;    /* select MUX channel */
    AD0INT = 0;
    AD0BUSY = 1;    /* start conversion */
    tick = 0x8000;
    while(!AD0INT){
        tick--;
        if(tick == 0){
            if(adc0_fault == 0){
//                printf("\nADC0 Timeout.");
                adc0_fault = 1;
            }
            return(0);
        }
    };
    adc0_fault = 0;
//    BLIP_TP13 = 0;   /* blip */
    return(ADC0);   /* return 16-bit value */

}




/*
|-------------------------------------------------------------------
|   CNV_BOARD_TEMP()  -  convert board temp. ADC to DegC
|
|   Convert ADC reading for built in temperature sensor into
|   Degree C value.
|
|   Temp (degC) ~= ((adc-1319)*843)/4096
|
|   Note: Equation is derived from data sheet description, based
|         on Vref = 2.41v.
|
|-------------------------------------------------------------------
*/
BYTE cnv_board_temp(WORD adc)
{
    int temp;

    #define  BTEMP_SCALE   843
    #define  BTEMP_OFFS   1319

    /* convert to Deg C */
    temp = ((long)(adc - 1319) * 843L) >> 12;
    if(temp < 0)
        return(0);
    else
        return((BYTE)temp);
}




/*
|-------------------------------------------------------------------------
|  SHUT_DOWN()  -   turn off everything
|
|  This routine will turn off or disable anything needed to ensure
|  a stable condition.  Typically it is used just prior to reset or
|  system shutdown.
|--------------------------------------------------------------------------
*/
void shut_down(void)  /* turn everything off */
{
    /* add critical POWER down logic here */


    // Disable Timer 0
    ET0 = 0;      // Disable Timer 0 Interrupt
    TR0 = 0;      // stop timer 0
    task_flg = 0;

    BLINK_LED = 1;    // OFF
    DBG_LED = 1;      // OFF

}



/* end IOP.C */

/*  12/13/05
|=========================================================================
|
|  IOP_DBG.C
|
|  Debug Routines for IOP
|
|  Routines in this module:
|    do_debug_menu() - process debug commands
|    SHOW_DEBUG_DATA() - show misc. debug data on debug terminal
|    DO_SW_RESET()  -   execute software reset
|    GET_INT()  -  enter integer value from keyboard
|    SHW_ONOFF()  -  print ON/OFF message
|    DO_DEBUG_EXIT()  -  Exit to Boot Loader
|    AI_CAL()  -  Analog Input CAL
|    VTOA()  -  convert from VOLTS to ADC
|    ATOV()  -  convert from ADC to VOLTS
|=========================================================================
*/

#include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include "regf120.h"     // SFR declarations
#include "iop_uart.h"    // UART.C defines
#include "iop.h"         // project defines
#include "iop_cfg.h"     // CFG defines

bit db_show_flag;

/*** Local Prototypes ***/
void show_debug_data(void);
void dbg_act_cmd(void);
BYTE get_vel(int *vel);
BYTE get_pos(int *pos);
void dac_menu(void);
void set_dac(BYTE ch, BYTE sig);


/*
|---------------------------------------------------
|   DO_DEBUG_MENU()  -  handle debug menu tasks
|---------------------------------------------------
*/
void do_debug_menu(void)
{
    char c;
    static WORD xdata db_timer = 0;
    static BYTE xdata db_cyc_cnt;
    int xdata itemp;
//    int xdata stat;
    WORD xdata wtemp;
    BYTE sel;


    if(db_show_flag){
        EA = 0;
        wtemp = timer;  /* global 1msec ticker.. */
        EA = 1;
        if (wtemp-db_timer > config[CFG_DB_RATE]){  /* every 500x1msec = 1/2 second */
            if((BYTE)config[CFG_DB_PRT] & 0x80){
                clear_screen();
            }
            else{
                // Every 100 screens, erase first to clean up junk
                db_cyc_cnt++;
                if(db_cyc_cnt > 10){
                    db_cyc_cnt = 0;
                    clear_screen();
                }
                else if((BYTE)config[CFG_DB_TERM_TYPE] == 1){  /* ANSI terminal (Hyperterminal) */
                    putchar(ESC);
                    putchar('H');
                }
                else{   /* TV920 terminal */
                   putchar(0x1E);   /* home cursor (no clear screen) */
                }
            }
            // Show Data
            show_debug_data();
            db_timer = wtemp;
        }
    }

    c = if_getchar();  /* get character (if available) */
    if(c){
        switch(toupper(c)){
            case '?':
                show_vers();
                show_serno();
                printf("\n A - Show debug data ");
                printf("\n C - Enter Config values..");
                printf("\n K - AIN Calibration - ADC");
                printf("\n L - AIN Calibration - VOLTS");
                printf("\n U - CFG Utility menu..");
                printf("\n V - show Version");
                printf("\n X - Clear screen");
                printf("\n^A - Toggle debug data show");
                printf("\n^R - software RESET");
                printf("\n<space> - stop");
                break;

            case 'A':
                show_debug_data();
                break;

            case 'C': /* set Config values */
                cfg_enter();
                break;

            case 'K':  /* A IN calibration ADC */
                printf("\nEnter AI channel to Cal (1..8): ");
                c = getchar();
                if(c < '1' || c > '8')
                    break;
                sel = c - '0';  // 1..8
                itemp = adc0_flt[sel];
                printf("\nSelect 0=LowCalPt 1=HighCalPt: ");
                c = getchar();
                if(c == '1')
                   sel |= 0x80;  // High CAL
                else if(c != '0')
                    break;
                printf("\nEnter calibrated ADC value(0-4095): ");
                if (get_int(&itemp) != 0){
                    ai_cal(sel, itemp);
                }
                break;

            case 'L':  /* A IN calibration - mV */
                printf("\nEnter AI channel to Cal (1..8): ");
                c = getchar();
                if(c < '1' || c > '8')
                    break;
                sel = c - '0';  // 1..8
                itemp = adc0_flt[sel];
                printf("\nSelect 0=LowCalPt 1=HighCalPt: ");
                c = getchar();
                if(c == '1')
                   sel |= 0x80;  // High CAL
                else if(c != '0')
                    break;
                printf("\nEnter calibrated mV value(0-10000): ");
                if (get_int(&itemp) != 0){
                    // Convert from mV to ADC
                    ai_cal(sel, vtoa(itemp));
                }
                break;

            case 'U':  /* CFG util */
                cfg_util();
                break;

            case 'X':
                clear_screen();
                break;

            case 'V':  /* show Version */
                show_vers();
                break;

            case CNTL_A:  /* toggle continuous SHOW status */
                db_show_flag = !db_show_flag;
                if(db_show_flag){
                    clear_screen();
                }
                break;

            case CNTL_R:  /* software RESET */
                printf("\nReset: 1=HW Reset, 2=Exit to Boot Loader: ");
                c = getchar();
                if(c == '1')
                    do_sw_reset();
                else if(c == '2')
                    do_debug_exit();
                break;

            case '\r':   // simple Echo 
                break;

            default:
                db_show_flag = 0;
                printf("\n");
                break;

        } /* end switch(c) */
        putchar('\n');
    }
}


/*
|-------------------------------------------------------------------------
|   SHOW_DEBUG_DATA() - show Debug data values
|
|  Note: Assuming buffered serial port, this routine requires
|  approximately 5msec to execute (includes mtr data).
|--------------------------------------------------------------------------
*/
void show_debug_data(void)
{
    BYTE i;

    printf("\n*** Debug Data ***");
    printf("\ntimer:%5u  ", timer);
    printf("\nIOP_STAT:%02bX  CNTL:%02bX",
        iop_stat, iop_cntl);
    for(i=0; i<9; i++){
        printf("\nAIN[%bu]  ADC:%5u  Flt:%5u  Scaled:%5u",
            i+1, adc0_val[i], adc0_flt[i], adc0_scaled[i]);
        if(i < 8)
            printf(" %5umV ", atov(adc0_scaled[i]));
        else
            printf(" DegC ");
    }
    printf("\nDIN_1:%02bX  DIN_2:%02bX  DIN_3:%02bX",
        di_1, di_2, di_3);

    printf("\n\n");
}


/*
|--------------------------------------------------------------
|  GET_INT()  -  enter integer value from keyboard
|--------------------------------------------------------------
*/
BYTE get_int(int *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}

#if 0

/*
|--------------------------------------------------------------
|  GET_BYTE()  -  enter BYTE value from keyboard
|--------------------------------------------------------------
*/
BYTE get_byte(BYTE *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif

#if 0
BYTE get_vel(int *vel)
{
    printf("\nEnter Velocity [%d]: ", *vel);
    return(get_int(vel));
}
#endif

#if 0
BYTE get_pos(int *pos)
{
    printf("\nEnter Position [%d]: ", *pos);
    return(get_int(pos));
}
#endif


/*
|-------------------------------------------------------------------------
|  DO_SW_RESET()  -   execute software reset
|--------------------------------------------------------------------------
*/
void do_sw_reset(void)
{
    printf("\n** Software Reset...");

    while(tx_busy){};  /* wait for UART message to send. */
    shut_down();  /* turn everything off */
    EA = 0;

    SFRPAGE = 0;
    RSTSRC = 0x01;  /* force H/W reset */

}




/*
|-------------------------------------------------------------------------
|   SHW_ONOFF()  -  print ON/OFF message
|--------------------------------------------------------------------------
*/
#if 0  // not currently used
void shw_onoff(BYTE on)
{
    if(on)
        printf("ON  ");
    else
        printf("OFF ");
}
#endif

/*
|-------------------------------------------------------------------------
|  DO_DEBUG_EXIT()  -  Exit to Boot Loader
|--------------------------------------------------------------------------
*/
void do_debug_exit(void)
{
    void (*f)(void);

    printf("\n** Exiting to Boot Loader...");
    while(tx_busy){};  /* wait for message to send. */
    shut_down();  /* turn everything off */
    EA = 0;

    /* jump to absolute addr 0x00AB */
    f = 0x00AB;
    f();

}

/*
|---------------------------------------------------------------
|  AI_CAL()  -  Analog Input CAL
|
|  This routine will prompt for the Calibrated AI value and
|  execute the steps required to store the appropriate calibration
|  values for either the high or low cal point.
|
|  Pass Selector:
|       Bit 0 [0x01] = ch.0     ch=1..8
|       Bit 1 [0x02] = ch.1
|       Bit 2 [0x04] = ch.2
|       Bit 3 [0x08] = 0
|       Bit 4 [0x10] = 0
|       Bit 5 [0x20] = 0
|       Bit 6 [0x40] = 0
|       Bit 7 [0x80] = 0=LowCalPt, 1=HighCalPt.
|
|   *** MAIN LOOP THREAD ***
|---------------------------------------------------------------
*/
void ai_cal(BYTE sel, WORD val)    
{
    BYTE eeaddr;
    BYTE ch;
    
    ch = (sel & 0x0F)-1;       
    eeaddr = CFG_AI1_ADC_L + (ch*4);
    if(sel & 0x80)
        eeaddr += 2;  // High CAL point


    // Store calibrated value
    config[eeaddr+1] = val;
    // Store current ADC reading
    config[eeaddr] = adc0_flt[ch];
    cfg_save();
        
    printf("\nAICal sel:%02bX  Cal:%u  adc:%u",
            sel, config[eeaddr+1], config[eeaddr]);
}

/*
|---------------------------------------------------------------
|   VTOA()  -  convert from VOLTS to ADC
|---------------------------------------------------------------
*/
unsigned int vtoa(unsigned int mv)
{
    return(   (((long)mv * 4095) + ((unsigned)config[CFG_AIN_FS_MV]>>1) )
       / ((unsigned)config[CFG_AIN_FS_MV]));
}

/*
|---------------------------------------------------------------
|   ATOV()  -  convert from ADC to VOLTS
|---------------------------------------------------------------
*/
unsigned int atov(unsigned int adc)
{
    return(   ( ((long)adc * (unsigned)config[CFG_AIN_FS_MV]) + 2048)
       / 4095);
}


/* end DBG.C */



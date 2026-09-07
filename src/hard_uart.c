/**
 * File              : hard_uart.c
 * License           : see LICENSE.txt in the root dir. If there is none, it's GPLv3
 * Author            : Stefan Wendler <sw@kaltpost.de>
 * Date              : 07.09.2026
 * Last Modified Date: 07.09.2026
 * Last Modified By  : Jonas Gilbricht <jonas.g.jobs@gmail.com>
 * Copyright (c) 2012 Stefan Wendler
 */
/*
 * This file is part of the MSP430 hardware UART example.
 *
 * Copyright (C) 2012 Stefan Wendler <sw@kaltpost.de>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/******************************************************************************
 * Hardware UART example for MSP430.
 *
 * Stefan Wendler
 * sw@kaltpost.de
 * http://gpio.kaltpost.de
 ******************************************************************************/

#include <msp430.h>
#include <stdint.h>
#include <watchdog.h>

#include "baud_rates.h"
#include "hard_uart.h"

/**
 * Receive Data (RXD) at P1.1
 */
#define RXD BIT1

/**
 * Transmit Data (TXD) at P1.2
 */
#define TXD BIT2

error_t
hard_uart_init (enum baud_rates br)
{
    P1SEL  = RXD + TXD;
    P1SEL2 = RXD + TXD;
    switch (br)
        {
        case BAUD_9600:
        case BAUD_38400:
        case BAUD_56000:
        case BAUD_19200_UCOS:
        case BAUD_19200:
        case BAUD_230400:
            BCSCTL1 = CALBC1_12MHZ;
            DCOCTL  = CALDCO_12MHZ;
            break;
        case BAUD_115200:
        case BAUD_115200_UCOS:
        case BAUD_128000:
            BCSCTL1 = CALBC1_16MHZ;
            DCOCTL  = CALDCO_16MHZ;
            break;
        default:
            return ERR_CONFIG_ILLEGAL;
        }

    // As said in 15.3.1 of holy user guide,
    // before initialization of USCI we must reset it.
    UCA0CTL1 = UCSWRST;

    UCA0CTL1 |= UCSSEL_2;

    UCA0CTL0  = 0;
    UCA0ABCTL = 0;

    uint16_t UCBR0_val;
    switch (br)
        {
        case BAUD_9600:
            UCBR0_val = 1250;
            UCA0MCTL  = 0;
            break;
        case BAUD_38400:
            UCBR0_val = 312;
            UCA0MCTL  = UCBRS2;
            break;
        case BAUD_56000:
            UCBR0_val = 214;
            UCA0MCTL  = UCBRS1;
            break;
        case BAUD_19200_UCOS:
            UCBR0_val = 40;
            UCA0MCTL  = UCBRF0 | UCOS16;
            break;
        case BAUD_19200:
            UCBR0_val = 631;
            UCA0MCTL  = 0;
            break;
        case BAUD_115200:
            UCBR0_val = 138;
            UCA0MCTL  = UCBRS0 | UCBRS1 | UCBRS2;
            break;
        case BAUD_115200_UCOS:
            UCBR0_val = 8;
            UCA0MCTL  = UCBRF0 | UCBRF1 | UCBRF3 | UCOS16;
            break;
        case BAUD_128000:
            UCBR0_val = 125;
            UCA0MCTL  = 0;
            break;
        case BAUD_230400:
            UCBR0_val = 3;
            UCA0MCTL  = UCBRF3 | UCOS16;
            break;
        default:
            return ERR_CONFIG_ILLEGAL;
        }
    UCA0BR0 = UCBR0_val & 0x00ff;
    UCA0BR1 = (UCBR0_val & 0xff00) >> 8;

    // Запустить таймер.
    UCA0CTL1 &= ~UCSWRST;
    // IE2 |= UCA0TXIE;
    return ERR_OK;
}

unsigned char
hard_uart_getc ()
{
    _Bool wd_active = wd_can_restart_uC ();
    while (!(IFG2 & UCA0RXIFG)) // USCI_A0 RX buffer ready?
        if (wd_active)
            wd_reset_timer ();
    return UCA0RXBUF;
}

void
hard_uart_putc (unsigned char c)
{
    _Bool wd_active = wd_can_restart_uC ();
    while (!(IFG2 & UCA0TXIFG)) // USCI_A0 TX buffer ready?
        if (wd_active)
            wd_reset_timer ();
    UCA0TXBUF = c; // TX
}

void
hard_uart_puts (const char *str)
{
    while (*str)
        hard_uart_putc (*str++);
}

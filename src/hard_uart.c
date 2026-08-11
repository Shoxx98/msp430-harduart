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

#include <legacymsp430.h>
#include <msp430.h>
#include <stdint.h>

#include "hard_uart.h"
#include "msp430g2553.h"

/**
 * Receive Data (RXD) at P1.1
 */
#define RXD BIT1

/**
 * Transmit Data (TXD) at P1.2
 */
#define TXD BIT2

void
hard_uart_init (void)
{
    P1SEL   = RXD + TXD;
    P1SEL2  = RXD + TXD;
    BCSCTL1 = CALBC1_16MHZ;
    DCOCTL  = CALDCO_16MHZ;

    // As said in 15.3.1 of holy user guide,
    // before initialization of USCI we must reset it.
    UCA0CTL1 = UCSWRST;

    UCA0CTL1 |= UCSSEL_2;

    UCA0CTL0  = 0;
    UCA0ABCTL = 0;

    uint16_t UCBR0_val = 8;
    UCA0BR0            = UCBR0_val & 0x00ff;
    UCA0BR1            = (UCBR0_val & 0xff00) >> 8;
    UCA0MCTL           = UCBRF3 | UCBRF1 | UCBRF0 | UCOS16;

    // Запустить таймер.
    UCA0CTL1 &= ~UCSWRST;
    IE2 |= UCA0TXIE;
}

unsigned char
hard_uart_getc ()
{
    while (!(IFG2 & UCA0RXIFG))
        ; // USCI_A0 RX buffer ready?
    return UCA0RXBUF;
}

void
hard_uart_putc (unsigned char c)
{
    while (!(IFG2 & UCA0TXIFG))
        ;          // USCI_A0 TX buffer ready?
    UCA0TXBUF = c; // TX
}

void
hard_uart_puts (const char *str)
{
    while (*str)
        hard_uart_putc (*str++);
}

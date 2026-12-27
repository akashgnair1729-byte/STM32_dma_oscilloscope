#include "stm32f4xx.h"
#include "uart.h"
#include "ring.h"

#define TX_SIZE 2048U
#define RX_SIZE 128U

static uint8_t tx_mem[TX_SIZE];
static uint8_t rx_mem[RX_SIZE];
static ring_t  tx_rb = { tx_mem, TX_SIZE - 1U, 0, 0 };
static ring_t  rx_rb = { rx_mem, RX_SIZE - 1U, 0, 0 };

uart_stats_t uart2_stats;

void uart2_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* PA2 = TX, PA3 = RX: alternate function 7 */
    GPIOA->MODER  &= ~((3U << 4) | (3U << 6));
    GPIOA->MODER  |=  ((2U << 4) | (2U << 6));
    GPIOA->AFR[0] &= ~((0xFU << 8) | (0xFU << 12));
    GPIOA->AFR[0] |=  ((7U << 8) | (7U << 12));

    USART2->BRR = 0x8B;                                     /* 115200 baud at 16 MHz */
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;

    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void)
{
    uint32_t sr = USART2->SR;

    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE)) {
        (void)USART2->DR;                  /* reading SR then DR clears the error flags */
        uart2_stats.rx_errors++;
    } else if (sr & USART_SR_RXNE) {
        uint8_t b = (uint8_t)USART2->DR;
        if (!rb_put(&rx_rb, b)) uart2_stats.rx_overflow++;
    }

    if ((sr & USART_SR_TXE) && (USART2->CR1 & USART_CR1_TXEIE)) {
        uint8_t b;
        if (rb_get(&tx_rb, &b)) USART2->DR = b;
        else USART2->CR1 &= ~USART_CR1_TXEIE;   /* nothing left: stop the TX interrupt */
    }
}

void uart2_putc(char c)
{
    while (!rb_put(&tx_rb, (uint8_t)c)) { }     /* ring full: wait for the ISR to drain it */
    USART2->CR1 |= USART_CR1_TXEIE;             /* start (or keep) the TX interrupt */
}

void uart2_puts(const char *s)
{
    while (*s) uart2_putc(*s++);
}

void uart2_put_u32(uint32_t v)
{
    char buf[10];
    int  n = 0;
    do { buf[n++] = (char)('0' + (v % 10U)); v /= 10U; } while (v);
    while (n--) uart2_putc(buf[n]);
}

int uart2_getc(uint8_t *c)
{
    return rb_get(&rx_rb, c);
}
uint16_t uart2_tx_free(void)
{
    return (uint16_t)((tx_rb.tail - tx_rb.head - 1U) & tx_rb.mask);
}

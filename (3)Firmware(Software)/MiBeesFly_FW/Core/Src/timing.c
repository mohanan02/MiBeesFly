/**
 * timing.c - microsecond time base from the DWT cycle counter.
 *
 * DWT->CYCCNT counts CPU cycles (96 million per second at 96 MHz) and wraps
 * every 44.7 s. timing_micros() turns elapsed cycles into a running
 * microsecond count that only wraps after 2^32 us (about 71 minutes).
 */
#include "timing.h"
#include "main.h"

static uint32_t s_cycles_per_us = 1;
static uint32_t s_last_cycles;
static uint32_t s_spare_cycles;
static uint32_t s_micros;

void timing_init(void)
{
    s_cycles_per_us = SystemCoreClock / 1000000u;
    if (s_cycles_per_us == 0u) {
        s_cycles_per_us = 1u;
    }

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  /* enable the trace/debug block */
    DWT->LAR = 0xC5ACCE55u;                          /* unlock DWT (needed on STM32F7) */
    DWT->CYCCNT = 0u;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             /* start counting cycles */

    s_last_cycles  = 0u;
    s_spare_cycles = 0u;
    s_micros       = 0u;
}

uint32_t timing_micros(void)
{
    /* Interrupts are paused for a few instructions so that main code and an
     * interrupt can both call this safely. */
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint32_t now = DWT->CYCCNT;
    s_spare_cycles += now - s_last_cycles;   /* unsigned maths handles the wrap */
    s_last_cycles = now;
    s_micros += s_spare_cycles / s_cycles_per_us;
    s_spare_cycles %= s_cycles_per_us;
    uint32_t result = s_micros;

    __set_PRIMASK(primask);
    return result;
}

void timing_delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t wait = us * s_cycles_per_us;
    while ((DWT->CYCCNT - start) < wait) {
        /* spin */
    }
}

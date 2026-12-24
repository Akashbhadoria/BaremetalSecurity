#include "common.h"

static volatile uint32_t s_ticks;
static uint16_t sram_stub[2] __attribute__((aligned(4))) = { 0x4770, 0xBF00 };

void SysTick_Handler(void) { s_ticks++; }

void HardFault_Handler(void) {
    uart_printf("\r\n[APP HardFault] VTOR=0x%x HFSR=0x%x CFSR=0x%x\r\n",
                SCB_VTOR, SCB_HFSR, SCB_CFSR);
    for (;;) {}
}

void MemManage_Handler(void) {
    uint32_t cfsr = SCB_CFSR;
    uart_printf("\r\n[APP MemManage] VTOR=0x%x CFSR=0x%x IACCVIOL=%u\r\n",
                SCB_VTOR, cfsr, (uint32_t)(cfsr & 1U));
    for (;;) {
        led_set(LED3_R, true);
        for (volatile uint32_t i = 0; i < 2000000UL; i++) {}
        led_set(LED3_R, false);
        for (volatile uint32_t i = 0; i < 2000000UL; i++) {}
    }
}

void UsageFault_Handler(void) {
    uart_printf("\r\n[APP UsageFault] VTOR=0x%x CFSR=0x%x STKOF=%u\r\n",
                SCB_VTOR, SCB_CFSR, (uint32_t)((SCB_CFSR >> 20) & 1U));
    for (;;) {}
}

static void systick_irq_init(uint32_t ticks) {
    SYSTICK->LOAD = ticks - 1UL;
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = BIT(0) | BIT(1) | BIT(2);  /* ENABLE | TICKINT | CLKSOURCE */
}

static void call_sram_stub(void) {
    void (*volatile fn)(void) = (void (*)(void))((uintptr_t)sram_stub | 1UL);
    fn();
}

int main(void) {
    uint32_t freq = platform_init();
    stack_limit_init();
    mpu_init_sram_xn();

    uart_printf("\r\n[APP] day04-v1 running! clk=%u VTOR=0x%x shared=0x%x\r\n",
                freq, SCB_VTOR, (uint32_t)(uintptr_t)&s_boot_magic);
    uart_write_str("[APP] Keys: '!' = reboot to BOOT recovery | 'f' = test APP MemManage fault\r\n");

    __asm volatile ("cpsie i" ::: "memory");  /* Re-enable IRQs cleared by BOOT */
    systick_irq_init(freq / 1000UL);

    uint32_t timer = 0, period = 500;
    bool on = false;
    for (;;) {
        uint8_t ch = 0;
        if (uart_try_read_byte(&ch)) {
            if (ch == '!') {
                uart_write_str("\r\n[APP] Writing shared magic & resetting to BOOT...\r\n");
                s_boot_magic = RECOVERY_MAGIC;
                system_reset();
            } else if (ch == 'f' || ch == 'F') {
                uart_write_str("\r\n[APP] Calling SRAM stub (expect [APP MemManage])...\r\n");
                call_sram_stub();
            }
        }
        if (timer_expired(&timer, period, s_ticks)) {
            led_set(LED3_G, on);
            on = !on;
        }
    }
}

__attribute__((noreturn)) void _reset(void) {
    extern long _sbss, _ebss, _sdata, _edata, _sidata;
    for (long *dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
    for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;) *dst++ = *src++;
    main();
    for (;;) (void)0;
}

extern void _estack(void);
__attribute__((section(".vectors"))) void (*const tab[16 + 140])(void) = {
    [0]  = _estack,
    [1]  = _reset,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [6]  = UsageFault_Handler,
    [15] = SysTick_Handler,
};

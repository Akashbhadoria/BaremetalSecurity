#include "common.h"

void HardFault_Handler(void) {
    uart_printf("\r\n[BOOT HardFault] HFSR=0x%x CFSR=0x%x\r\n", SCB_HFSR, SCB_CFSR);
    for (;;) {}
}

void MemManage_Handler(void) {
    uart_printf("\r\n[BOOT MemManage] CFSR=0x%x\r\n", SCB_CFSR);
    for (;;) {}
}

void UsageFault_Handler(void) {
    uart_printf("\r\n[BOOT UsageFault] CFSR=0x%x\r\n", SCB_CFSR);
    for (;;) {}
}

static bool app_vector_valid(uint32_t base, uint32_t end,
                             uint32_t *out_sp, uint32_t *out_pc) {
    uint32_t sp = REG32(base + 0);
    uint32_t pc = REG32(base + 4);

    if (sp <= SRAM_BASE || sp > (SRAM_END + 1UL) || (sp & 7UL) != 0UL) return false;
    if ((pc & 1UL) == 0UL) return false;

    uint32_t pc_addr = pc & ~1UL;
    if (pc_addr < base || pc_addr >= end) return false;

    *out_sp = sp;
    *out_pc = pc;
    return true;
}

static void deinit_before_jump(void) {
    /* 1. Drain last UART byte before touching LPUART or clocks */
    while (!(LPUART1->ISR & LPUART_ISR_TC)) {}

    /* 2. Mask interrupts during teardown (APP re-enables with cpsie i) */
    __asm volatile ("cpsid i" ::: "memory");

    /* 3. Stop SysTick and clear pending SysTick / PendSV */
    SYSTICK->CTRL = 0;
    SYSTICK->LOAD = 0;
    SYSTICK->VAL  = 0;
    SCB_ICSR = BIT(25) | BIT(27);  /* PENDSTCLR | PENDSVCLR */

    /* 4. Disable and clear all NVIC external IRQs (covers up to 256 IRQs) */
    for (uint32_t i = 0; i < 8UL; i++) {
        REG32(0xE000E180UL + i * 4UL) = 0xFFFFFFFFUL;  /* ICER */
        REG32(0xE000E280UL + i * 4UL) = 0xFFFFFFFFUL;  /* ICPR */
    }

    /* 5. Disable MPU so APP starts from a clean default map */
    dsb();
    MPU_CTRL = 0;
    dsb();
    isb();

    /* 6. Turn off LPUART1 and clear pending errors */
    LPUART1->CR1 = 0;
    LPUART1->ICR = LPUART_ISR_ERRMASK;
    (void)LPUART1->RDR;

    /* 7. Return SYSCLK to 4 MHz MSIS and disable PLL1 */
    RCC->CR |= BIT(0);                          /* MSISON */
    (void)wait_for(&RCC->CR, BIT(2), BIT(2));   /* MSISRDY */
    RCC->CFGR1 &= ~3UL;                         /* SW = 00 (MSIS) */
    (void)wait_for(&RCC->CFGR1, 3UL << 2, 0);   /* SWS == 00 */
    RCC->CR &= ~BIT(24);                        /* PLL1ON = 0 */
    (void)wait_for(&RCC->CR, BIT(25), 0);       /* PLL1RDY == 0 */
    FLASH->ACR &= ~0xFUL;                       /* 0 wait states safe at 4 MHz */
    (void)wait_for(&FLASH->ACR, 0xFUL, 0);

    dsb();
    isb();
}

static __attribute__((noreturn)) void arch_jump(uint32_t vtor, uint32_t sp, uint32_t pc) {
    uint32_t vtor_reg = 0xE000ED08UL;
    __asm volatile (
        "movs  r3, #0       \n"
        "msr   msplim, r3   \n"   /* Clear BOOT's MSPLIM before updating MSP */
        "str   %0, [%3]     \n"   /* SCB_VTOR = APP_BASE */
        "dsb   0xF          \n"
        "isb   0xF          \n"
        "msr   control, r3  \n"   /* Privileged Thread mode, MSP, clear FPCA */
        "isb   0xF          \n"
        "msr   msp, %1      \n"   /* Switch MSP (no stack accesses after this!) */
        "isb   0xF          \n"
        "bx    %2           \n"   /* Jump to APP _reset (Thumb bit set) */
        :
        : "r"(vtor), "r"(sp), "r"(pc), "r"(vtor_reg)
        : "r3", "memory"
    );
    __builtin_unreachable();
}

static void recovery_print_help(void) {
    uart_write_str("\r\n[RECOVERY] H=help V=ver F=flash M=page127 X=reset Q=boot_app\r\n");
}

static void recovery_mode(uint32_t freq, const char *reason) {
    led_set(LED3_R, false);
    led_set(LED3_G, false);
    uart_printf("\r\n=== BOOT RECOVERY (%s) ===\r\n", reason);
    recovery_print_help();
    uart_write_str("rec> ");

    systick_polled_start_1ms(freq);
    uint32_t ms = 0;
    bool led_on = false;

    for (;;) {
        systick_wait_1ms();
        if (++ms >= 120UL) { ms = 0; led_on = !led_on; led_set(LED3_B, led_on); }

        uint8_t ch = 0;
        if (!uart_try_read_byte(&ch) || ch == '\r' || ch == '\n') continue;
        uart_printf("%c\r\n", (char)ch);

        switch (ch) {
            case 'H': case 'h': case '?': recovery_print_help(); break;
            case 'V': case 'v':
                uart_printf("  boot=day04-v1 clk=%u VTOR=0x%x CPUID=0x%x\r\n",
                            freq, SCB_VTOR, SCB_CPUID);
                break;
            case 'F': case 'f':
                flash_dump_info();
                uart_printf("  APP[0..1]=0x%x 0x%x  Bank2[0]=0x%x\r\n",
                            REG32(APP_BASE), REG32(APP_BASE + 4), REG32(0x08100000UL));
                break;
            case 'M': case 'm':
                uart_printf("  0x081FE000: 0x%x 0x%x 0x%x 0x%x\r\n",
                            REG32(TEST_PAGE_ADDR + 0), REG32(TEST_PAGE_ADDR + 4),
                            REG32(TEST_PAGE_ADDR + 8), REG32(TEST_PAGE_ADDR + 12));
                break;
            case 'X': case 'x':
                uart_write_str("  Resetting...\r\n");
                system_reset();
                break;
            case 'Q': case 'q':
                led_set(LED3_B, false);
                return;
            default:
                uart_printf("  Unknown '%c'\r\n", (char)ch);
                break;
        }
        uart_write_str("rec> ");
    }
}

int main(void) {
    uint32_t freq = platform_init();
    stack_limit_init();
    mpu_init_sram_xn();

    uart_printf("\r\n[BOOT] day04-v1 clk=%u VTOR=0x%x shared=0x%x\r\n",
                freq, SCB_VTOR, (uint32_t)(uintptr_t)&s_boot_magic);

    if (s_boot_magic == RECOVERY_MAGIC) {
        s_boot_magic = 0;  /* Consume once */
        recovery_mode(freq, "noinit-magic");
    } else {
        uart_write_str("[BOOT] Send 'R' within 2s for recovery...\r\n");
        led_set(LED3_G, true);
        systick_polled_start_1ms(freq);
        for (uint32_t ms = 0; ms < 2000UL; ms++) {
            uint8_t ch = 0;
            if (uart_try_read_byte(&ch) && (ch == 'R' || ch == 'r')) {
                led_set(LED3_G, false);
                recovery_mode(freq, "uart-key");
                break;
            }
            systick_wait_1ms();
        }
        led_set(LED3_G, false);
    }

    for (;;) {
        uint32_t app_sp = 0, app_pc = 0;
        if (app_vector_valid(APP_BASE, APP_END, &app_sp, &app_pc)) {
            uart_printf("[BOOT] Jumping -> APP_BASE=0x%x SP=0x%x PC=0x%x\r\n",
                        APP_BASE, app_sp, app_pc);
            deinit_before_jump();
            arch_jump(APP_BASE, app_sp, app_pc);
        }
        recovery_mode(freq, "invalid-app-vector");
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
    [0] = _estack,
    [1] = _reset,
    [3] = HardFault_Handler,
    [4] = MemManage_Handler,
    [6] = UsageFault_Handler,
};

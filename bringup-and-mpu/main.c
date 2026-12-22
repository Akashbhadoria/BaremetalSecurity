#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>

#define BIT(x) (1UL << (x))
#define PIN(bank, num) ((((bank) - 'A') << 8) | (num))
#define PINNO(pin) (pin & 255)
#define PINBANK(pin) (pin >> 8)
#define LED3_R PIN('H', 10)
#define LED3_G PIN('H', 11)
#define LED3_B PIN('H', 12)
#define UART_TX PIN('G', 7)
#define UART_RX PIN('G', 8)
#define SYSTICK ((struct systick *) 0xe000e010)

#define REG32(a)      (*(volatile uint32_t *) (a))
struct rcc {
    volatile uint32_t CR;                 /* 0x000 */
    volatile uint32_t RESERVED0[1];       /* 0x004 */
    volatile uint32_t ICSCR1;             /* 0x008 */
    volatile uint32_t ICSCR2;             /* 0x00C */
    volatile uint32_t ICSCR3;             /* 0x010 */
    volatile uint32_t CRRCR;              /* 0x014 */
    volatile uint32_t RESERVED1[1];       /* 0x018 */
    volatile uint32_t CFGR1;              /* 0x01C */
    volatile uint32_t CFGR2;              /* 0x020 */
    volatile uint32_t CFGR3;              /* 0x024 */
    volatile uint32_t PLL1CFGR;           /* 0x028 */
    volatile uint32_t PLL2CFGR;           /* 0x02C */
    volatile uint32_t PLL3CFGR;           /* 0x030 */
    volatile uint32_t PLL1DIVR;           /* 0x034 */
    volatile uint32_t PLL1FRACR;          /* 0x038 */
    volatile uint32_t PLL2DIVR;           /* 0x03C */
    volatile uint32_t PLL2FRACR;          /* 0x040 */
    volatile uint32_t PLL3DIVR;           /* 0x044 */
    volatile uint32_t PLL3FRACR;          /* 0x048 */
    volatile uint32_t RESERVED2[1];       /* 0x04C */
    volatile uint32_t CIER;               /* 0x050 */
    volatile uint32_t CIFR;               /* 0x054 */
    volatile uint32_t CICR;               /* 0x058 */
    volatile uint32_t RESERVED3[1];       /* 0x05C */
    volatile uint32_t AHB1RSTR;           /* 0x060 */
    volatile uint32_t AHB2RSTR1;          /* 0x064 */
    volatile uint32_t AHB2RSTR2;          /* 0x068 */
    volatile uint32_t AHB3RSTR;           /* 0x06C */
    volatile uint32_t RESERVED4[1];       /* 0x070 */
    volatile uint32_t APB1RSTR1;          /* 0x074 */
    volatile uint32_t APB1RSTR2;          /* 0x078 */
    volatile uint32_t APB2RSTR;           /* 0x07C */
    volatile uint32_t APB3RSTR;           /* 0x080 */
    volatile uint32_t RESERVED5[1];       /* 0x084 */
    volatile uint32_t AHB1ENR;            /* 0x088 */
    volatile uint32_t AHB2ENR1;           /* 0x08C */
    volatile uint32_t AHB2ENR2;           /* 0x090 */
    volatile uint32_t AHB3ENR;            /* 0x094 */
    volatile uint32_t RESERVED6[1];       /* 0x098 */
    volatile uint32_t APB1ENR1;           /* 0x09C */
    volatile uint32_t APB1ENR2;           /* 0x0A0 */
    volatile uint32_t APB2ENR;            /* 0x0A4 */
    volatile uint32_t APB3ENR;            /* 0x0A8 */
    volatile uint32_t RESERVED7[1];       /* 0x0AC */
    volatile uint32_t AHB1SMENR;          /* 0x0B0 */
    volatile uint32_t AHB2SMENR1;         /* 0x0B4 */
    volatile uint32_t AHB2SMENR2;         /* 0x0B8 */
    volatile uint32_t AHB3SMENR;          /* 0x0BC */
    volatile uint32_t RESERVED8[1];       /* 0x0C0 */
    volatile uint32_t APB1SMENR1;         /* 0x0C4 */
    volatile uint32_t APB1SMENR2;         /* 0x0C8 */
    volatile uint32_t APB2SMENR;          /* 0x0CC */
    volatile uint32_t APB3SMENR;          /* 0x0D0 */
    volatile uint32_t RESERVED9[1];       /* 0x0D4 */
    volatile uint32_t SRDAMR;             /* 0x0D8 */
    volatile uint32_t RESERVED10[1];      /* 0x0DC: no row in the manual */
    volatile uint32_t CCIPR1;             /* 0x0E0 */
    volatile uint32_t CCIPR2;             /* 0x0E4 */
    volatile uint32_t CCIPR3;             /* 0x0E8 */
    volatile uint32_t RESERVED11[1];      /* 0x0EC: no row in the manual */
    volatile uint32_t BDCR;               /* 0x0F0 */
    volatile uint32_t CSR;                /* 0x0F4 */
    volatile uint32_t RESERVED12[6];      /* 0x0F8-0x10C */
    volatile uint32_t SECCFGR;            /* 0x110 */
    volatile uint32_t PRIVCFGR;           /* 0x114 */
};
#define RCC ((struct rcc *) 0x46020C00UL)
#define RCC_ASSERT(m, off) \
_Static_assert(offsetof(struct rcc, m) == (off), "RCC " #m " offset")
RCC_ASSERT(CR,         0x000);  RCC_ASSERT(ICSCR1,     0x008);
RCC_ASSERT(CRRCR,      0x014);  RCC_ASSERT(CFGR1,      0x01C);
RCC_ASSERT(CFGR3,      0x024);  RCC_ASSERT(PLL1CFGR,   0x028);
RCC_ASSERT(PLL1DIVR,   0x034);  RCC_ASSERT(PLL3FRACR,  0x048);
RCC_ASSERT(CIER,       0x050);  RCC_ASSERT(CICR,       0x058);
RCC_ASSERT(AHB1RSTR,   0x060);  RCC_ASSERT(AHB3RSTR,   0x06C);
RCC_ASSERT(APB1RSTR1,  0x074);  RCC_ASSERT(APB3RSTR,   0x080);
RCC_ASSERT(AHB1ENR,    0x088);  RCC_ASSERT(AHB2ENR1,   0x08C);
RCC_ASSERT(AHB3ENR,    0x094);  RCC_ASSERT(APB1ENR1,   0x09C);
RCC_ASSERT(APB3ENR,    0x0A8);  RCC_ASSERT(AHB1SMENR,  0x0B0);
RCC_ASSERT(APB1SMENR1, 0x0C4);  RCC_ASSERT(APB3SMENR,  0x0D0);
RCC_ASSERT(SRDAMR,     0x0D8);  RCC_ASSERT(CCIPR1,     0x0E0);
RCC_ASSERT(CCIPR3,     0x0E8);  RCC_ASSERT(BDCR,       0x0F0);
RCC_ASSERT(CSR,        0x0F4);  RCC_ASSERT(SECCFGR,    0x110);
RCC_ASSERT(PRIVCFGR,   0x114);
_Static_assert(sizeof(struct rcc) == 0x118, "RCC size");

#define PWR_BASE      0x46020800UL
#define PWR_VOSR      REG32(PWR_BASE + 0x00CUL)
#define PWR_SVMCR  REG32(PWR_BASE + 0x10UL)
/* FLASH (non-secure) */
#define FLASH_BASE_NS 0x40022000UL
#define FLASH_ACR     REG32(FLASH_BASE_NS + 0x000UL)   /* TODO: confirm ACR offset */
#define FLASH_LATENCY_160 4UL                          /* TODO: confirm from LPM=0 table */
/* LPUART (non-secure) */
#define LPUART1_BASE 0x46002400UL
#define LPUART1_CR1 REG32(LPUART1_BASE + 0x00UL)
#define LPUART1_BRR REG32(LPUART1_BASE + 0x0CUL)
#define LPUART1_ISR REG32(LPUART1_BASE + 0x1CUL)
#define LPUART1_TDR REG32(LPUART1_BASE + 0x28UL)
#define USE_BOOSTER   0   /* Table 132: only if VDD < 2.4 V; check BOOSTEN text */

/* Cortex-M33 SCB & PMSAv8 MPU (Private Peripheral Bus) */
#define SCB_VTOR      REG32(0xE000ED08UL)   /* Vector Table Offset Register */
#define SCB_SHCSR     REG32(0xE000ED24UL)   /* bit 16=MEMFAULTENA, bit 18=USGFAULTENA */
#define SCB_CFSR      REG32(0xE000ED28UL)   /* [7:0]=MMFSR, [15:8]=BFSR, [31:16]=UFSR */
#define SCB_HFSR      REG32(0xE000ED2CUL)
#define SCB_MMFAR     REG32(0xE000ED34UL)

#define MPU_TYPE      REG32(0xE000ED90UL)   /* [15:8] = region count (8 on STM32U585) */
#define MPU_CTRL      REG32(0xE000ED94UL)   /* bit 0=ENABLE, bit 2=PRIVDEFENA */
#define MPU_RNR       REG32(0xE000ED98UL)
#define MPU_RBAR      REG32(0xE000ED9CUL)   /* [31:5]=BASE, [4:3]=SH, [2:1]=AP, [0]=XN */
#define MPU_RLAR      REG32(0xE000EDA0UL)   /* [31:5]=LIMIT, [3:1]=AttrIndx, [0]=EN */
#define MPU_MAIR0     REG32(0xE000EDC0UL)

#define SRAM_BASE     0x20000000UL
#define SRAM_END      0x200BFFFFUL          /* 768 KB SRAM1+SRAM2+SRAM3 */

/* Set to 1 to trigger & verify the MPU fault; set to 0 for normal blinking with MPU active */
#define TEST_MPU_FAULT 1

static volatile uint16_t s_led = LED3_R;
struct gpio {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2], BRR, HSLVR, SECCFGR;
};
#define GPIO(bank) ((struct gpio *) (0x42020000UL + 0x400UL * (bank)))
enum { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG };

static inline void gpio_set_mode(uint16_t pin, uint8_t mode) {
    struct gpio *gpio = GPIO(PINBANK(pin));
    int n = PINNO(pin);
    gpio->MODER &= ~(3U << (n * 2));
    gpio->MODER |= (mode & 3U) << (n * 2);
}
struct systick { volatile uint32_t CTRL, LOAD, VAL, CALIB; };


static inline void gpio_write(uint16_t pin, bool val) {
    struct gpio *gpio = GPIO(PINBANK(pin));
    gpio->BSRR = (1U << PINNO(pin)) << (val ? 0 : 16);
}

/* RCC register block, RM0456 (non-secure base 0x46020C00) */

static inline void led_set(uint16_t pin, bool on) { gpio_write(pin, !on); }
static volatile uint32_t s_ticks;
void SysTick_Handler(void) { s_ticks++; }

static inline void systick_init(uint32_t ticks) {
    if ((ticks - 1) > 0xffffff) return;
    SYSTICK->LOAD = ticks-1;
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = BIT(0) | BIT(1) | BIT(2);
}

/* ---- new: clock setup ---- */

static bool wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t val) {
    for (uint32_t i = 0; i < 100000UL; i++) {
        if ((*reg & mask) == val) return true;
    }
    return false;
}

static bool clock_init_160mhz(void) {
    /* 1. PWR clock (AHB3ENR resets to 0x80000000, so use |=) */
    RCC->AHB3ENR |= BIT(2);
    (void) RCC->AHB3ENR;

    /* 2. Voltage range 1 (VOS = 11, bits 17:16), wait for VOSRDY (bit 15) */
    PWR_VOSR |= (3UL << 16);
    if (!wait_for(&PWR_VOSR, BIT(15), BIT(15))) return false;

    /* 3. PLL1 input side (PLL off): SRC=01 MSIS, RGE=00, M=/1, MBOOST=/1, REN=1 */
    RCC->PLL1CFGR = (1UL << 0) | (0UL << 2) | (0UL << 8) | (0UL << 12) | BIT(18);

    /* 4. N = 80 (stored 79), R = 2 (stored 1); clear only the N and R fields */
    uint32_t divr = RCC->PLL1DIVR;
    divr &= ~(0x1FFUL | (0x7FUL << 24));
    divr |= (79UL << 0) | (1UL << 24);
    RCC->PLL1DIVR = divr;

    #if USE_BOOSTER
    /* 5. Booster, after PLL1CFGR is written */
    PWR_VOSR |= BIT(18);
    if (!wait_for(&PWR_VOSR, BIT(14), BIT(14))) return false;
    #endif

    /* 6. Flash wait states BEFORE raising the clock */
    FLASH_ACR = (FLASH_ACR & ~0xFUL) | FLASH_LATENCY_160;
    if (!wait_for(&FLASH_ACR, 0xFUL, FLASH_LATENCY_160)) return false;

    /* 7. Start PLL1 (bit 24), wait for PLL1RDY (bit 25) */
    RCC->CR |= BIT(24);
    if (!wait_for(&RCC->CR, BIT(25), BIT(25))) return false;

    /* 8. SYSCLK = PLL1 (SW = 11), wait for SWS (bits 3:2) = 11 */
    RCC->CFGR1 = (RCC->CFGR1 & ~3UL) | 3UL;   /* TODO: confirm SWS encoding */
    if (!wait_for(&RCC->CFGR1, 3UL << 2, 3UL << 2)) return false;

    return true;
}

static void uart_write_byte(uint8_t c) {
    while (!(LPUART1_ISR & BIT(7))) {}     /* wait until TDR is empty */
        LPUART1_TDR = c;
}

bool timer_expired(uint32_t *t, uint32_t prd, uint32_t now) {
    if (now + prd < *t) *t = 0;
    if (*t == 0) *t = now + prd;
    if (*t > now) return false;
    *t = (now - *t) > prd ? now + prd : *t + prd;
    return true;
}

static void uart_write_str(const char *s) {
    while (*s != '\0') {
        uart_write_byte((uint8_t)*s);
        s++;
    }
}

static void uart_write_uint(uint32_t n) {
    char buf[10];                          /* max uint32_t is 4,294,967,295 (10 digits) */
    uint32_t i = sizeof(buf);              /* index one past the last slot */

    if (n == 0) {
        uart_write_byte('0');
        return;
    }

    while (n != 0) {
        --i;                               /* step i back by one */
        buf[i] = (char)('0' + (n % 10));   /* store digit as char */
        n = n / 10;
    }

    while (i < sizeof(buf)) {
        uart_write_byte(buf[i]);           /* send buf[i], then step i forward */
        ++i;
    }
}

static void uart_write_hex(uint32_t n) {
    static const char digits[] = "0123456789abcdef";
    for (int shift = 28; shift >= 0; shift -= 4)
        uart_write_byte((uint8_t)digits[(n >> shift) & 0xF]);
}

static void uart_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt != '\0'; fmt++) {
        if (*fmt != '%') { uart_write_byte((uint8_t)*fmt); continue; }
        fmt++;                                   /* look at the character after '%' */
        switch (*fmt) {
            case 's': uart_write_str(va_arg(ap, const char *)); break;
            case 'u': uart_write_uint(va_arg(ap, uint32_t)); break;
            case 'x': uart_write_hex(va_arg(ap, uint32_t)); break;
            case 'c': uart_write_byte((uint8_t)va_arg(ap, int)); break;
            case 'd': {
                int v = va_arg(ap, int);
                if (v < 0) { uart_write_byte('-'); uart_write_uint(0U - (uint32_t)v); }
                else uart_write_uint((uint32_t)v);
                break;
            }
            case '%': uart_write_byte('%'); break;
            case '\0': va_end(ap); return;           /* format ended right after '%' */
            default: uart_write_byte('%'); uart_write_byte((uint8_t)*fmt); break;
        }
    }
    va_end(ap);
}

static inline void dsb(void) { __asm volatile ("dsb 0xF" ::: "memory"); }
static inline void isb(void) { __asm volatile ("isb 0xF" ::: "memory"); }

static void mpu_init_sram_xn(void) {
    /* Route MemManage & UsageFault to their own handlers instead of escalating to HardFault */
    SCB_SHCSR |= BIT(16) | BIT(18);

    dsb();
    MPU_CTRL = 0;

    /* Attr0 = 0x44: Normal memory, Outer & Inner Non-cacheable */
    MPU_MAIR0 = 0x44UL;

    /* Region 0: 768 KB SRAM -> RW (AP=01), Non-shareable (SH=00), Execute-Never (XN=1) */
    MPU_RNR  = 0;
    MPU_RBAR = (SRAM_BASE & ~0x1FUL) | (0UL << 3) | (1UL << 1) | BIT(0);
    MPU_RLAR = (SRAM_END  & ~0x1FUL) | (0UL << 1) | BIT(0);

    /* Enable MPU + PRIVDEFENA (default map still applies to Flash and peripherals) */
    MPU_CTRL = BIT(2) | BIT(0);
    dsb();
    isb();
}

static void stack_limit_init(void) {
    extern long _ebss;
    /* Guard the top of .bss so stack overflow can never silently overwrite globals */
    uint32_t limit = ((uint32_t)(uintptr_t)&_ebss + 7UL) & ~7UL;
    __asm volatile ("msr msplim, %0" :: "r"(limit) : "memory");
    isb();
}

/* Non-const -> placed in .data (SRAM). 0x4770 = Thumb "bx lr", 0xBF00 = "nop" */
static uint16_t sram_stub[2] __attribute__((aligned(4))) = { 0x4770, 0xBF00 };

static void call_sram_stub(void) {
    void (*volatile fn)(void) = (void (*)(void))((uintptr_t)sram_stub | 1UL);
    fn();
}

void MemManage_Handler(void) {
    uint32_t cfsr  = SCB_CFSR;
    uint32_t mmfsr = cfsr & 0xFFUL;
    uart_printf("\r\n[MemManage] CFSR=0x%x MMFSR=0x%x MMFAR=0x%x\r\n",
                cfsr, mmfsr, SCB_MMFAR);
    uart_printf("  IACCVIOL=%u DACCVIOL=%u MMARVALID=%u\r\n",
                (uint32_t)((mmfsr >> 0) & 1U),
                (uint32_t)((mmfsr >> 1) & 1U),
                (uint32_t)((mmfsr >> 7) & 1U));
    for (;;) {
        led_set(LED3_R, true);
        for (volatile uint32_t i = 0; i < 2000000UL; i++) {}
        led_set(LED3_R, false);
        for (volatile uint32_t i = 0; i < 2000000UL; i++) {}
    }
}

void UsageFault_Handler(void) {
    uint32_t cfsr = SCB_CFSR;
    uart_printf("\r\n[UsageFault] CFSR=0x%x STKOF=%u\r\n",
                cfsr, (uint32_t)((cfsr >> 20) & 1U));
    for (;;) {}
}

void HardFault_Handler(void) {
    uart_printf("\r\n[HardFault] HFSR=0x%x CFSR=0x%x\r\n", SCB_HFSR, SCB_CFSR);
    for (;;) {}
}
int main(void) {
    RCC->AHB2ENR1 |= BIT(PINBANK(LED3_R));
    RCC->AHB2ENR1 |= BIT(6);
    RCC->APB3ENR  |= BIT(6);      /* LPUART1EN */
    RCC->CCIPR3 &= ~7UL;      /* clear LPUART1SEL[2:0] */
    RCC->CCIPR3 |=  1UL;      /* 001 = SYSCLK = 160 MHz */

    for (uint16_t p = LED3_R; p <= LED3_B; p++) {

        led_set(p, false);
        gpio_set_mode(p, GPIO_MODE_OUTPUT);
    }
    uint32_t freq = clock_init_160mhz() ? 160000000UL : 4000000UL;
    PWR_SVMCR |= BIT(29);          /* NEW: IO2SV */

    struct gpio *g = GPIO(PINBANK(UART_TX));        /* both pins are on port G */
    g->AFR[0] &= ~(0xFUL << 28);
    g->AFR[0] |=  (8UL   << 28);
    g->AFR[1] &= ~(0xFUL);
    g->AFR[1] |=  (8UL );
    gpio_set_mode(UART_TX, GPIO_MODE_AF);
    gpio_set_mode(UART_RX, GPIO_MODE_AF);


    LPUART1_BRR = (uint32_t)((256ULL * freq) / 115200ULL);                    /* 256 * 160 MHz / 115200 */
    LPUART1_CR1 |= BIT(3);                     /* TE */
    LPUART1_CR1 |= BIT(2);                     /* RE */
    LPUART1_CR1 |= BIT(0);                     /* UE, */


    uart_write_str("hello\r\n");
    uart_write_uint(12345);       uart_write_str("\r\n");
    uart_write_uint(0);           uart_write_str("\r\n");
    uart_write_uint(4294967295UL); uart_write_str("\r\n");
    uart_printf("clk=%d Hz, brr=0x%x, %s %c\r\n", 160000000, 0x56ce4, "ok", 'Z');
    uart_printf("neg=%d pct=100%%\r\n", -42);

    stack_limit_init();
    uart_printf("VTOR=0x%x MPU_REGIONS=%u stub=0x%x\r\n",
                SCB_VTOR, (uint32_t)((MPU_TYPE >> 8) & 0xFFU),
                (uint32_t)(uintptr_t)sram_stub);

    #if TEST_MPU_FAULT
    uart_write_str("1) Calling SRAM before MPU...\r\n");
    call_sram_stub();
    uart_write_str("   OK (SRAM was executable by default)\r\n");
    #endif

    mpu_init_sram_xn();

    #if TEST_MPU_FAULT
    uart_write_str("2) MPU XN enabled; calling SRAM again...\r\n");
    call_sram_stub();   /* Traps into MemManage_Handler -> fast red blink */
    #endif


    systick_init(freq / 1000);
    uint32_t timer = 0, period = 500;
    for (;;) {
        if (timer_expired(&timer, period, s_ticks)) {
            static bool on;
            uint16_t led = s_led;
            for (uint16_t p = LED3_R; p <= LED3_B; p++)
                led_set(p, on && p == led);
            on = !on;
        }
    }
    return 0;
}

__attribute__((noreturn)) void _reset(void) {
    extern long _sbss, _ebss, _sdata, _edata, _sidata;
    for (long *dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
    for (long *dst = &_sdata, *src = &_sidata; dst < &_edata;) *dst++ = *src++;
    main();
    for (;;) (void) 0;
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

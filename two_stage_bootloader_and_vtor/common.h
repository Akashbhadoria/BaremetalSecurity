#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>

#define BIT(x)        (1UL << (x))
#define PIN(bank,num) ((((bank) - 'A') << 8) | (num))
#define PINNO(pin)    ((pin) & 255)
#define PINBANK(pin)  ((pin) >> 8)
#define REG32(a)      (*(volatile uint32_t *)(a))

#define LED3_R  PIN('H', 10)
#define LED3_G  PIN('H', 11)
#define LED3_B  PIN('H', 12)
#define UART_TX PIN('G', 7)
#define UART_RX PIN('G', 8)

/* Bank 1 partition boundaries (8 KB page aligned; Bank 2 untouched) */
#define BOOT_BASE       0x08000000UL
#define APP_BASE        0x08008000UL
#define APP_END         0x08080000UL
#define TEST_PAGE_ADDR  0x081FE000UL
#define OTP_BASE_ADDR   0x0BFA0000UL

#define SRAM_BASE       0x20000000UL
#define SRAM_END        0x200BFFFFUL
#define RECOVERY_MAGIC  0xB00710ADUL
#define USE_BOOSTER     0

/* Fixed mailbox in .shared (0x20000000 in both boot.elf and app.elf) */
__attribute__((section(".shared"), used)) static volatile uint32_t s_boot_magic;

/* ---- RCC (RM0456, non-secure base 0x46020C00) ---- */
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
    volatile uint32_t RESERVED10[1];      /* 0x0DC */
    volatile uint32_t CCIPR1;             /* 0x0E0 */
    volatile uint32_t CCIPR2;             /* 0x0E4 */
    volatile uint32_t CCIPR3;             /* 0x0E8 */
    volatile uint32_t RESERVED11[1];      /* 0x0EC */
    volatile uint32_t BDCR;               /* 0x0F0 */
    volatile uint32_t CSR;                /* 0x0F4 */
    volatile uint32_t RESERVED12[6];      /* 0x0F8-0x10C */
    volatile uint32_t SECCFGR;            /* 0x110 */
    volatile uint32_t PRIVCFGR;           /* 0x114 */
};
#define RCC ((struct rcc *)0x46020C00UL)
_Static_assert(offsetof(struct rcc, CR)       == 0x000, "RCC CR");
_Static_assert(offsetof(struct rcc, CFGR1)    == 0x01C, "RCC CFGR1");
_Static_assert(offsetof(struct rcc, PLL1CFGR) == 0x028, "RCC PLL1CFGR");
_Static_assert(offsetof(struct rcc, PLL1DIVR) == 0x034, "RCC PLL1DIVR");
_Static_assert(offsetof(struct rcc, AHB2ENR1) == 0x08C, "RCC AHB2ENR1");
_Static_assert(offsetof(struct rcc, AHB3ENR)  == 0x094, "RCC AHB3ENR");
_Static_assert(offsetof(struct rcc, APB3ENR)  == 0x0A8, "RCC APB3ENR");
_Static_assert(offsetof(struct rcc, CCIPR3)   == 0x0E8, "RCC CCIPR3");
_Static_assert(sizeof(struct rcc)             == 0x118, "RCC size");

#define PWR_BASE  0x46020800UL
#define PWR_VOSR  REG32(PWR_BASE + 0x00CUL)
#define PWR_SVMCR REG32(PWR_BASE + 0x010UL)

/* ---- FLASH (RM0456, non-secure base 0x40022000) ---- */
struct flash {
    volatile uint32_t ACR;           /* 0x000 */
    volatile uint32_t RESERVED0[1];  /* 0x004 */
    volatile uint32_t NSKEYR;        /* 0x008 */
    volatile uint32_t SECKEYR;       /* 0x00C */
    volatile uint32_t OPTKEYR;       /* 0x010 */
    volatile uint32_t RESERVED1[1];  /* 0x014 */
    volatile uint32_t PDKEY1R;       /* 0x018 */
    volatile uint32_t PDKEY2R;       /* 0x01C */
    volatile uint32_t NSSR;          /* 0x020 */
    volatile uint32_t SECSR;         /* 0x024 */
    volatile uint32_t NSCR;          /* 0x028 */
    volatile uint32_t SECCR;         /* 0x02C */
    volatile uint32_t ECCR;          /* 0x030 */
    volatile uint32_t OPSR;          /* 0x034 */
    volatile uint32_t RESERVED2[2];  /* 0x038-0x03C */
    volatile uint32_t OPTR;          /* 0x040 */
};
#define FLASH ((struct flash *)0x40022000UL)
_Static_assert(offsetof(struct flash, ACR)  == 0x000, "FLASH ACR");
_Static_assert(offsetof(struct flash, NSSR) == 0x020, "FLASH NSSR");
_Static_assert(offsetof(struct flash, NSCR) == 0x028, "FLASH NSCR");
_Static_assert(offsetof(struct flash, OPTR) == 0x040, "FLASH OPTR");
_Static_assert(sizeof(struct flash)         == 0x044, "FLASH size");
#define FLASH_LATENCY_160 4UL

/* ---- LPUART1 (RM0456, non-secure base 0x46002400) ---- */
struct lpuart {
    volatile uint32_t CR1;           /* 0x00 */
    volatile uint32_t CR2;           /* 0x04 */
    volatile uint32_t CR3;           /* 0x08 */
    volatile uint32_t BRR;           /* 0x0C */
    volatile uint32_t RESERVED0[2];  /* 0x10-0x14 */
    volatile uint32_t RQR;           /* 0x18 */
    volatile uint32_t ISR;           /* 0x1C */
    volatile uint32_t ICR;           /* 0x20 */
    volatile uint32_t RDR;           /* 0x24 */
    volatile uint32_t TDR;           /* 0x28 */
    volatile uint32_t PRESC;         /* 0x2C */
};
#define LPUART1 ((struct lpuart *)0x46002400UL)
_Static_assert(offsetof(struct lpuart, CR1) == 0x00, "LPUART CR1");
_Static_assert(offsetof(struct lpuart, BRR) == 0x0C, "LPUART BRR");
_Static_assert(offsetof(struct lpuart, ISR) == 0x1C, "LPUART ISR");
_Static_assert(offsetof(struct lpuart, ICR) == 0x20, "LPUART ICR");
_Static_assert(offsetof(struct lpuart, RDR) == 0x24, "LPUART RDR");
_Static_assert(offsetof(struct lpuart, TDR) == 0x28, "LPUART TDR");
_Static_assert(sizeof(struct lpuart)        == 0x30, "LPUART size");

#define LPUART_ISR_ERRMASK (BIT(0) | BIT(1) | BIT(2) | BIT(3))
#define LPUART_ISR_RXNE    BIT(5)
#define LPUART_ISR_TC      BIT(6)
#define LPUART_ISR_TXE     BIT(7)

/* ---- GPIO & Core PPB ---- */
struct gpio {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2], BRR, HSLVR, SECCFGR;
};
#define GPIO(bank) ((struct gpio *)(0x42020000UL + 0x400UL * (bank)))
enum { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT, GPIO_MODE_AF, GPIO_MODE_ANALOG };

struct systick { volatile uint32_t CTRL, LOAD, VAL, CALIB; };
#define SYSTICK ((struct systick *)0xE000E010UL)

#define SCB_CPUID      REG32(0xE000ED00UL)
#define SCB_ICSR       REG32(0xE000ED04UL)
#define SCB_VTOR       REG32(0xE000ED08UL)
#define SCB_AIRCR      REG32(0xE000ED0CUL)
#define SCB_SHCSR      REG32(0xE000ED24UL)
#define SCB_CFSR       REG32(0xE000ED28UL)
#define SCB_HFSR       REG32(0xE000ED2CUL)
#define SCB_MMFAR      REG32(0xE000ED34UL)
#define AIRCR_VECTKEY  (0x05FAUL << 16)
#define AIRCR_SYSRESET BIT(2)

#define MPU_TYPE       REG32(0xE000ED90UL)
#define MPU_CTRL       REG32(0xE000ED94UL)
#define MPU_RNR        REG32(0xE000ED98UL)
#define MPU_RBAR       REG32(0xE000ED9CUL)
#define MPU_RLAR       REG32(0xE000EDA0UL)
#define MPU_MAIR0      REG32(0xE000EDC0UL)

/* ---- Helpers ---- */
static inline void dsb(void) { __asm volatile ("dsb 0xF" ::: "memory"); }
static inline void isb(void) { __asm volatile ("isb 0xF" ::: "memory"); }

static inline void gpio_set_mode(uint16_t pin, uint8_t mode) {
    struct gpio *gpio = GPIO(PINBANK(pin));
    int n = PINNO(pin);
    gpio->MODER &= ~(3U << (n * 2));
    gpio->MODER |= (uint32_t)(mode & 3U) << (n * 2);
}

static inline void gpio_write(uint16_t pin, bool val) {
    GPIO(PINBANK(pin))->BSRR = (1U << PINNO(pin)) << (val ? 0 : 16);
}

static inline void led_set(uint16_t pin, bool on) { gpio_write(pin, !on); }

static inline bool wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t val) {
    for (uint32_t i = 0; i < 100000UL; i++) {
        if ((*reg & mask) == val) return true;
    }
    return false;
}

static inline bool clock_init_160mhz(void) {
    RCC->AHB3ENR |= BIT(2);
    (void)RCC->AHB3ENR;

    PWR_VOSR |= (3UL << 16);
    if (!wait_for(&PWR_VOSR, BIT(15), BIT(15))) return false;

    RCC->PLL1CFGR = (1UL << 0) | (0UL << 2) | (0UL << 8) | (0UL << 12) | BIT(18);
    uint32_t divr = RCC->PLL1DIVR;
    divr &= ~(0x1FFUL | (0x7FUL << 24));
    divr |= (79UL << 0) | (1UL << 24);
    RCC->PLL1DIVR = divr;

    #if USE_BOOSTER
    PWR_VOSR |= BIT(18);
    if (!wait_for(&PWR_VOSR, BIT(14), BIT(14))) return false;
    #endif

    FLASH->ACR = (FLASH->ACR & ~0xFUL) | FLASH_LATENCY_160;
    if (!wait_for(&FLASH->ACR, 0xFUL, FLASH_LATENCY_160)) return false;

    RCC->CR |= BIT(24);
    if (!wait_for(&RCC->CR, BIT(25), BIT(25))) return false;

    RCC->CFGR1 = (RCC->CFGR1 & ~3UL) | 3UL;
    return wait_for(&RCC->CFGR1, 3UL << 2, 3UL << 2);
}

static inline uint32_t platform_init(void) {
    RCC->AHB2ENR1 |= BIT(PINBANK(LED3_R)) | BIT(6);
    RCC->APB3ENR  |= BIT(6);
    RCC->CCIPR3    = (RCC->CCIPR3 & ~7UL) | 1UL;

    for (uint16_t p = LED3_R; p <= LED3_B; p++) {
        led_set(p, false);
        gpio_set_mode(p, GPIO_MODE_OUTPUT);
    }

    uint32_t freq = clock_init_160mhz() ? 160000000UL : 4000000UL;
    PWR_SVMCR |= BIT(29);  /* VDDIO2 valid (Port G) */

    struct gpio *g = GPIO(PINBANK(UART_TX));
    g->AFR[0] = (g->AFR[0] & ~(0xFUL << 28)) | (8UL << 28);
    g->AFR[1] = (g->AFR[1] & ~0xFUL) | 8UL;
    gpio_set_mode(UART_TX, GPIO_MODE_AF);
    gpio_set_mode(UART_RX, GPIO_MODE_AF);

    LPUART1->CR1 = 0;
    LPUART1->BRR = (uint32_t)((256ULL * freq) / 115200ULL);
    LPUART1->CR1 = BIT(3) | BIT(2) | BIT(0);  /* TE | RE | UE */
    return freq;
}

static inline void mpu_init_sram_xn(void) {
    SCB_SHCSR |= BIT(16) | BIT(18);  /* MEMFAULTENA | USGFAULTENA */
    dsb();
    MPU_CTRL = 0;
    MPU_MAIR0 = 0x44UL;
    MPU_RNR  = 0;
    MPU_RBAR = (SRAM_BASE & ~0x1FUL) | (0UL << 3) | (1UL << 1) | BIT(0);
    MPU_RLAR = (SRAM_END  & ~0x1FUL) | (0UL << 1) | BIT(0);
    MPU_CTRL = BIT(2) | BIT(0);      /* PRIVDEFENA | ENABLE */
    dsb();
    isb();
}

static inline void stack_limit_init(void) {
    extern long _ebss;
    uint32_t limit = ((uint32_t)(uintptr_t)&_ebss + 7UL) & ~7UL;
    __asm volatile ("msr msplim, %0" :: "r"(limit) : "memory");
    isb();
}

static inline void uart_write_byte(uint8_t c) {
    while (!(LPUART1->ISR & LPUART_ISR_TXE)) {}
    LPUART1->TDR = c;
}

static inline bool uart_try_read_byte(uint8_t *out) {
    uint32_t err = LPUART1->ISR & LPUART_ISR_ERRMASK;
    if (err) LPUART1->ICR = err;
    if (LPUART1->ISR & LPUART_ISR_RXNE) {
        *out = (uint8_t)(LPUART1->RDR & 0xFFU);
        return true;
    }
    return false;
}

static inline void uart_write_str(const char *s) {
    while (*s != '\0') uart_write_byte((uint8_t)*s++);
}

static inline void uart_write_uint(uint32_t n) {
    char buf[10];
    uint32_t i = sizeof(buf);
    if (n == 0) { uart_write_byte('0'); return; }
    while (n != 0) { buf[--i] = (char)('0' + (n % 10)); n /= 10; }
    while (i < sizeof(buf)) uart_write_byte((uint8_t)buf[i++]);
}

static inline void uart_write_hex(uint32_t n) {
    static const char digits[] = "0123456789abcdef";
    for (int shift = 28; shift >= 0; shift -= 4)
        uart_write_byte((uint8_t)digits[(n >> shift) & 0xF]);
}

static inline void uart_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt != '\0'; fmt++) {
        if (*fmt != '%') { uart_write_byte((uint8_t)*fmt); continue; }
        fmt++;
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
            case '\0': va_end(ap); return;
            default: uart_write_byte('%'); uart_write_byte((uint8_t)*fmt); break;
        }
    }
    va_end(ap);
}

static inline void systick_polled_start_1ms(uint32_t freq) {
    SYSTICK->LOAD = (freq / 1000UL) - 1UL;
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = BIT(0) | BIT(2);  /* TICKINT = 0 */
}

static inline void systick_wait_1ms(void) {
    while (!(SYSTICK->CTRL & BIT(16))) {}
}

static inline void system_reset(void) {
    while (!(LPUART1->ISR & LPUART_ISR_TC)) {}
    dsb();
    SCB_AIRCR = AIRCR_VECTKEY | AIRCR_SYSRESET;
    dsb();
    for (;;) {}
}

static inline void flash_dump_info(void) {
    uint32_t optr = FLASH->OPTR;
    uart_printf("\r\n[FLASH] OPTR=0x%x RDP=0x%x TZEN=%u SWAP=%u nSWBOOT0=%u\r\n",
                optr, optr & 0xFFUL, (optr >> 31) & 1UL,
                (optr >> 20) & 1UL, (optr >> 26) & 1UL);
    uart_printf("  OTP[0]=0x%x  Bank2_P127[0]=0x%x\r\n",
                REG32(OTP_BASE_ADDR), REG32(TEST_PAGE_ADDR));
}

static inline bool timer_expired(uint32_t *t, uint32_t prd, uint32_t now) {
    if (now + prd < *t) *t = 0;
    if (*t == 0) *t = now + prd;
    if (*t > now) return false;
    *t = (now - *t) > prd ? now + prd : *t + prd;
    return true;
}

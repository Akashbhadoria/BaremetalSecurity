#include "common.h"
#include "image_hdr.h"
#include "sha256.h"
#include "pubkey.h"
#include "monocypher-ed25519.h"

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

                             static uint32_t read_min_counter(void) {
                                 uint32_t v = REG32(NV_COUNTER_ADDR);
                                 return (v == 0xFFFFFFFFUL) ? 0UL : v;
                             }

                             static bool verify_app_image(uint32_t *out_sp, uint32_t *out_pc) {
                                 const struct img_hdr *hdr = (const struct img_hdr *)APP_BASE;

                                 if (hdr->magic != IMG_MAGIC || hdr->hdr_size != IMG_HDR_SIZE) {
                                     uart_write_str("[BOOT] REJECT: bad magic/hdr_size\r\n");
                                     return false;
                                 }

                                 /* Read once, then use the checked copy everywhere */
                                 uint32_t size = hdr->img_size;
                                 if (size < 8UL || size > (APP_END - APP_PAYLOAD)) {
                                     uart_write_str("[BOOT] REJECT: invalid img_size\r\n");
                                     return false;
                                 }

                                 uint8_t digest[32];
                                 sha256_ctx_t ctx;
                                 sha256_init(&ctx);
                                 sha256_update(&ctx, (const uint8_t *)APP_BASE, IMG_PREFIX_LEN);
                                 sha256_update(&ctx, (const uint8_t *)APP_PAYLOAD, size);
                                 sha256_final(&ctx, digest);

                                 uint8_t diff = 0;
                                 for (uint32_t i = 0; i < 32UL; i++) diff |= (uint8_t)(digest[i] ^ hdr->sha256[i]);
                                 if (diff != 0U) {
                                     uart_write_str("[BOOT] REJECT: SHA-256 mismatch\r\n");
                                     return false;
                                 }

                                 uint8_t msg[IMG_PREFIX_LEN + 32UL];
                                 for (uint32_t i = 0; i < IMG_PREFIX_LEN; i++) msg[i] = ((const uint8_t *)APP_BASE)[i];
                                 for (uint32_t i = 0; i < 32UL; i++) msg[IMG_PREFIX_LEN + i] = digest[i];
                                 if (crypto_ed25519_check(hdr->sig, ed25519_pubkey, msg, sizeof(msg)) != 0) {
                                     uart_write_str("[BOOT] REJECT: bad Ed25519 signature\r\n");
                                     return false;
                                 }

                                 /* Rollback check only after the counter is authenticated */
                                 uint32_t cnt = hdr->security_counter;
                                 uint32_t min_cnt = read_min_counter();
                                 if (cnt < min_cnt) {
                                     uart_printf("[BOOT] REJECT: rollback %u < min %u\r\n", cnt, min_cnt);
                                     return false;
                                 }

                                 if (!app_vector_valid(APP_PAYLOAD, APP_PAYLOAD + size, out_sp, out_pc)) {
                                     uart_write_str("[BOOT] REJECT: bad APP vector\r\n");
                                     return false;
                                 }

                                 uart_printf("[BOOT] Image OK (sec_cnt=%u, size=%u)\r\n", cnt, size);
                                 return true;
                             }

                             static void deinit_before_jump(void) {
                                 while (!(LPUART1->ISR & LPUART_ISR_TC)) {}

                                 __asm volatile ("cpsid i" ::: "memory");

                                 SYSTICK->CTRL = 0;
                                 SYSTICK->LOAD = 0;
                                 SYSTICK->VAL  = 0;
                                 SCB_ICSR = BIT(25) | BIT(27);

                                 for (uint32_t i = 0; i < 8UL; i++) {
                                     REG32(0xE000E180UL + i * 4UL) = 0xFFFFFFFFUL;  /* ICER */
                                     REG32(0xE000E280UL + i * 4UL) = 0xFFFFFFFFUL;  /* ICPR */
                                 }

                                 dsb();
                                 MPU_CTRL = 0;
                                 dsb();
                                 isb();

                                 LPUART1->CR1 = 0;
                                 LPUART1->ICR = LPUART_ISR_ERRMASK;
                                 (void)LPUART1->RDR;

                                 RCC->CR |= BIT(0);
                                 (void)wait_for(&RCC->CR, BIT(2), BIT(2));
                                 RCC->CFGR1 &= ~3UL;
                                 (void)wait_for(&RCC->CFGR1, 3UL << 2, 0);
                                 RCC->CR &= ~BIT(24);
                                 (void)wait_for(&RCC->CR, BIT(25), 0);
                                 FLASH->ACR &= ~0xFUL;
                                 (void)wait_for(&FLASH->ACR, 0xFUL, 0);

                                 dsb();
                                 isb();
                             }

                             static __attribute__((noreturn)) void arch_jump(uint32_t vtor, uint32_t sp, uint32_t pc) {
                                 uint32_t vtor_reg = 0xE000ED08UL;
                                 __asm volatile (
                                     "movs  r3, #0       \n"
                                     "msr   msplim, r3   \n"
                                     "str   %0, [%3]     \n"
                                     "dsb   0xF          \n"
                                     "isb   0xF          \n"
                                     "msr   control, r3  \n"
                                     "isb   0xF          \n"
                                     "msr   msp, %1      \n"
                                     "isb   0xF          \n"
                                     "bx    %2           \n"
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
                                             uart_printf("  boot=day05-v1 clk=%u VTOR=0x%x CPUID=0x%x\r\n",
                                                         freq, SCB_VTOR, SCB_CPUID);
                                             break;
                                         case 'F': case 'f':
                                             flash_dump_info();
                                             uart_printf("  APP[0..1]=0x%x 0x%x  min_cnt=%u  Bank2[0]=0x%x\r\n",
                                                         REG32(APP_PAYLOAD), REG32(APP_PAYLOAD + 4UL),
                                                         read_min_counter(), REG32(0x08100000UL));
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

                                 uart_printf("\r\n[BOOT] day05-v1 clk=%u VTOR=0x%x shared=0x%x\r\n",
                                             freq, SCB_VTOR, (uint32_t)(uintptr_t)&s_boot_magic);

                                 if (s_boot_magic == RECOVERY_MAGIC) {
                                     s_boot_magic = 0;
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
                                     if (verify_app_image(&app_sp, &app_pc)) {
                                         uart_printf("[BOOT] Jumping -> VTOR=0x%x SP=0x%x PC=0x%x\r\n",
                                                     APP_PAYLOAD, app_sp, app_pc);
                                         deinit_before_jump();
                                         arch_jump(APP_PAYLOAD, app_sp, app_pc);
                                     }
                                     recovery_mode(freq, "verify-failed");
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

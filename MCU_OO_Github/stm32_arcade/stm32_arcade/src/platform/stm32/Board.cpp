/**
 * Initialisation de la carte STM32H747I-DISCO (coeur Cortex-M7 seul).
 *   horloges  : HSE 25 MHz -> PLL1 -> SYSCLK 400 MHz, HCLK/AXI 200 MHz  (réglage des exemples ST de la carte,
 *               indispensable : le BSP SDRAM suppose HCLK = 200 MHz => SDCLK = 100 MHz)
 *   MPU       : SDRAM (framebuffers) en mémoire "Normal, non cacheable" => pas de maintenance de cache
 *               entre CPU (texte) et DMA2D/LTDC, écritures CPU fusionnées, accès non alignés autorisés
 *   caches    : I-cache + D-cache activés (le code vient de la flash AXI, les sprites aussi)
 *   LEDs      : LD1..LD4 sur PI12..PI15, actives à l'état bas
 * Le coeur Cortex-M4 n'est pas utilisé.
 */
#include "platform/Platform.hpp"

#include "gfx/Gfx.hpp"
#include "stm32h7xx_hal.h"

namespace platform {
namespace {

constexpr uint16_t kLedPins[4] = {GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15};

void configureMpu() {
  HAL_MPU_Disable();
  MPU_Region_InitTypeDef r = {};
  r.Enable = MPU_REGION_ENABLE;
  r.Number = MPU_REGION_NUMBER0;
  r.BaseAddress = 0xD0000000u;                 // SDRAM externe (FMC banc 2)
  r.Size = MPU_REGION_SIZE_4MB;                // 2 framebuffers RGB565 800x480 = 1,5 Mo
  r.SubRegionDisable = 0x00;
  r.TypeExtField = MPU_TEX_LEVEL1;             // TEX=001, C=0, B=0 : Normal, non cacheable
  r.AccessPermission = MPU_REGION_FULL_ACCESS;
  r.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  r.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  r.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  r.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
  HAL_MPU_ConfigRegion(&r);
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

void systemClockConfig() {
  // La carte est alimentée par le SMPS interne (comme dans tous les exemples ST de la H747I-DISCO)
  HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  RCC_OscInitTypeDef osc = {};
  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  osc.HSEState = RCC_HSE_ON;
  osc.HSIState = RCC_HSI_OFF;
  osc.CSIState = RCC_CSI_OFF;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLM = 5;          // 25 MHz / 5  =   5 MHz
  osc.PLL.PLLN = 160;        //  5 MHz x 160 = 800 MHz (VCO)
  osc.PLL.PLLFRACN = 0;
  osc.PLL.PLLP = 2;          // 800 / 2 = 400 MHz (SYSCLK)
  osc.PLL.PLLQ = 4;
  osc.PLL.PLLR = 2;
  osc.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  osc.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) fatal(1);

  RCC_ClkInitTypeDef clk = {};
  clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_PCLK1 |
                  RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.SYSCLKDivider = RCC_SYSCLK_DIV1;
  clk.AHBCLKDivider = RCC_HCLK_DIV2;     // HCLK / AXI = 200 MHz
  clk.APB3CLKDivider = RCC_APB3_DIV2;
  clk.APB1CLKDivider = RCC_APB1_DIV2;
  clk.APB2CLKDivider = RCC_APB2_DIV2;
  clk.APB4CLKDivider = RCC_APB4_DIV2;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) fatal(2);
}

void initLeds() {
  __HAL_RCC_GPIOI_CLK_ENABLE();
  GPIO_InitTypeDef g = {};
  g.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOI, &g);
  GPIOI->BSRR = g.Pin;                  // niveau haut = LED éteinte
}

void enableCycleCounter() {
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->LAR = 0xC5ACCE55u;               // déverrouillage requis sur Cortex-M7
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

}  // namespace

void init() {
  configureMpu();
  SCB_EnableICache();
  SCB_EnableDCache();
  HAL_Init();                           // SysTick 1 ms, groupes de priorités NVIC
  initLeds();                           // d'abord : fatal() en a besoin
  systemClockConfig();
  enableCycleCounter();
  input::init();
  if (!gfx::init()) fatal(3);
}

uint32_t millis() { return HAL_GetTick(); }
uint32_t cycles() { return DWT->CYCCNT; }
uint32_t cyclesPerMicro() { return SystemCoreClock / 1000000u; }
uint32_t entropy() { return DWT->CYCCNT ^ (HAL_GetTick() * 2654435761u); }
void sleepUntilInterrupt() { __WFI(); }

void led(Led l, bool on) {
  const uint16_t pin = kLedPins[static_cast<uint8_t>(l)];
  GPIOI->BSRR = on ? (static_cast<uint32_t>(pin) << 16) : pin;   // actives à 0 : reset = allumée
}

void fatal(uint8_t blinkCount) {
  __disable_irq();
  initLeds();
  for (;;) {
    for (uint8_t i = 0; i < blinkCount; ++i) {
      GPIOI->BSRR = static_cast<uint32_t>(GPIO_PIN_14) << 16;
      for (volatile uint32_t d = 0; d < 6000000u; ++d) {}
      GPIOI->BSRR = GPIO_PIN_14;
      for (volatile uint32_t d = 0; d < 6000000u; ++d) {}
    }
    for (volatile uint32_t d = 0; d < 30000000u; ++d) {}
  }
}

}  // namespace platform

/** Vecteurs d'interruption utilisés (les autres restent sur le Default_Handler du startup). */
#include "../../bsp/STM32H747I-DISCO/stm32h747i_discovery_lcd.h"
#include "platform/Platform.hpp"
#include "stm32h7xx_hal.h"

extern "C" {

void SysTick_Handler(void) { HAL_IncTick(); }

// --- Affichage ---
void LTDC_IRQHandler(void) { HAL_LTDC_IRQHandler(&hlcd_ltdc); }       // -> HAL_LTDC_ReloadEventCallback (VSYNC)
void DSI_IRQHandler(void) { HAL_DSI_IRQHandler(&hlcd_dsi); }
void DMA2D_IRQHandler(void) { HAL_DMA2D_IRQHandler(&hlcd_dma2d); }     // le DMA2D est scruté : jamais déclenchée

// --- Joystick / bouton ---
void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2); }
void EXTI3_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }
void EXTI4_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }
void EXTI9_5_IRQHandler(void) {
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
}
void EXTI15_10_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13); }

// --- Fautes : la LED rouge clignote (nombre de clignotements = type de faute) ---
void HardFault_Handler(void) { platform::fatal(4); }
void MemManage_Handler(void) { platform::fatal(5); }
void BusFault_Handler(void) { platform::fatal(6); }
void UsageFault_Handler(void) { platform::fatal(7); }

}  // extern "C"

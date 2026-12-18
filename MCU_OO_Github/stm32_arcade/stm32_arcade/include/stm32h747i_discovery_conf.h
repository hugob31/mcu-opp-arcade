/**
 * Configuration du BSP STM32H747I-DISCO (adaptée du template ST).
 * Seuls le LCD (DSI/LTDC/DMA2D) et la SDRAM sont utilisés : le reste du BSP
 * (audio, caméra, SD, QSPI, tactile) n'est volontairement pas compilé.
 */
#ifndef STM32H747I_DISCO_CONF_H
#define STM32H747I_DISCO_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h7xx_hal.h"

#define USE_COM_LOG                         0U
#define USE_BSP_COM_FEATURE                 0U

/* Deux révisions de dalle existent sur cette carte : le BSP sonde NT35510 puis OTM8009A. */
#define USE_LCD_CTRL_NT35510                1U
#define USE_LCD_CTRL_OTM8009A               1U
#define USE_LCD_CTRL_ADV7533                0U   /* sortie HDMI non utilisée */

/* Adresses des framebuffers en SDRAM externe (FMC, banc 2). */
#define LCD_LAYER_0_ADDRESS                 0xD0000000U
#define LCD_LAYER_1_ADDRESS                 0xD0200000U

#define USE_DMA2D_TO_FILL_RGB_RECT          0U
#define BSP_SDRAM_IT_PRIORITY               15U

#ifdef __cplusplus
}
#endif

#endif /* STM32H747I_DISCO_CONF_H */

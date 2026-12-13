#pragma once
#include <stdbool.h>
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
// Dedicated 240 x 240 SPI display. Set RGB565 color order and panel gaps in the BSP.
// Bus max_transfer_sz must be at least 9600 bytes. Leave both handles NULL for CPU benchmark.
esp_err_t eh_board_init(esp_lcd_panel_handle_t *panel,esp_lcd_panel_io_handle_t *io,bool *swap);

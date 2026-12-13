#include "board.h"
#include <stddef.h>
esp_err_t eh_board_init(esp_lcd_panel_handle_t *panel,esp_lcd_panel_io_handle_t *io,bool *swap){
    // Insert your board vendor's display initialization here and enable its backlight.
    // Do not start LVGL or another writer on this IO. Finish any startup transfers first.
    *panel=NULL; *io=NULL;
    *swap=true;  // typical MSB-first SPI panel, little-endian CPU
    return ESP_OK;
}

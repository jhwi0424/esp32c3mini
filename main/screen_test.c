// SPDX-FileCopyrightText: 2026 jhwi0424
// SPDX-License-Identifier: Apache-2.0

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum {
    LCD_SCLK = GPIO_NUM_4,
    LCD_CS = GPIO_NUM_5,
    LCD_MOSI = GPIO_NUM_6,
    LCD_DC = GPIO_NUM_7,
    LCD_BACKLIGHT = GPIO_NUM_10,
    LCD_WIDTH = 240,
    LCD_HEIGHT = 240,
    LCD_ROWS_PER_TRANSFER = 8,
};

static const char *TAG = "screen_test";
static spi_device_handle_t lcd_spi;
static DMA_ATTR uint8_t pixel_buffer[LCD_WIDTH * LCD_ROWS_PER_TRANSFER * 2];

// GC9A01 vendor register settings from Espressif's esp_lcd_gc9a01 driver.
// SPDX-FileCopyrightText: 2021-2026 Espressif Systems (Shanghai) CO LTD
// SPDX-License-Identifier: Apache-2.0
static const struct {
    uint8_t command;
    uint8_t count;
    uint8_t data[12];
} gc9a01_registers[] = {
    {0xFE, 0, {0}},
    {0xEF, 0, {0}},
    {0xEB, 1, {0x14}},
    {0x84, 1, {0x60}},
    {0x85, 1, {0xFF}},
    {0x86, 1, {0xFF}},
    {0x87, 1, {0xFF}},
    {0x8E, 1, {0xFF}},
    {0x8F, 1, {0xFF}},
    {0x88, 1, {0x0A}},
    {0x89, 1, {0x23}},
    {0x8A, 1, {0x00}},
    {0x8B, 1, {0x80}},
    {0x8C, 1, {0x01}},
    {0x8D, 1, {0x03}},
    {0x90, 4, {0x08, 0x08, 0x08, 0x08}},
    {0xFF, 3, {0x60, 0x01, 0x04}},
    {0xC3, 1, {0x13}},
    {0xC4, 1, {0x13}},
    {0xC9, 1, {0x30}},
    {0xBE, 1, {0x11}},
    {0xE1, 2, {0x10, 0x0E}},
    {0xDF, 3, {0x21, 0x0C, 0x02}},
    {0xF0, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
    {0xF1, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
    {0xF2, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
    {0xF3, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
    {0xED, 2, {0x1B, 0x0B}},
    {0xAE, 1, {0x77}},
    {0xCD, 1, {0x63}},
    {0x70, 9, {0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03}},
    {0xE8, 1, {0x34}},
    {0x60, 8, {0x38, 0x0B, 0x6D, 0x6D, 0x39, 0xF0, 0x6D, 0x6D}},
    {0x61, 8, {0x38, 0xF4, 0x6D, 0x6D, 0x38, 0xF7, 0x6D, 0x6D}},
    {0x62, 12, {0x38, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x38, 0x0F, 0x71, 0xEF, 0x70, 0x70}},
    {0x63, 12, {0x38, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x38, 0x13, 0x71, 0xF3, 0x70, 0x70}},
    {0x64, 7, {0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07}},
    {0x66, 10, {0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00}},
    {0x67, 10, {0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98}},
    {0x74, 7, {0x10, 0x45, 0x80, 0x00, 0x00, 0x4E, 0x00}},
    {0x98, 2, {0x3E, 0x07}},
    {0x99, 2, {0x3E, 0x07}},
};

static void lcd_transfer(const uint8_t *bytes, size_t count)
{
    spi_transaction_t transfer = {
        .length = count * 8,
    };
    if (count <= sizeof(transfer.tx_data)) {
        transfer.flags = SPI_TRANS_USE_TXDATA;
        memcpy(transfer.tx_data, bytes, count);
    } else {
        transfer.tx_buffer = bytes;
    }
    ESP_ERROR_CHECK(spi_device_polling_transmit(lcd_spi, &transfer));
}

static void lcd_command(uint8_t command, const uint8_t *data, size_t count)
{
    ESP_ERROR_CHECK(gpio_set_level(LCD_DC, 0));
    ESP_ERROR_CHECK(gpio_set_level(LCD_CS, 0));
    lcd_transfer(&command, 1);
    if (count != 0) {
        ESP_ERROR_CHECK(gpio_set_level(LCD_DC, 1));
        lcd_transfer(data, count);
    }
    ESP_ERROR_CHECK(gpio_set_level(LCD_CS, 1));
}

static void lcd_init(void)
{
    const gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << LCD_CS) | (1ULL << LCD_DC) | (1ULL << LCD_BACKLIGHT),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&outputs));
    ESP_ERROR_CHECK(gpio_set_level(LCD_CS, 1));
    ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT, 0));

    const spi_bus_config_t bus = {
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = LCD_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = sizeof(pixel_buffer),
    };
    const spi_device_interface_config_t device = {
        .mode = 0,
        .clock_speed_hz = 10 * 1000 * 1000,
        .spics_io_num = -1,
        .queue_size = 1,
        .flags = SPI_DEVICE_HALFDUPLEX,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &device, &lcd_spi));

    // FPC2 reset is wired to EN. Use the controller's software reset here.
    vTaskDelay(pdMS_TO_TICKS(150));
    lcd_command(0x01, NULL, 0); // SWRESET
    vTaskDelay(pdMS_TO_TICKS(150));
    lcd_command(0x11, NULL, 0); // SLPOUT
    vTaskDelay(pdMS_TO_TICKS(120));
    lcd_command(0x36, (const uint8_t[]){0x00}, 1); // MADCTL, RGB order
    lcd_command(0x3A, (const uint8_t[]){0x55}, 1); // COLMOD, RGB565
    for (size_t i = 0; i < sizeof(gc9a01_registers) / sizeof(gc9a01_registers[0]); ++i) {
        lcd_command(gc9a01_registers[i].command, gc9a01_registers[i].data,
                    gc9a01_registers[i].count);
    }
    lcd_command(0x21, NULL, 0); // INVON
    lcd_command(0x13, NULL, 0); // NORON
}

static void lcd_draw_bars(const uint16_t *colors, size_t color_count)
{
    for (size_t row = 0; row < LCD_ROWS_PER_TRANSFER; ++row) {
        for (size_t column = 0; column < LCD_WIDTH; ++column) {
            const uint16_t color = colors[column * color_count / LCD_WIDTH];
            const size_t byte_offset = (row * LCD_WIDTH + column) * 2;
            pixel_buffer[byte_offset] = color >> 8;
            pixel_buffer[byte_offset + 1] = color & 0xFF;
        }
    }

    const uint8_t columns[] = {0, 0, (LCD_WIDTH - 1) >> 8, (LCD_WIDTH - 1) & 0xFF};
    const uint8_t rows[] = {0, 0, (LCD_HEIGHT - 1) >> 8, (LCD_HEIGHT - 1) & 0xFF};
    lcd_command(0x2A, columns, sizeof(columns)); // CASET
    lcd_command(0x2B, rows, sizeof(rows)); // RASET

    const uint8_t write_memory = 0x2C;
    ESP_ERROR_CHECK(gpio_set_level(LCD_DC, 0));
    ESP_ERROR_CHECK(gpio_set_level(LCD_CS, 0));
    lcd_transfer(&write_memory, 1);
    ESP_ERROR_CHECK(gpio_set_level(LCD_DC, 1));
    for (size_t row = 0; row < LCD_HEIGHT; row += LCD_ROWS_PER_TRANSFER) {
        lcd_transfer(pixel_buffer, sizeof(pixel_buffer));
    }
    ESP_ERROR_CHECK(gpio_set_level(LCD_CS, 1));
}

void app_main(void)
{
    static const uint16_t bars[] = {0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x0000};

    lcd_init();
    lcd_draw_bars(bars, sizeof(bars) / sizeof(bars[0]));
    lcd_command(0x29, NULL, 0); // DISPON
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT, 1));
    ESP_LOGI(TAG, "GC9A01 240x240 color bars displayed once, GPIO10 backlight on");
}

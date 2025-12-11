// Inspiration taken from Lab 6 - I2C Sensors

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "nrf_twi_mngr.h"
#include "microbit_v2.h"

#define SX1509_SCL_PIN EDGE_P19
#define SX1509_SDA_PIN EDGE_P20

// SX1509 Addresses
static const uint8_t SX1509_I2C_ADDRESS = 0x3E;

// Initialize and configure SX1509 device
// Performs software reset, enables pull-ups, and configures all pins as inputs
void sx1509_init(const nrf_twi_mngr_t* i2c);

// Read all 16 GPIO inputs
// On success: *gpio_state_out bit N = current logic bit of IO number N
bool sx1509_read_gpio(uint16_t* gpio_state_out);

void sx1509_write_register16(uint8_t reg_address, uint16_t value);

uint16_t sx1509_read_register16(uint8_t reg_address);
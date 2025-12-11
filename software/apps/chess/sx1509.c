// Inspiration taken from Lab 6 - I2C Sensors

#include "sx1509.h"
#include "nrf_delay.h"
#include <stdio.h>

// Pointer to I2C manager instance
static const nrf_twi_mngr_t* i2c_manager = NULL;

// Read 1 byte from a device register
static uint8_t i2c_reg_read(uint8_t i2c_address, uint8_t register_address) {
    uint8_t receive_buffer = 0;

    nrf_twi_mngr_transfer_t const read_transfers[] = {
        NRF_TWI_MNGR_WRITE(i2c_address, &register_address, 1, NRF_TWI_MNGR_NO_STOP),
        NRF_TWI_MNGR_READ (i2c_address, &receive_buffer, 1, 0)
    };

    ret_code_t result = nrf_twi_mngr_perform(i2c_manager, NULL, read_transfers, 2, NULL);

    if (result != NRF_SUCCESS) {
        printf("SX1509 reg_read error: %lx\n", result);
    }

    return receive_buffer;
}

// Write 1 byte to a device register
static void i2c_reg_write(uint8_t i2c_address, uint8_t register_address, uint8_t data) {

    uint8_t transmit_buffer[2] = { register_address, data };

    nrf_twi_mngr_transfer_t const write_transfer[] = {
        NRF_TWI_MNGR_WRITE(i2c_address, transmit_buffer, sizeof(transmit_buffer), 0)
    };

    ret_code_t result = nrf_twi_mngr_perform(i2c_manager, NULL, write_transfer, 1, NULL);

    if (result != NRF_SUCCESS) {
        printf("SX1509 reg_write error: %lx\n", result);
    }
}


// SX1509 Register Addresses (SparkFun datasheet section: Register Address Map)
static const uint8_t REG_INPUT_DISABLE_A = 0x00;
static const uint8_t REG_INPUT_DISABLE_B = 0x01;

static const uint8_t REG_PULLUP_A = 0x07;
static const uint8_t REG_PULLUP_B = 0x06;

static const uint8_t REG_DIR_A = 0x0F;
static const uint8_t REG_DIR_B = 0x0E;

static const uint8_t REG_DATA_A = 0x11;  // IO7..0
static const uint8_t REG_DATA_B = 0x10;  // IO15..8

static const uint8_t REG_RESET = 0x7D;


// SX1509 Setup
// Two-byte software reset sequence (0x12, 0x34)
static void sx1509_software_reset(void) {
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_RESET, 0x12);
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_RESET, 0x34);
    nrf_delay_ms(2);
}

void sx1509_init(const nrf_twi_mngr_t* i2c) {

    i2c_manager = i2c;

    // Software reset
    sx1509_software_reset();

    // Configure as inputs
    // 1 = input, 0 = output
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_DIR_A, 0xFF); // IO0-7 inputs
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_DIR_B, 0xFF); // IO8-15 inputs

    // Input buffer enable
    // 0 = input buffer enabled, 1 = disabled
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_INPUT_DISABLE_A, 0x00);
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_INPUT_DISABLE_B, 0x00);

    // Enable pull-ups
    // updated for Octopawn: enable pull-ups on all 16 pins
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_PULLUP_A, 0xFF); // IO0-7
    i2c_reg_write(SX1509_I2C_ADDRESS, REG_PULLUP_B, 0xFF); // IO8-15
}


// Reading SX1509 GPIO
bool sx1509_read_gpio(uint16_t* gpio_state_out) {
    if (gpio_state_out == NULL) {
        return false;
    }

    // Read B then A in one call
    uint8_t reg = REG_DATA_B;
    uint8_t buffer[2] = {0};

    nrf_twi_mngr_transfer_t const read_transfers[] = {
        NRF_TWI_MNGR_WRITE(SX1509_I2C_ADDRESS, (uint8_t*)&reg, 1, NRF_TWI_MNGR_NO_STOP),
        NRF_TWI_MNGR_READ(SX1509_I2C_ADDRESS, buffer, 2, 0)
    };

    ret_code_t result = nrf_twi_mngr_perform(i2c_manager, NULL, read_transfers, 2, NULL);

    if (result != NRF_SUCCESS) {
        printf("SX1509 read_gpio error: %lx\n", result);
        return false;
    }

    uint8_t bank_b = buffer[0];  // IO15-IO8
    uint8_t bank_a = buffer[1];  // IO7-IO0

    *gpio_state_out = ((uint16_t)bank_b << 8) | (uint16_t)bank_a;
    return true;
}
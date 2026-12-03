#include "I2C_Driver.h"

static const char *I2C_TAG = "I2C";
i2c_master_bus_handle_t i2c_bus_handle = NULL;

/**
 * @brief i2c master initialization
 */
static esp_err_t i2c_master_init(void)
{
    const i2c_master_bus_config_t conf = {
        .i2c_port = I2C_MASTER_NUM,
        .sda_io_num = I2C_Touch_SDA_IO,
        .scl_io_num = I2C_Touch_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    return i2c_new_master_bus(&conf, &i2c_bus_handle);
}

void I2C_Init(void)
{
    /********************* I2C *********************/
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(I2C_TAG, "I2C initialized successfully");  
}

// Reg addr is 8 bit
esp_err_t I2C_Write(uint8_t Driver_addr, uint8_t Reg_addr, const uint8_t *Reg_data, uint32_t Length)
{
    if (i2c_bus_handle == NULL || (Length > 0 && Reg_data == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = Driver_addr,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    i2c_master_dev_handle_t device;
    esp_err_t err = i2c_master_bus_add_device(i2c_bus_handle, &dev_config, &device);
    if (err != ESP_OK) {
        return err;
    }

    uint8_t *buf = malloc((size_t)Length + 1);
    if (buf == NULL) {
        esp_err_t cleanup_err = i2c_master_bus_rm_device(device);
        if (cleanup_err != ESP_OK) {
            ESP_LOGE(I2C_TAG, "Failed to remove I2C device after allocation failure: %s",
                     esp_err_to_name(cleanup_err));
        }
        return ESP_ERR_NO_MEM;
    }

    buf[0] = Reg_addr;
    if (Length > 0) {
        memcpy(&buf[1], Reg_data, Length);
    }
    err = i2c_master_transmit(device, buf, (size_t)Length + 1, I2C_MASTER_TIMEOUT_MS);
    free(buf);

    esp_err_t cleanup_err = i2c_master_bus_rm_device(device);
    if (cleanup_err != ESP_OK) {
        ESP_LOGE(I2C_TAG, "Failed to remove I2C device: %s", esp_err_to_name(cleanup_err));
    }
    return err == ESP_OK ? cleanup_err : err;
}

esp_err_t I2C_Read(uint8_t Driver_addr, uint8_t Reg_addr, uint8_t *Reg_data, uint32_t Length)
{
    if (i2c_bus_handle == NULL || (Length > 0 && Reg_data == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = Driver_addr,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    i2c_master_dev_handle_t device;
    esp_err_t err = i2c_master_bus_add_device(i2c_bus_handle, &dev_config, &device);
    if (err != ESP_OK) {
        return err;
    }

    err = i2c_master_transmit_receive(device, &Reg_addr, 1, Reg_data, Length, I2C_MASTER_TIMEOUT_MS);
    esp_err_t cleanup_err = i2c_master_bus_rm_device(device);
    if (cleanup_err != ESP_OK) {
        ESP_LOGE(I2C_TAG, "Failed to remove I2C device: %s", esp_err_to_name(cleanup_err));
    }
    return err == ESP_OK ? cleanup_err : err;
}

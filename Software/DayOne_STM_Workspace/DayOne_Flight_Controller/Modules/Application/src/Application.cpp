#include "Application/inc/Application.hpp"
#include "main.h"
#include "Communication/inc/Bus_Structures.hpp"

State_Estimator state_estimator;
ESP_Handler esp_handler;

extern "C" void App_Init(
		SPI_HandleTypeDef *hspi1,
		SPI_HandleTypeDef *hspi2,
		I2C_HandleTypeDef *i2c1)
{
	SPI_BUS_STRUCTURE imu_spi = {
			.hspi = hspi1,
			.cs_pin = IMU_CS_Pin,
			.cs_port = IMU_CS_GPIO_Port
	};

	SPI_BUS_STRUCTURE magnetometer_spi = {
			.hspi = hspi2,
			.cs_pin = MAGNETOMETER_CS_Pin,
			.cs_port = MAGNETOMETER_CS_GPIO_Port
	};

	state_estimator.Initialize();
	state_estimator.Initialize_Sensors(imu_spi, magnetometer_spi);

	esp_handler.Setup(i2c1, ESP_REQUEST_GPIO_Port, ESP_REQUEST_Pin);
	esp_handler.Initialize();
}

extern "C" void App_Process(void)
{
	// Your application logic
}

#pragma region SPI

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if (state_estimator.SPI_DMA_TxCompleteCallback(hspi)) {return;}
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if (state_estimator.SPI_DMA_TxRxCompleteCallback(hspi)) {return;}
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
	if (state_estimator.SPI_DMA_ErrorCallback(hspi)) {return;}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (state_estimator.GPIO_EXTI_Callback(GPIO_Pin)) {return;}
}

#pragma endregion

#pragma region I2C
void HAL_I2C_AddrCallback(
		I2C_HandleTypeDef *hi2c,
		uint8_t TransferDirection,
		uint16_t AddrMatchCode)
{
	if (hi2c->Instance == I2C1)
	{
		esp_handler.I2C_Listen_Callback(TransferDirection);
	}
}

void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
	if (hi2c->Instance == I2C1)
	{
		esp_handler.I2C_Slave_RX_Callback();
	}
}

void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
	if (hi2c->Instance == I2C1)
	{
		esp_handler.I2C_Slave_TX_Callback();
	}
}

void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *hi2c)
{
	HAL_I2C_EnableListen_IT(hi2c);
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
	uint32_t error = HAL_I2C_GetError(hi2c);
}

#pragma endregion

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

}

void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        switch (htim->Channel)
        {
            case HAL_TIM_ACTIVE_CHANNEL_1:
                // Channel 1 compare event
                break;

            case HAL_TIM_ACTIVE_CHANNEL_2:
                // Channel 2 compare event
                break;

            case HAL_TIM_ACTIVE_CHANNEL_3:
                // Channel 3 compare event
                break;

            case HAL_TIM_ACTIVE_CHANNEL_4:
                // Channel 4 compare event
                break;
        }
    }
}


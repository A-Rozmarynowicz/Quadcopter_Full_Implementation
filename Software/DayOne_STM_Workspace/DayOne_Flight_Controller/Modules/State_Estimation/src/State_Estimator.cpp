#include "State_Estimation/inc/State_Estimator.hpp"
#include "Configuration/inc/Sensor_Config.hpp"
#include "main.h"

#pragma region Setup

bool State_Estimator::Initialize()
{
	KF_linear_x.Initialize();
	KF_linear_y.Initialize();
	KF_linear_z.Initialize();

	KF_angular_x.Initialize();
	KF_angular_y.Initialize();
	KF_angular_z.Initialize();

	return true;
}

bool State_Estimator::Initialize_Sensors(
		SPI_BUS_STRUCTURE &imu_spi,
		SPI_BUS_STRUCTURE &magnetometer_spi)
{
	bool imu_ok = _setup_imu(imu_spi, IMU_UPDATE_RATE, IMU_ACC_SCALE, IMU_GYRO_SCALE);
	bool mag_ok = _setup_magnetometer(magnetometer_spi, MAGNETOMETER_UPDATE_RATE);

	if (imu_ok && mag_ok)
	{
		return true;
	}
	return false;
}


#pragma endregion


#pragma region Sensor Setup

bool State_Estimator::_setup_imu(
		SPI_BUS_STRUCTURE &imu_spi,
		IMU_UPDATE_RATES_ENUM imu_update_rate,
		IMU_ACC_SCALES_ENUM imu_acc_scale,
		IMU_GYRO_SCALES_ENUM imu_gyro_scale)
{
	imu.Setup(imu_spi);
	SENSOR_STATUS code = imu.Initialize(imu_update_rate, imu_acc_scale, imu_gyro_scale);
	imu.Prepare_For_Measurements();

	if (code == SENSOR_STATUS::INIT_OK)
	{
		return true;
	}
	return false;
}

bool State_Estimator::_setup_magnetometer(
		SPI_BUS_STRUCTURE &magnetometer_spi,
		MAGNETOMETER_UPDATE_RATES_ENUM magnetometer_update_rate)
{
	magnetometer.Setup(magnetometer_spi);
	HAL_StatusTypeDef code1 = magnetometer.Reset_Chip();
	HAL_Delay(15);
	SENSOR_STATUS code2 = magnetometer.Initialize(magnetometer_update_rate);

	if (code1 != HAL_OK || code2 != SENSOR_STATUS::INIT_OK)
	{
		return false;
	}
	return true;
}

#pragma endregion


#pragma region Callbacks

bool State_Estimator::SPI_DMA_TxCompleteCallback(SPI_HandleTypeDef *hspi)
{
	if (hspi->Instance == SPI1)
	{
		imu.DMA_TxCompleteCallback();
		return true;
	}
	if (hspi->Instance == SPI2)
	{
		magnetometer.DMA_TxCompleteCallback();
		return true;
	}
	return false;
}

bool State_Estimator::SPI_DMA_TxRxCompleteCallback(SPI_HandleTypeDef *hspi)
{
	if (hspi->Instance == SPI1)
	{
		imu.DMA_TxRxCompleteCallback();
		return true;
	}
	if (hspi->Instance == SPI2)
	{
		magnetometer.DMA_TxRxCompleteCallback();
		return true;
	}
	return false;
}

bool State_Estimator::SPI_DMA_ErrorCallback(SPI_HandleTypeDef *hspi)
{
	if (hspi->Instance == SPI1)
	{
		imu.DMA_ErrorCallback();
		return true;
	}
	if (hspi->Instance == SPI2)
	{
		magnetometer.DMA_ErrorCallback();
		return true;
	}
	return false;
}

bool State_Estimator::GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == MAGNETOMETER_INTERRUPT_Pin)
	{
		magnetometer.Data_Ready_EXTI_Handler();
		return true;
	}
	return false;
}

void State_Estimator::Sensor_Timer_Callback_Half_Cycle()
{
	if (imu_measurement_ready && magnetometer_measurement_ready)
	{
		if (current_imu_ticks < current_magnetometer_ticks) // najpierw był imu
		{
			uint32_t dt_ticks = current_imu_ticks - last_imu_ticks;
			float dt = dt_ticks * 0.001f;
			_fuse_imu();
			dt_ticks = HAL_
		}
	}


	if (imu_measurement_ready)
	{
		_fuse_imu();
		imu_measurement_ready = false;
	}
	else
	{
		int check = 2+5;
	}
	if (magnetometer_measurement_ready)
	{
		_fuse_magnetometer();
		magnetometer_measurement_ready = false;
	}
	else
	{
	}
}

void State_Estimator::Sensor_Timer_Callback_Full_Cycle()
{
	magnetometer.Task_Perform_Transaction();
	if (magnetometer.Is_Data_Ready())
	{
		magnetometer_measurement_ready = magnetometer.Get_Measurement(last_imu_measurement);
		if (magnetometer_measurement_ready)
		{
			current_magnetometer_ticks = HAL_GetTick();
		}
	}

	if (imu_task_counter == 0)
	{
		imu_task_counter = 1;
		imu.Task_Perform_Transaction();
		HAL_GPIO_WritePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin, GPIO_PIN_SET);
	}
	else
	{
		imu_measurement_ready = imu.Get_Measurement(last_imu_measurement);
		if (imu_measurement_ready)
		{
			current_imu_ticks = HAL_GetTick();
		}
		HAL_GPIO_WritePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin, GPIO_PIN_RESET);
		imu_task_counter = 0;
		imu.Measurement_Cycle_Finished();
	}
}

#pragma endregion

void State_Estimator::_fuse_imu(float variance, float (&dt_array)[DT_POWER_ARRAY_LENGTH])
{
	KF_linear_x.Measurement_Received(
			last_imu_measurement.acc_x,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

	KF_linear_y.Measurement_Received(
			last_imu_measurement.acc_y,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

	KF_linear_z.Measurement_Received(
			last_imu_measurement.acc_z,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

	KF_angular_x.Measurement_Received(
			last_imu_measurement.gyro_x,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

	KF_angular_y.Measurement_Received(
			last_imu_measurement.gyro_y,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

	KF_angular_z.Measurement_Received(
			last_imu_measurement.gyro_z,
			MEASUREMENT_ORDER::D_2TH,
			variance,
			dt_array);

}

void State_Estimator::_fuse_magnetometer(float variance, float (&dt_array)[DT_POWER_ARRAY_LENGTH])
{
	KF_angular_x.Measurement_Received(
			last_magnetometer_measurement.mag_x,
			MEASUREMENT_ORDER::D_0TH,
			variance,
			dt_array);

	KF_angular_y.Measurement_Received(
			last_magnetometer_measurement.mag_y,
			MEASUREMENT_ORDER::D_0TH,
			variance,
			dt_array);

	KF_angular_z.Measurement_Received(
			last_magnetometer_measurement.mag_z,
			MEASUREMENT_ORDER::D_0TH,
			variance,
			dt_array);
}

#pragma region Settings

void State_Estimator::Set_Enable(bool en)
{

}

#pragma endregion

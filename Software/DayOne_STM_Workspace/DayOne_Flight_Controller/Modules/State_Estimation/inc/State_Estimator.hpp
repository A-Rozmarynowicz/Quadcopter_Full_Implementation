#ifndef STATE_ESTIMATION_INC_STATE_ESTIMATOR_HPP_
#define STATE_ESTIMATION_INC_STATE_ESTIMATOR_HPP_

#include "Sensors/inc/IMU.hpp"
#include "Sensors/inc/Magnetometer.hpp"
#include "State_Estimation/inc/Kalman_Filter.hpp"
#include "Communication/inc/Bus_Structures.hpp"
#include "State_Estimation/inc/Measurement_Utils.hpp"
#include "Utilities/inc/Vectors.hpp"

class State_Estimator
{
private:
	bool enabled;

	uint8_t imu_task_counter = 0;
	const uint8_t IMU_TARGET_TASK_COUNTER = 2;

	Kalman_Filter KF_linear_x, KF_linear_y, KF_linear_z,
		KF_angular_x, KF_angular_y, KF_angular_z;

	IMU imu;
	Magnetometer magnetometer;

	uint32_t last_magnetometer_ticks = 0;
	uint32_t last_imu_ticks = 0;
	uint32_t current_magnetometer_ticks = 0;
	uint32_t current_imu_ticks = 0;

	uint32_t last_angular_ticks = 0;
	uint32_t last_linear_ticks = 0;
	uint32_t current_angular_ticks = 0;
	uint32_t current_linear_ticks = 0;

	IMU_Measurement last_imu_measurement;
	Vector3D last_magnetometer_measurement;
	bool imu_measurement_ready = false;
	bool magnetometer_measurement_ready = false;

	bool _setup_imu(
			SPI_BUS_STRUCTURE &imu_spi,
			IMU_UPDATE_RATES_ENUM imu_update_rate,
			IMU_ACC_SCALES_ENUM imu_acc_scale,
			IMU_GYRO_SCALES_ENUM imu_gyro_scale);

	bool _setup_magnetometer(
			SPI_BUS_STRUCTURE &magnetometer_spi,
			MAGNETOMETER_UPDATE_RATES_ENUM magnetometer_update_rate);

	void _fuse_imu(float variance, float (&dt_array)[DT_POWER_ARRAY_LENGTH]);
	void _fuse_magnetometer(float variance, float (&dt_array)[DT_POWER_ARRAY_LENGTH]);
public:
	bool Initialize();
	bool Initialize_Sensors(
			SPI_BUS_STRUCTURE &imu_spi,
			SPI_BUS_STRUCTURE &magnetometer_spi);

	bool SPI_DMA_TxCompleteCallback(SPI_HandleTypeDef *hspi);
	bool SPI_DMA_TxRxCompleteCallback(SPI_HandleTypeDef *hspi);
	bool SPI_DMA_ErrorCallback(SPI_HandleTypeDef *hspi);
	bool GPIO_EXTI_Callback(uint16_t GPIO_Pin);

	void Sensor_Timer_Callback_Half_Cycle();
	void Sensor_Timer_Callback_Full_Cycle();

	void Set_Enable(bool en);
};


#endif /* STATE_ESTIMATION_INC_STATE_ESTIMATOR_HPP_ */

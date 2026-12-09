#ifndef MAGNETOMETER_HPP
#define MAGNETOMETER_HPP

#include "stm32f4xx_hal.h"
#include "Sensor.hpp"
#include <cstdint>
#include "Configuration/inc/Sensor_Settings.hpp"
#include "Utilities/inc/Vectors.hpp"

constexpr uint8_t MAGNETOMETER_BUFFER_SIZE = 13;

struct Raw_Magnetic_Value
{
	uint32_t x, y, z;
};


enum class MAGNETOMETER_INTERNAL_STATES : uint8_t
{
	INIT,
	SET,
	RECOVER,
	ENABLE_MEASUREMENT_1,
	READ_MEASUREMENT_1,
	CLEAR_INTERRUPT_1,
	RESET,
	ENABLE_MEASUREMENT_2,
	READ_MEASUREMENT_2,
	CLEAR_INTERRUPT_2
};

class Magnetometer: public Sensor<7>
{
private:
	bool chip_output_ready = false;
	uint16_t read_chip_safety_counter = 0;

	MAGNETOMETER_UPDATE_RATES_ENUM update_rate;
	MAGNETOMETER_INTERNAL_STATES current_state =
			MAGNETOMETER_INTERNAL_STATES::INIT;

	Raw_Magnetic_Value set_raw_measurement;
	Raw_Magnetic_Value reset_raw_measurement;

	Vector3D current_measurement;
	Vector3D magnetic_offset;

	uint8_t Get_Update_Rate_Command();
	HAL_StatusTypeDef Handle_Update_Rate_Registers();
	HAL_StatusTypeDef Recover();
	HAL_StatusTypeDef Perform_Set();
	HAL_StatusTypeDef Perform_Reset();
	HAL_StatusTypeDef Enable_Measurement();
	HAL_StatusTypeDef Read_Measurement();
	HAL_StatusTypeDef Clear_Interrupt();

	HAL_StatusTypeDef Enable_Interrupt();

	bool Store_Measurement(
			uint8_t *received_data,
			uint8_t size,
			Raw_Magnetic_Value &meas);
	bool Parse_Data();
protected:
	bool Assert_ID_Register() override;
public:
	SENSOR_STATUS Initialize(MAGNETOMETER_UPDATE_RATES_ENUM p_update_rate);

	void Prepare_For_Measurements() override;

	void DMA_TxRxCompleteCallback() override;
	void DMA_TxCompleteCallback() override;
	void DMA_ErrorCallback() override;

	HAL_StatusTypeDef Reset_Chip() override;
	void Measurement_Cycle_Finished() override;
	void Task_Perform_Transaction() override;

	void Data_Ready_EXTI_Handler();
	bool Get_Measured_Direction(Vector3D &dir);

	bool Set_Magnetic_Offset(Vector3D& offset);
};
#endif

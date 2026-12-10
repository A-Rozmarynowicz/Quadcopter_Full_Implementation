#include "Configuration.hpp"
#include "Timing.hpp"
#include "State_Machine.hpp"
#include "UWB.hpp"
#include "ESP_Communication.hpp"
#include "STM_Communication.hpp"
#include "Interface.hpp"

void Task_1ms();
void Task_5ms();
void Task_10ms();
void Task_20ms();
void Task_100ms();
void Task_400ms();
void Task_1000ms();


Timer_Handler::Timer_Config configs[] =
{
    { 1,    Task_1ms   },
    { 5,    Task_5ms   },
    { 10,   Task_10ms   },
    { 20,   Task_20ms  },
    { 100,  Task_100ms },
    { 400,  Task_400ms },
    { 1000, Task_1000ms    }
};

Timer_Handler timer_handler(
    0,
    configs,
    sizeof(configs) / sizeof(configs[0])
);

State_Machine state_machine;


void setup() {
    Serial.begin(115200);
    timer_handler.Initialize();
    Initialize_ESP_Communication();
    Initialize_I2C();
    Initialize_UWB();
    state_machine.State_Machine_Initialize();
    Serial.println("Initialization complete: drone\n");
}

void loop() {
    timer_handler.Update();
    Update_UWB();
}

void Task_1ms()
{
    state_machine.Task_1ms();
    state_machine.Handle_State_Change_Request();
}

void Task_5ms()
{
    state_machine.Task_5ms();
    Send_I2C();
}

void Task_10ms()
{
    state_machine.Task_10ms();
    _send_esp();
}

void Task_20ms()
{
    state_machine.Task_20ms();
}

void Task_100ms()
{
    state_machine.Task_100ms();
    LED_Blink_Task();
}

void Task_400ms()
{
    state_machine.Task_400ms();
}

void Task_1000ms()
{
    state_machine.Task_1000ms();
    Flush_Unused_ESP_Received_Packets();
    Flush_Unused_STM_Received_Packets();
}
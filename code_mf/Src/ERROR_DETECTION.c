#include "dm_motor.h"
#include "ERROR_DETECTION.h"
#include "cmsis_os.h"
#include "DJI_motors.h"
#include "main.h"
#include "remote_control.h"
#include "stm32h7xx_hal.h"

//
// Created by 21481 on 2026/3/14.
//
void ERROR_DETECTION()
{
    while (1)
    {
        rc_connection_status();
        yaw_6020_status();
        pitch_6020_status();


        osDelay(1);
    }


}

void rc_connection_status()
{
    if (HAL_GetTick() - rc_online_time > 500)
    {
        rc_connection_state = RC_OFF_LINE;
    }
    else
    {
        rc_connection_state = RC_ON_LINE;
    }
}


void yaw_6020_status()
{
    if (motor_can1_data[4].temperate > GM6020_TEMP_MAX)
    {
        yaw_6020_state = GM6020_DIE;
    }
    else
    {
        yaw_6020_state = GM6020_SAFE;
    }


}

void pitch_6020_status()
{
    if (motor_can2_data[6].temperate > GM6020_TEMP_MAX)
    {
        pitch_6020_state = GM6020_DIE;
    }
    else
    {
        pitch_6020_state = GM6020_SAFE;
    }


}

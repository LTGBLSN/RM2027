//
// Created by 21481 on 2026/1/29.
//

#include "AUTO_AIM_TASK.h"
#include "main.h"
#include "uart_printf.h"
#include "cmsis_os.h"
#include "remote_control.h"
#include "IMU_DATA_GET.h"
#include "DJI_motors.h"
#include "dm_motor.h"
#include "GET_RC_TASK.h"

void DEBUG_UART_TASK()
{
    while (1)
    {
        usart1_printf("%d,%d,%f \r\n",
            SHOOT_2006_ID3_GIVEN_CURRENT,rcData.rc.ch[4],SHOOT_2006_ID3_GIVEN_SPEED);



        // usart1_printf("%f,%f,%f,%f,%d \r\n",
        //     YAW_6020_ID1_GIVEN_ANGLE,
        //     yaw_imu_preprocess,
        //     YAW_6020_ID1_GIVEN_SPEED,
        //     imu_data_from_board_BMI088_mahony.yaw_radian_vel,
        //     YAW_6020_ID1_GIVEN_CURRENT);


        osDelay(1);
    }
}


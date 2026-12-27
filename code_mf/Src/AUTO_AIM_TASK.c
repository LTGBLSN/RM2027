//
// Created by 21481 on 2026/7/14.
//

#include "AUTO_AIM_TASK.h"

#include <string.h>

#include <string.h>
#include "cmsis_os.h"
#include "AUTO_AIM_TASK.h"

#include "GET_RC_TASK.h"
#include "IMU_DATA_GET.h"
#include "usart.h"


struct ReceivePacket up_2_down_auto_aim_rx_packet;//上位机发过来的
uint8_t up_2_down_auto_aim_rx_buffer[sizeof(struct ReceivePacket) * 2];//上位机接收缓冲区
struct SentPacket down_2_up_auto_aim_tx_packet;//下位机要发出去的
uint8_t down_2_up_tx_buffer[sizeof(struct SentPacket)];//下位机发送缓冲区

struct navrx navrx_packet;
uint8_t navrx_buffer[sizeof(struct navrx) *2];//上位机接收缓冲区
struct navtx navtx_packet;
uint8_t navtx_buffer[sizeof(struct navtx)];//下位机发送缓冲区

void AUTO_AIM_TASK()
{
    while (1)
    {
        if (rcData.rc.s[1] == 1)
        {
            NAV_STATE = 1;
        }
        else
        {
            NAV_STATE = 0;
        }
        sent_vision_data_update();
        sent_nav_data_update();

        osDelay(5);

    }
}


//发送
void sent_vision_data_update()
{


    down_2_up_auto_aim_tx_packet.header = 0xff;//包头
    down_2_up_auto_aim_tx_packet.mod = RED;//敌方颜色
    down_2_up_auto_aim_tx_packet.roll = imu_data_from_board_BMI088_mahony.roll_degree_angle;
    down_2_up_auto_aim_tx_packet.pitch = -imu_data_from_board_BMI088_mahony.pitch_degree_angle;
    down_2_up_auto_aim_tx_packet.yaw = imu_data_from_board_BMI088_mahony.yaw_degree_angle;
    down_2_up_auto_aim_tx_packet.editor = 0x0d;//包尾



    memcpy(down_2_up_tx_buffer, &down_2_up_auto_aim_tx_packet, sizeof(down_2_up_auto_aim_tx_packet)); //拷贝到缓冲区

    HAL_UART_Transmit_DMA(&huart7, down_2_up_tx_buffer, sizeof(down_2_up_auto_aim_tx_packet));

}

void sent_nav_data_update()
{
    navtx_packet.header = 0xDA;//包头 0xDA
    if (rcData.rc.ch[4] < -300 )
    {
        navtx_packet.robot_HP = 22;//机器人血量
    }
    else
    {
        navtx_packet.robot_HP = 100;//机器人血量

    }

    if (rcData.rc.ch[4] > 300 )
    {
        navtx_packet.match_state = NO_MATCH;//非比赛状态
    }
    else
    {
        navtx_packet.match_state = MATCH;//比赛状态
    }
    navtx_packet.editor = 0xDB;//包尾 0xDB


    memcpy(navtx_buffer, &navtx_packet, sizeof(navtx_packet)); //拷贝到缓冲区
    HAL_UART_Transmit_DMA(&huart10, navtx_buffer, sizeof(navtx_packet));

}
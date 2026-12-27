//
// Created by 21481 on 2026/7/14.
//

#ifndef DM_H723_LIB_AUTO_AIM_TASK_H
#define DM_H723_LIB_AUTO_AIM_TASK_H

#include "main.h"




//裁判系统读取相关（敌方颜色）
#define RED 0x00
#define BLUE 0x01

#define NO_MATCH 0
#define MATCH 1




// 定义状态机状态
#define RX_STATE_WAIT_HEADER 0
#define RX_STATE_RECEIVING   1
#define RX_STATE_READY       2 // 表示一包数据已成功接收并解析

// 必须和上位机协议一模一样
#pragma pack(1)
struct ReceivePacket
{
    uint8_t header;         // 包头 0xff
    uint8_t fite_advance;   // 开火建议 (0x01是，0x00不是)
    float pitch;            // 目标pitch角度 (单位:角度)
    float yaw;              // 目标yaw角度 (单位:角度)
    float distance;         // 目标距离 (单位:m)
    uint8_t reserved;       // 保留/无用字节
    uint8_t tail;           // 包尾 0x0d
} __attribute__((packed)); // 关键！防止编译器优化对齐，确保内存布局一致
#pragma pack()


#pragma pack(1)
struct SentPacket
{
    uint8_t header ;// 包头 0xff
    uint8_t mod ; // 敌方颜色0x01 BLUE   |  0x00 RED
    float roll; // // 世界坐标系下云台当前的 roll
    float pitch; // 世界坐标系下云台当前的 pitch
    float yaw; // 世界坐标系下云台当前的 yaw
    uint8_t none ;//无用
    uint8_t editor ;//包尾 0x0d
} __attribute__((packed));
#pragma pack()


#pragma pack(1)
struct navrx
{
    uint8_t header ;//1 包头 0xCA
    float vx; //4 世界坐标系下云台当前的 vx
    float vy; //4 世界坐标系下云台当前的 vy
    float yaw_speed; //4 世界坐标系下云台当前的 yaw 角速度
    uint8_t editor ;//1 包尾 0xCB
} __attribute__((packed));
#pragma pack()


#pragma pack(1)
struct navtx
{
    uint8_t header ;//1 包头 0xDA
    uint8_t match_state ;//比赛状态
    int16_t robot_HP ;//机器人血量
    uint8_t editor ;//1 包尾 0xDB
} __attribute__((packed));
#pragma pack()


extern struct ReceivePacket up_2_down_auto_aim_rx_packet;//上位机发过来的
extern uint8_t up_2_down_auto_aim_rx_buffer[sizeof(struct ReceivePacket) * 2];//上位机接收缓冲区
extern struct SentPacket down_2_up_auto_aim_tx_packet;//下位机要发出去的
extern uint8_t down_2_up_tx_buffer[sizeof(struct SentPacket)];//下位机发送缓冲区

extern struct navrx navrx_packet;
extern uint8_t navrx_buffer[sizeof(struct navrx) *2];//上位机接收缓冲区
extern struct navtx navtx_packet;
extern uint8_t navtx_buffer[sizeof(struct navtx)];//下位机发送缓冲区


void sent_vision_data_update();
void sent_nav_data_update();



#endif //DM_H723_LIB_AUTO_AIM_TASK_H

#ifndef NS3_SSAPPLICATION_SIMULATIONVARIABLES_H
#define NS3_SSAPPLICATION_SIMULATIONVARIABLES_H

#include <cstdint>
#include <iostream>
#include <array>

#include "ns3/application.h"
#include "ns3/wave-net-device.h"
#include "ns3/wifi-phy.h"

using namespace ns3;

// 车辆节点的类型
#define AV 1  //无人驾驶车辆
#define MV 2  //有人驾驶车辆

// 车辆在车群中的角色
#define FREE 1
#define AVG_Member 2

// 数据包类型
#define HELLO 1 //hello数据包类型
#define TASK  2 //任务卸载数据包类型

//存放邻居有人/无人驾驶车辆的信息
typedef struct 
{
    Address nei_Mac;    //主键，每一个节点的唯一标识

    uint32_t nei_vehicleType; //邻居车辆类型
	uint32_t nei_AVGRole; //邻居车辆在无人驾驶车群中的角色
	double nei_LNDegree;  //邻居车辆引领度
	uint32_t nei_managedNodeCounts; //邻居车辆的跟随节点数量

    Time nei_first_beacon;     //第一次通信时间
    Time nei_last_beacon;      //最后一次通信时间
    double total_Data_ReceivedFromNei; //收到邻居车辆发送的数据量
    double nei_total_datainkb; //邻居车辆发送的数据量
    Time nei_last_delay;     //邻居节点上一次的时延
    double total_Data_Send2Nei; //已经向邻居节点发送的数据量
    
    //移动特征
    Vector nei_speed; //速度
    double nei_accel; //加速度
    Vector nei_pos;   //位置
    double nei_mov_angle; //运动方向

    //网络性能
    double nei_delivery_rate; //投递率
    double nei_throughout;    //吞吐量
    Time nei_delay;         //时延
    Time nei_jitter;        //抖动
    Time nei_RRT;           //通信往返时间
    Time nei_connect_duration; //连通时长

    // [新增] 邻居的预计排队等待时间 (秒)
    // 智能排队的核心：邻居告诉我它要忙多久
    double nei_estimatedWaitTime; 

} NeiInfo;

//存放无人驾驶车辆的属性信息
typedef struct
{
    Address Mac;          
    uint32_t vehicleType; 
    uint32_t AVGRole; 
    double LNDegree;  
    uint32_t managedNodeCounts; 

    double acceleration; 
    double mov_angle;    
    double throughout;   
    Vector speed;       
    Vector pos;         

}HGNode;

typedef struct
{
    Address From_mac;
    Address To_mac;

    double delivery_rate; 
    Time delay;         
    Time jitter;        
    Time RRT;           
    Time connect_duration; 
}HGEdge;

struct ActStruct
{
    uint32_t act_c;
    std::array<bool, 10> JoinEmbeddingResp; 
};

#endif
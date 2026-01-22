#ifndef WAVETEST_CUSTOM_APPLICATION_H
#define WAVETEST_CUSTOM_APPLICATION_H

#include "ns3/application.h"
#include "ns3/wave-net-device.h"
#include "ns3/wifi-phy.h"
#include "ns3/random-variable-stream.h" 
#include <vector>

#include "simulationVariables.h"

using namespace ns3;

class CustomApplication : public ns3::Application
{
public:
    static TypeId GetTypeId (void);
    virtual TypeId GetInstanceTypeId (void) const;

    CustomApplication();
    ~CustomApplication();

    void BroadcastInformation();
    bool ReceivePacket (Ptr<NetDevice> device,Ptr<const Packet> packet,uint16_t protocol, const Address &sender);
    void SetBroadcastInterval (Time interval);
    void UpdateNeighbor (Address addr);
    void PrintNeighbors ();
    void SetWifiMode (WifiMode mode);
    void RemoveOldNeighbors();

    // Getters & Setters
    std::list <NeiInfo> Get_m_neighbors(); 
    Address Get_m_Mac();          
    uint32_t Get_m_vehicleType(); 
    uint32_t Get_m_AVGRole();     
    double Get_m_LNDegree();      
    uint32_t Get_m_managedNodeCounts(); 
    double Get_m_acceleration(); 
    double Get_m_mov_angle();    
    double Get_m_throughout();   
    Vector Get_m_speed();        
    Vector Get_m_pos();          

    uint32_t Get_m_currentTaskSize();    
    double Get_m_currentTaskMaxDelay();  
    uint32_t Get_m_localCompPower();     

    void Set_m_lastReward(double reward);
    double GetAndReset_m_lastReward();

    uint32_t Get_m_isIdle();
    void Set_m_isIdle(uint32_t status);

    void TaskFinished();

    // [新增] 关键接口：支持 SendMessageToTarget 发送 TASK 类型
    bool SendMessageToTarget(uint32_t messageType, Address targetAddr); 

    // [新增] 智能排队相关接口
    double GetLocalWaitTime();           // 获取本地当前的排队等待时间 (秒)
    void ExecuteTask(uint32_t taskSize); // 立即将任务加入本地队列并执行（更新忙碌时间）

private:

    void StartApplication(); 

    Ptr<WaveNetDevice> m_waveDevice; 

    Time m_broadcast_time; 
    Time m_time_limit; 
    WifiMode m_mode; 
    uint32_t m_packetSize; 

    Address m_Mac;          
    uint32_t m_vehicleType; 
    uint32_t m_AVGRole; 
    double m_LNDegree;  
    uint32_t m_managedNodeCounts; 

    double m_acceleration; 
    double m_mov_angle; 
    double m_throughout; 
    Vector m_speed; 
    Vector m_pos;
    
    std::list <NeiInfo> m_neighbors;  

    Ptr<UniformRandomVariable> m_ran_taskSize;  
    Ptr<UniformRandomVariable> m_ran_taskDelay; 
    Time m_taskGenInterval; 

    uint32_t m_currentTaskSize;      
    double m_currentTaskMaxDelay;    
    uint32_t m_localCompPower;       
    double m_lastReward;             
    uint32_t m_isIdle;               

    // [新增] 队列管理变量
    // 记录节点处理完当前所有排队任务的时间点
    // 比如：如果它是 10.5s，现在是 10.0s，说明我还得忙 0.5s
    Time m_queueFreeTime; 

    void UpdateNeighbor (Address its_Mac, uint32_t its_vehicleType, uint32_t its_AVGRole, double its_LNDegree, uint32_t its_managedNodeCounts,
        double its_dpSize,double its_sendTotal, Vector its_speed, double its_nei_accel,
        Vector its_nei_pos, double its_nei_mov_angle, double its_nei_throughout, Time its_delay, double its_estWaitTime); // [修改] 增加参数

    void UpdateMyself();
    void GenerateTask();
};

#endif
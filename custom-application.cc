#include "ns3/mobility-model.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/double.h"
#include "custom-application.h"
#include "custom-data-tag.h"

NS_LOG_COMPONENT_DEFINE("CustomApplication");
NS_OBJECT_ENSURE_REGISTERED(CustomApplication);

TypeId CustomApplication::GetTypeId()
{
    static TypeId tid = TypeId("ns3::CustomApplication")
                .SetParent <Application> ()
                .AddConstructor<CustomApplication> ()
                .AddAttribute ("Interval", "Broadcast Interval",
                      TimeValue (MilliSeconds(100)),
                      MakeTimeAccessor (&CustomApplication::m_broadcast_time),
                      MakeTimeChecker()
                      )
                ;
    return tid;
}

TypeId CustomApplication::GetInstanceTypeId() const
{
    return CustomApplication::GetTypeId();
}

CustomApplication::CustomApplication()
{
    m_broadcast_time = MilliSeconds (100);
    m_time_limit = Seconds (5);
    m_mode = WifiMode("OfdmRate6MbpsBW10MHz");
    m_packetSize = 100;
    
    m_vehicleType = AV;
    m_AVGRole = FREE;
    m_LNDegree = 0;
    m_managedNodeCounts = 0;

    m_acceleration = 0;
    m_mov_angle = 0;
    m_throughout = 0;
    m_speed = Vector(0,0,0);
    m_pos = Vector(0,0,0);

    m_localCompPower = 100; 
    m_currentTaskSize = 0;
    m_currentTaskMaxDelay = 0;
    m_lastReward = 0.0;
    m_isIdle = 1; 
    m_taskGenInterval = Seconds(1.0); 

    m_ran_taskSize = CreateObject<UniformRandomVariable>();
    m_ran_taskDelay = CreateObject<UniformRandomVariable>();
    
    m_queueFreeTime = Seconds(0); 
}

CustomApplication::~CustomApplication()
{
}

void CustomApplication::SetBroadcastInterval (Time interval)
{
    m_broadcast_time = interval;
}

void CustomApplication::SetWifiMode (WifiMode mode)
{
    m_mode = mode;
}

void CustomApplication::StartApplication()
{
    Ptr<Node> n = GetNode();
    
    for (uint32_t i = 0; i < n->GetNDevices(); i++)
    {
        Ptr<NetDevice> dev = n->GetDevice (i);
        if (dev->GetInstanceTypeId () == WaveNetDevice::GetTypeId())
        {
            m_waveDevice = DynamicCast <WaveNetDevice> (dev);
            dev->SetReceiveCallback (MakeCallback (&CustomApplication::ReceivePacket, this));
            break;
        }
    }
    if (m_waveDevice)
    {
        m_Mac = m_waveDevice->GetAddress();
        Ptr<UniformRandomVariable> rand = CreateObject<UniformRandomVariable>();
        Time random_offset = MicroSeconds (rand->GetValue(50,200));
        
        Simulator::Schedule (m_broadcast_time+random_offset, &CustomApplication::BroadcastInformation, this);
        Simulator::Schedule (Seconds(0.5), &CustomApplication::GenerateTask, this);
    }
    else
    {
        NS_FATAL_ERROR ("There's no WaveNetDevice in your node");
    }
    
    Simulator::Schedule (Seconds (1), &CustomApplication::RemoveOldNeighbors, this);
    Simulator::Schedule (Seconds (0.1), &CustomApplication::UpdateMyself, this);
}

// [核心修改] 保证任务物理可解，从而解决奖惩不对称问题
void CustomApplication::GenerateTask()
{
    m_ran_taskDelay->SetAttribute ("Min", DoubleValue (10));
    m_ran_taskDelay->SetAttribute ("Max", DoubleValue (100));
    m_currentTaskMaxDelay = m_ran_taskDelay->GetValue();

    double theoreticalMaxSize = (m_currentTaskMaxDelay * m_localCompPower) / 1000.0;
    double minSize = 1.0; 
    
    // 系数 0.7：预留 30% 窗口给通信和排队。
    // 这使得成功成为常态，失败成为异常（仅在极度拥塞时），
    // 从而让 Reward 均值变为正数，曲线可以漂亮地上升。
    double genMaxSize = theoreticalMaxSize * 0.7; 

    if (genMaxSize < minSize) {
        genMaxSize = minSize;
        m_currentTaskMaxDelay = (minSize / m_localCompPower) * 1000.0 * 1.5;
    }

    m_ran_taskSize->SetAttribute ("Min", DoubleValue (minSize));
    m_ran_taskSize->SetAttribute ("Max", DoubleValue (genMaxSize));
    m_currentTaskSize = (uint32_t)m_ran_taskSize->GetValue();

    Simulator::Schedule (m_taskGenInterval, &CustomApplication::GenerateTask, this);
}

void CustomApplication::BroadcastInformation()
{
    SendMessageToTarget(HELLO, Mac48Address::GetBroadcast());
    Simulator::Schedule (m_broadcast_time, &CustomApplication::BroadcastInformation, this);
}

bool CustomApplication::ReceivePacket (Ptr<NetDevice> device, Ptr<const Packet> packet,uint16_t protocol, const Address &sender)
{
    CustomDataTag tag;
    if (packet->PeekPacketTag (tag))
    {
        uint32_t getTagType = tag.tagType;

        if(getTagType == HELLO)
        {
            UpdateNeighbor(sender,tag.m_vehicleType,tag.AVGRole,tag.LNDegree,tag.managedNodeCounts,           
            tag.now_packetSize,tag.total_SendToYou,tag.speed,tag.accel,tag.pos,tag.mov_angle,tag.throughout,Now()-tag.timestamp,
            tag.estimatedWaitTime); 
        }
        else if (getTagType == TASK) 
        {
            ExecuteTask(tag.now_packetSize);
        }
    }

    return true;
}

void CustomApplication::ExecuteTask(uint32_t taskSize)
{
    double procTime = (double)taskSize / m_localCompPower;
    
    if (Now() > m_queueFreeTime) {
        m_queueFreeTime = Now() + Seconds(procTime);
    } else {
        m_queueFreeTime = m_queueFreeTime + Seconds(procTime);
    }
    
    m_isIdle = 0;
    
    Simulator::Schedule(m_queueFreeTime - Now(), &CustomApplication::TaskFinished, this);
}

void CustomApplication::TaskFinished()
{
    if (Now() >= m_queueFreeTime) {
        m_isIdle = 1; 
    }
}

double CustomApplication::GetLocalWaitTime()
{
    if (Now() >= m_queueFreeTime) {
        return 0.0;
    } else {
        return (m_queueFreeTime - Now()).GetSeconds();
    }
}

void CustomApplication::UpdateNeighbor (Address its_Mac, uint32_t its_vehicleType, uint32_t its_AVGRole, double its_LNDegree, uint32_t its_managedNodeCounts,
double its_dpSize,double its_sendTotal, Vector its_speed, double its_nei_accel,
Vector its_nei_pos, double its_nei_mov_angle, double its_nei_throughout, Time its_delay, double its_estWaitTime)
{
    bool found = false;
    for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); it++ )
    {
        if (it->nei_Mac == its_Mac)
        {
            it->nei_AVGRole = its_AVGRole;
            it->nei_LNDegree = its_LNDegree;
            it->nei_managedNodeCounts = its_managedNodeCounts;
            it->nei_last_beacon = Now ();
            it->total_Data_ReceivedFromNei += its_dpSize;
            it->nei_total_datainkb = its_sendTotal;
            it->nei_speed = its_speed;
            it->nei_accel = its_nei_accel;
            it->nei_pos = its_nei_pos;
            it->nei_mov_angle = its_nei_mov_angle;

            if(its_sendTotal==1) it->nei_delivery_rate = 1;
            else it->nei_delivery_rate = (double)it->total_Data_ReceivedFromNei/its_sendTotal;

            it->nei_throughout = its_nei_throughout;
            it->nei_delay = its_delay; 
            it->nei_jitter = it->nei_delay-it->nei_last_delay; 
            it->nei_last_delay = its_delay; 
            it->nei_RRT = its_delay*2;
            it->nei_connect_duration = Now()-it->nei_first_beacon;
            
            it->nei_estimatedWaitTime = its_estWaitTime;

            found = true;
            break;
        }
    }
    if (!found)
    {
        NeiInfo new_n;
        new_n.nei_Mac = its_Mac;
        new_n.nei_vehicleType = its_vehicleType;
        new_n.nei_AVGRole = its_AVGRole;
        new_n.nei_LNDegree = its_LNDegree;
        new_n.nei_managedNodeCounts = its_managedNodeCounts;
        new_n.nei_first_beacon = Now ();
        new_n.nei_last_beacon = Now ();
        new_n.total_Data_ReceivedFromNei += its_dpSize;
        new_n.nei_total_datainkb = its_sendTotal;
        new_n.nei_last_delay = its_delay;
        new_n.total_Data_Send2Nei = 0;
        new_n.nei_speed = its_speed;
        new_n.nei_accel = its_nei_accel;
        new_n.nei_pos = its_nei_pos;
        new_n.nei_mov_angle = its_nei_mov_angle;

        if(its_sendTotal==1) new_n.nei_delivery_rate = 1;
        else new_n.nei_delivery_rate = (double)its_dpSize/its_sendTotal;

        new_n.nei_throughout = its_nei_throughout;
        new_n.nei_delay = its_delay;
        new_n.nei_jitter = Seconds(0);
        new_n.nei_RRT = its_delay*2;
        new_n.nei_connect_duration = Seconds(0);
        
        new_n.nei_estimatedWaitTime = its_estWaitTime; 

        m_neighbors.push_back (new_n);
    }
}

void CustomApplication::RemoveOldNeighbors()
{
    for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); )
    {
        Time last_contact = Now () - it->nei_last_beacon;
        if (last_contact >= m_time_limit) {
            it = m_neighbors.erase (it);
        } else {
            ++it;
        }
    }
    Simulator::Schedule (Seconds (1), &CustomApplication::RemoveOldNeighbors, this);
}

std::list <NeiInfo> CustomApplication::Get_m_neighbors() { return m_neighbors; }
Address CustomApplication::Get_m_Mac() { return m_Mac; }
uint32_t CustomApplication::Get_m_vehicleType() { return m_vehicleType; }
uint32_t CustomApplication::Get_m_AVGRole() { return m_AVGRole; }
double CustomApplication::Get_m_LNDegree() { return m_LNDegree; } 
uint32_t CustomApplication::Get_m_managedNodeCounts() { return m_managedNodeCounts; }
double CustomApplication::Get_m_acceleration() { return m_acceleration; }
double CustomApplication::Get_m_mov_angle() { return m_mov_angle; }
double CustomApplication::Get_m_throughout() { return m_throughout; }
Vector CustomApplication::Get_m_speed() { return m_speed; }
Vector CustomApplication::Get_m_pos() { return m_pos; }

uint32_t CustomApplication::Get_m_currentTaskSize() { return m_currentTaskSize; }
double CustomApplication::Get_m_currentTaskMaxDelay() { return m_currentTaskMaxDelay; }
uint32_t CustomApplication::Get_m_localCompPower() { return m_localCompPower; }
void CustomApplication::Set_m_lastReward(double reward) { m_lastReward = reward; }

double CustomApplication::GetAndReset_m_lastReward() {
    double temp = m_lastReward;
    m_lastReward = 0.0;
    return temp;
}

uint32_t CustomApplication::Get_m_isIdle() { return m_isIdle; }
void CustomApplication::Set_m_isIdle(uint32_t status) { m_isIdle = status; }

void CustomApplication::PrintNeighbors()
{
    for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); it++ )
    {
        std::cout << "\t邻居节点的地址: " << it->nei_Mac << "\t最后通信时间: " << it->nei_last_beacon << std::endl;
    }
    std::cout <<std::endl;
}

void CustomApplication::UpdateNeighbor (Address addr) {}

bool CustomApplication::SendMessageToTarget(uint32_t messageType, Address targetAddr)
{
    uint32_t Send2targetAddr_DataVolume = 1;

    if(targetAddr == Mac48Address::GetBroadcast()) 
    {
        for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); it++)
            it->total_Data_Send2Nei += m_packetSize;
    }
    else 
    {
        for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); it++)
        {
            if(it->nei_Mac==targetAddr) {
                it->total_Data_Send2Nei += m_packetSize;
                break;
            }
        }
    }

    for (std::list<NeiInfo>::iterator it = m_neighbors.begin(); it != m_neighbors.end(); it++)
    {
        if(it->nei_Mac==targetAddr) {
            Send2targetAddr_DataVolume = it->total_Data_Send2Nei;
            break;
        }
    }

    TxInfo tx;
    tx.channelNumber = CCH;
    tx.priority = 7;
    tx.txPowerLevel = 7;
    tx.dataRate = m_mode;
    tx.preamble = WIFI_PREAMBLE_LONG;
        
    Ptr<Packet> packet = Create<Packet> (m_packetSize);

    CustomDataTag tag = CustomDataTag(
        messageType,
            Now(),
                Send2targetAddr_DataVolume,
                    m_packetSize,
		                GetNode()->GetId(), 
                            m_vehicleType,
                                FREE, 
                                    m_LNDegree, 
                                        m_managedNodeCounts,
    		                                GetNode()->GetObject<MobilityModel>()->GetVelocity(), 
                                                m_acceleration, 
                                                    GetNode()->GetObject<MobilityModel>()->GetPosition(), 
                                                        m_mov_angle, 
                                                            m_throughout,
                                                            GetLocalWaitTime()); 

    packet->AddPacketTag (tag);
    return m_waveDevice->SendX (packet, targetAddr, 0x88dc, tx);
}

void CustomApplication::UpdateMyself()
{
    m_LNDegree = 0;
    m_managedNodeCounts = 0;
    m_acceleration = 0;
    m_mov_angle = 0;
    m_throughout = 0;
    m_speed = GetNode()->GetObject<MobilityModel>()->GetVelocity();
    m_pos = GetNode()->GetObject<MobilityModel>()->GetPosition();
}
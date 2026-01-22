#include "gym2ns3.h"

Ns2Rl_Active::Ns2Rl_Active()
{
    SetOpenGymInterface(OpenGymInterface::Get());
}

Ns2Rl_Active::~Ns2Rl_Active()
{
}

TypeId Ns2Rl_Active::GetTypeId()
{
    static TypeId tid = TypeId("ns3::ApbEnv").SetParent<OpenGymEnv>().SetGroupName("OpenGym");
    return tid;
}

void Ns2Rl_Active::DoDispose()
{
}

uint32_t Ns2Rl_Active::GetAPlusB()
{
    // m_ExtraInfo = "";
    // std::cout<<ExtraInfo<<std::endl;
    // m_ExtraInfo = ExtraInfo + "";
    Notify();
    return m_sum;
}

Ptr<OpenGymSpace> Ns2Rl_Active::GetActionSpace()
{
    std::vector<uint32_t> shape = {1};
    std::string dtype = TypeNameGet<uint32_t>();
    Ptr<OpenGymBoxSpace> box = CreateObject<OpenGymBoxSpace>(0, 41, shape, dtype);
    return box;
}

Ptr<OpenGymSpace> Ns2Rl_Active::GetObservationSpace()
{
    std::vector<uint32_t> shape = {2};
    std::string dtype = TypeNameGet<uint32_t>();
    Ptr<OpenGymBoxSpace> box = CreateObject<OpenGymBoxSpace>(0, 10, shape, dtype);
    return box;
}

bool Ns2Rl_Active::GetGameOver()
{
    return false;
}

Ptr<OpenGymDataContainer> Ns2Rl_Active::GetObservation()
{
    std::vector<uint32_t> shape = {2};
    Ptr<OpenGymBoxContainer<uint32_t>> box = CreateObject<OpenGymBoxContainer<uint32_t>>(shape);

    box->AddValue(m_a);
    box->AddValue(m_b);

    return box;
}

float Ns2Rl_Active::GetReward()
{
    /**
     * 计算强化学习生成的动作的奖励，这个奖励函数也可以作为选择车群形成的开始节点
     * 
     * 从节点移动属性、通信属性两个层面上考虑，所有属性都应在归一化之后进行计算
     * 
     * 移动属性包括：节点之间运动方向夹角（最大是90度）、位置邻近程度（最大是通信范围）、节点速度相似程度（最大是车辆的最大速度）
     * 通信属性包括：投递率（最大是1）、时延（最大是？ms）、连通时长（最大是仿真时长）
     * 
     * 对于所有车群成员，根据车群成员之间的跟随关系，计算两两之间的移动属性相似度和通信属性相似度
     * 
    */
    return 0.0;
}

std::string Ns2Rl_Active::GetExtraInfo()
{
    return m_ExtraInfo;
}

bool Ns2Rl_Active::ExecuteActions(Ptr<OpenGymDataContainer> action)
{
    Ptr<OpenGymBoxContainer<uint32_t>> box = DynamicCast<OpenGymBoxContainer<uint32_t>>(action);
    m_sum = box->GetValue(0);
    // 这里需要根据action判断是否允许车辆加入，给节点发送同意或拒绝请求

    return true;
}
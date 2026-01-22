#ifndef GMY_TO_NS3_H
#define GMY_TO_NS3_H

// ns3ai相关头文件
#include <ns3/ai-module.h>
#include <ns3/core-module.h>
#include <chrono>
#include <iostream>
#include <vector>

#include "simulationVariables.h"

using namespace ns3;

class Ns2Rl_Active : public OpenGymEnv
{
  public:
    Ns2Rl_Active();
    ~Ns2Rl_Active() override;
    static TypeId GetTypeId();
    void DoDispose() override;

    uint32_t GetAPlusB();

    // OpenGym相关的7个接口
    Ptr<OpenGymSpace> GetActionSpace() override;
    Ptr<OpenGymSpace> GetObservationSpace() override;
    bool GetGameOver() override;
    Ptr<OpenGymDataContainer> GetObservation() override;
    float GetReward() override;
    std::string GetExtraInfo() override;
    bool ExecuteActions(Ptr<OpenGymDataContainer> action) override;

    // ns3与ns3ai之间交互的数据
    // std::vector<AVInfoStruct> AVInfoVec;

    uint32_t m_a;
    uint32_t m_b;
    std::string m_ExtraInfo="";

    uint32_t m_sum;
};

#endif 
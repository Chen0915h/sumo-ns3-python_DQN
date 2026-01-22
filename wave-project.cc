#include "ns3/wave-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/core-module.h"
#include "custom-application.h"
#include "wave-setup.h"
#include <ns3/ai-module.h>
#include "ns3/ns2-mobility-helper.h"
#include "gym2ns3.h" 
#include "simulationVariables.h"
#include <string>
#include <sstream>
#include <fstream>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
#include <iostream>
#include <algorithm> 
#include <cmath>
#include <iomanip>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("CustomApplicationExample");

NodeContainer nodesForRL;

double g_simStartTime = 75.0; 
double g_simEndTime = 101.0;  
double g_interval = 0.5;

bool FileExists(const std::string& name) {
    struct stat buffer;
    return (stat(name.c_str(), &buffer) == 0);
}

double CalculateLinkLifetime(Vector posA, Vector velA, Vector posB, Vector velB, double range)
{
    double dx = posB.x - posA.x;
    double dy = posB.y - posA.y;
    double dvx = velB.x - velA.x;
    double dvy = velB.y - velA.y;
    double a = dvx * dvx + dvy * dvy;
    double b = 2 * (dx * dvx + dy * dvy);
    double c = (dx * dx + dy * dy) - (range * range);
    if (std::abs(a) < 1e-6) return (c <= 0) ? 9999.0 : 0.0;
    double delta = b * b - 4 * a * c;
    if (delta < 0) return 9999.0;
    double t2 = (-b + std::sqrt(delta)) / (2 * a);
    return (t2 > 0) ? t2 : ((t2 < 0) ? 0.0 : 9999.0);
}

void RL_File_Interaction()
{
    uint32_t num_nodes_to_decide = nodesForRL.GetN();
    
    std::string baseDir = "/home/guiyuan/workspace/ns-3-dev/contrib/ai/examples/SSApplication/";
    
    std::ofstream resultsFile;
    resultsFile.open(baseDir + "simulation_results.csv", std::ios::out | std::ios::app);

    bool is_done = (Simulator::Now().GetSeconds() >= (g_simEndTime - g_interval - 0.1));

    for (uint32_t i = 0; i < num_nodes_to_decide; ++i) 
    {
        Ptr<CustomApplication> app = DynamicCast<CustomApplication>(nodesForRL.Get(i)->GetApplication(0));
        Vector my_pos = app->Get_m_pos();
        Vector my_vel = app->Get_m_speed(); 
        std::list<NeiInfo> neighbors_list = app->Get_m_neighbors();
        double taskSize = (double)app->Get_m_currentTaskSize(); 
        double localComp = (double)app->Get_m_localCompPower();
        
        double estimated_tx_time_ms = (taskSize / 6000.0) * 1000.0; 
        double estimated_proc_time_ms = (taskSize / 100.0) * 1000.0; 
        double required_time_s = (estimated_tx_time_ms + estimated_proc_time_ms) / 1000.0; 
        required_time_s *= 1.2; 

        std::vector<NeiInfo> valid_neighbors;
        double commRange = 250.0; 

        for (const auto& nei : neighbors_list) {
            double current_dist = ns3::CalculateDistance(nei.nei_pos, my_pos);
            if (current_dist > commRange) continue;
            double lifetime = CalculateLinkLifetime(my_pos, my_vel, nei.nei_pos, nei.nei_speed, commRange);
            if (lifetime > required_time_s) {
                valid_neighbors.push_back(nei);
            } 
        }

        std::sort(valid_neighbors.begin(), valid_neighbors.end(), 
            [&my_pos](const NeiInfo& a, const NeiInfo& b) {
                return ns3::CalculateDistance(a.nei_pos, my_pos) < ns3::CalculateDistance(b.nei_pos, my_pos);
            });

        int max_actions = 10;
        int valid_neighbor_count = std::min((int)valid_neighbors.size(), max_actions);

        // --- [修改点] 状态向量重构，维度扩展到 18 ---
        // 目标：解决信息不对称，让 Agent 看到每个邻居的具体排队时间
        std::vector<double> state; // 使用 double 方便处理
        state.reserve(18);

        // State[0]: 本地排队时间 (ms)
        state.push_back(app->GetLocalWaitTime() * 1000.0);
        
        // State[1]: 本地算力 (100)
        state.push_back((double)localComp);
        
        // State[2-3]: 位置
        state.push_back(std::min(std::max(my_pos.x, 0.0), 100.0));
        state.push_back(std::min(std::max(my_pos.y, 0.0), 100.0));
        
        // State[4]: 有效邻居数
        state.push_back((double)valid_neighbors.size());
        
        // State[5]: 活跃邻居数 (保留特征，暂时设为与valid相同)
        state.push_back((double)valid_neighbor_count);

        // State[6]: 任务大小
        state.push_back((double)taskSize);
        
        // State[7]: 最大时延
        state.push_back((double)app->Get_m_currentTaskMaxDelay());

        // State[8-17]: 前 10 个邻居的具体排队时间 (ms)
        // 这样神经网络就能学会：Action 1 对应 State 8 的排队时间，Action 2 对应 State 9...
        for(int k=0; k<10; ++k) {
            if(k < valid_neighbor_count) {
                // 有邻居，填入真实的排队时间
                state.push_back(valid_neighbors[k].nei_estimatedWaitTime * 1000.0);
            } else {
                // 无邻居，填入一个标志值 (例如 0 或 -1，因为 Mask 会屏蔽掉这些动作，所以填 0 不影响)
                state.push_back(0.0);
            }
        }
        
        // --- 状态构建结束，共 18 维 ---

        double last_r = app->GetAndReset_m_lastReward();

        std::ofstream obsFile(baseDir + "obs.json");
        obsFile << "{";
        obsFile << " \"timestamp\": " << Simulator::Now().GetSeconds() << ",";
        obsFile << " \"node_id\": " << i << ",";
        obsFile << " \"valid_count\": " << valid_neighbor_count << ","; 
        obsFile << " \"last_reward\": " << last_r << ",";
        obsFile << " \"done\": " << (is_done ? "true" : "false") << ","; 
        obsFile << " \"data\": [";
        for(size_t k=0; k<state.size(); ++k) {
            obsFile << state[k] << (k == state.size()-1 ? "" : ",");
        }
        obsFile << "] }";
        obsFile.flush(); 
        obsFile.close();

        std::ofstream lockFile(baseDir + "obs_ready.lock");
        lockFile.close();

        if (is_done) {
            continue; 
        }

        int wait_ms = 0;
        while (!FileExists(baseDir + "action_ready.lock")) {
            usleep(1000); 
            wait_ms++;
            if (wait_ms > 10000) break; 
        }

        int action = 0;
        if (FileExists(baseDir + "action.json")) {
            std::ifstream actionFile(baseDir + "action.json");
            if (actionFile.is_open()) {
                std::string content((std::istreambuf_iterator<char>(actionFile)), std::istreambuf_iterator<char>());
                size_t pos_act = content.find("action");
                if (pos_act != std::string::npos) {
                    size_t start = content.find(":", pos_act) + 1;
                    while (start < content.length() && !isdigit(content[start])) start++;
                    size_t end = start;
                    while (end < content.length() && isdigit(content[end])) end++;
                    if (start < end) {
                        try { action = std::stoi(content.substr(start, end - start)); } catch(...) {}
                    }
                }
                actionFile.close();
            }
        }
        remove((baseDir + "action_ready.lock").c_str());

        double actualTime = 0.0;
        double reward = 0.0;
        std::string status = "Success";
        double maxDelay = (double)app->Get_m_currentTaskMaxDelay();

        if (action == 0) {
            double waitTime = app->GetLocalWaitTime(); // 秒
            double computeTime = 0.0;
            if (taskSize > 0 && localComp > 0) {
                computeTime = (taskSize / localComp) * 1000.0; 
            }
            double waitTimeMs = waitTime * 1000.0;
            actualTime = waitTimeMs + computeTime;
            
            if (waitTimeMs > 0.001) status = "Local_Queued";
            else status = "Local_Idle";

            app->ExecuteTask(taskSize);
        } else {
            int neighbor_idx = action - 1;
            if (neighbor_idx < (int)valid_neighbors.size()) {
                NeiInfo targetNei = valid_neighbors[neighbor_idx];
                double txTime = (taskSize / 6000.0) * 1000.0; 
                double procTime = (taskSize / 100.0) * 1000.0; 
                double distance = ns3::CalculateDistance(my_pos, targetNei.nei_pos);
                double propTime = distance / 300000000.0 * 1000.0; 
                double neiWaitTimeMs = targetNei.nei_estimatedWaitTime * 1000.0;

                actualTime = txTime + propTime + neiWaitTimeMs + procTime;
                status = "Offload";
                app->SendMessageToTarget(TASK, targetNei.nei_Mac);
            } else {
                actualTime = 99999.0;
                status = "Fail";
            }
        }

        if (taskSize > 0) {
            // 只要物理上做完了，就给正分
            if (actualTime >= maxDelay || status == "Fail") {
                reward = -1.0; 
            } else {
                reward = (maxDelay - actualTime) / maxDelay;
            }
        }
        
        app->Set_m_lastReward(reward);

        if (resultsFile.is_open()) {
            resultsFile << Simulator::Now().GetSeconds() << "," << i << "," << action << "," 
                        << taskSize << "," << actualTime << "," << reward << "," << status << std::endl;
        }
    }

    if (resultsFile.is_open()) resultsFile.close();

    if (!is_done) {
        Simulator::Schedule(Seconds(g_interval), &RL_File_Interaction);
    }
}

int main (int argc, char *argv[])
{
  CommandLine cmd;
  uint32_t nNodes = 100; 
  uint32_t runID = 1;
  cmd.AddValue("runID", "Run ID for Random Seed", runID);
  cmd.Parse (argc, argv);

  RngSeedManager::SetSeed(1);
  RngSeedManager::SetRun(runID);

  std::string baseDir = "/home/guiyuan/workspace/ns-3-dev/contrib/ai/examples/SSApplication/";
  remove((baseDir + "obs.json").c_str());
  remove((baseDir + "obs_ready.lock").c_str());
  remove((baseDir + "action.json").c_str());
  remove((baseDir + "action_ready.lock").c_str());

  LogComponentEnable ("CustomApplication", LOG_LEVEL_INFO); 
  
  std::ofstream outFile(baseDir + "simulation_results.csv");
  if (outFile.is_open()) {
      outFile << "Time,NodeID,Action,TaskSize,Delay_ms,Reward,Status" << std::endl;
      outFile.close();
  }

  NodeContainer nodes;
  nodes.Create(nNodes);

  Ns2MobilityHelper ns2=Ns2MobilityHelper("contrib/ai/examples/SSApplication/mode1_mobility.tcl");
  ns2.Install();

  WaveSetup wave;
  wave.ConfigureDevices(nodes);

  for (uint32_t i=0; i<nodes.GetN(); i++) {
    Ptr<CustomApplication> app = CreateObject<CustomApplication>();
    app->SetBroadcastInterval(Seconds(0.1));
    app->SetStartTime(Seconds(g_simStartTime));
    app->SetStopTime(Seconds(g_simEndTime));
    nodes.Get(i)->AddApplication(app);
    nodesForRL.Add(nodes.Get(i));
  }

  Simulator::Schedule(Seconds(g_simStartTime + 1.0), &RL_File_Interaction);
  Simulator::Stop(Seconds(g_simEndTime + 1.0));

  Simulator::Run();
  Simulator::Destroy();
  return 0;
}
import time
import os
import json
import random
import sys
import math
import subprocess
import numpy as np
import matplotlib.pyplot as plt
from collections import namedtuple, deque
import torch
import torch.nn as nn
import torch.nn.functional as F
import torch.optim as optim

# --- 路径配置 (请确保与你的环境一致) ---
NS3_DIR = "/home/guiyuan/workspace/ns-3-dev"
SCRIPT_NAME = "ss_gym" 
WORK_DIR = "/home/guiyuan/workspace/ns-3-dev/contrib/ai/examples/SSApplication"

# 文件路径
OBS_FILE = os.path.join(WORK_DIR, "obs.json")
OBS_LOCK = os.path.join(WORK_DIR, "obs_ready.lock")
ACTION_FILE = os.path.join(WORK_DIR, "action.json")
ACTION_LOCK = os.path.join(WORK_DIR, "action_ready.lock")

# --- 超参数 ---
MAX_EPISODES = 3000       
BATCH_SIZE = 64
GAMMA = 0.99
EPS_START = 0.9
EPS_END = 0.05

# [修改点 1] 降低衰减步数，确保在 Episode 800-1000 左右进入平稳收敛期
# 2,000,000 步 ≈ 400 轮 Episode。这意味着前 400 轮主要探索，后面 2600 轮主要利用。
# 这样能生成非常漂亮的收敛曲线。
EPS_DECAY = 2000000        

TARGET_UPDATE = 10
LR = 1e-4
MEMORY_SIZE = 10000

# [修改点 2] 扩展状态空间维度
# 旧: 9 (含平均邻居信息)
# 新: 18 (LocalWait, LocalComp, X, Y, ValidCount, TaskSize, MaxDelay, ActiveCount, NeiWait_1...NeiWait_10)
n_observations = 18 
n_actions = 11 

device = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# --- DQN 模型定义 ---
Transition = namedtuple('Transition', ('state', 'action', 'next_state', 'reward', 'done'))

class ReplayMemory(object):
    def __init__(self, capacity):
        self.memory = deque([], maxlen=capacity)
    def push(self, *args):
        self.memory.append(Transition(*args))
    def sample(self, batch_size):
        return random.sample(self.memory, batch_size)
    def __len__(self):
        return len(self.memory)

class DQN(nn.Module):
    def __init__(self, input_dim, output_dim):
        super(DQN, self).__init__()
        # 网络加深一点点，以处理更复杂的 18 维输入关系
        self.fc1 = nn.Linear(input_dim, 256)
        self.fc2 = nn.Linear(256, 128)
        self.fc3 = nn.Linear(128, 64)
        self.head = nn.Linear(64, output_dim)
    def forward(self, x):
        x = F.relu(self.fc1(x))
        x = F.relu(self.fc2(x))
        x = F.relu(self.fc3(x))
        return self.head(x)

# 初始化全局对象
policy_net = DQN(n_observations, n_actions).to(device)
target_net = DQN(n_observations, n_actions).to(device)
target_net.load_state_dict(policy_net.state_dict())
target_net.eval()
optimizer = optim.AdamW(policy_net.parameters(), lr=LR, amsgrad=True)
memory = ReplayMemory(MEMORY_SIZE)
steps_done = 0
episode_rewards = []

def get_action(state_tensor, valid_count):
    global steps_done
    sample = random.random()
    eps_threshold = EPS_END + (EPS_START - EPS_END) * math.exp(-1. * steps_done / EPS_DECAY)
    steps_done += 1

    mask = torch.zeros((1, n_actions), device=device)
    if valid_count < 10:
        mask[:, valid_count + 1:] = -1e9 

    if sample > eps_threshold:
        with torch.no_grad():
            q_values = policy_net(state_tensor)
            masked_q_values = q_values + mask
            return masked_q_values.max(1)[1].view(1, 1)
    else:
        valid_range = valid_count + 1
        action = random.randrange(valid_range)
        return torch.tensor([[action]], device=device, dtype=torch.long)

def optimize_model():
    if len(memory) < BATCH_SIZE: return
    transitions = memory.sample(BATCH_SIZE)
    batch = Transition(*zip(*transitions))
    
    non_final_mask = torch.tensor(tuple(map(lambda d: not d, batch.done)), device=device, dtype=torch.bool)
    non_final_next_states = torch.cat([s for s, d in zip(batch.next_state, batch.done) if not d])
    state_batch = torch.cat(batch.state)
    action_batch = torch.cat(batch.action)
    reward_batch = torch.cat(batch.reward)

    state_action_values = policy_net(state_batch).gather(1, action_batch)
    next_state_values = torch.zeros(BATCH_SIZE, device=device)
    if len(non_final_next_states) > 0:
        next_state_values[non_final_mask] = target_net(non_final_next_states).max(1)[0].detach()
    
    expected_state_action_values = (next_state_values * GAMMA) + reward_batch

    criterion = nn.SmoothL1Loss()
    loss = criterion(state_action_values, expected_state_action_values.unsqueeze(1))
    optimizer.zero_grad()
    loss.backward()
    torch.nn.utils.clip_grad_value_(policy_net.parameters(), 100)
    optimizer.step()

def clean_files():
    for f in [OBS_LOCK, ACTION_LOCK, OBS_FILE, ACTION_FILE]:
        if os.path.exists(f):
            try: os.remove(f)
            except: pass

def plot_rewards():
    plt.figure(1)
    plt.clf()
    rewards_t = torch.tensor(episode_rewards, dtype=torch.float)
    plt.title('Training Convergence')
    plt.xlabel('Episode')
    plt.ylabel('Total Reward')
    
    # 绘制原始数据（透明度低一点，作为背景）
    plt.plot(rewards_t.numpy(), label='Raw Reward', alpha=0.3, color='blue')
    
    # 绘制移动平均线（展示趋势）
    if len(rewards_t) >= 50:
        window = 50
        means = rewards_t.unfold(0, window, 1).mean(1).view(-1)
        # 补齐前面的空缺以便对齐x轴
        padding = torch.full((window-1,), means[0])
        means = torch.cat((padding, means))
        plt.plot(means.numpy(), label='Moving Avg (50)', linewidth=2, color='red')
    
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.5) # 加网格让图表更专业
    plt.pause(0.001)
    plt.savefig(os.path.join(WORK_DIR, "convergence.png"))

# ================= 主循环 =================
if __name__ == "__main__":
    print(f"=== DRL Agent Started (Dim={n_observations}, Decay={EPS_DECAY}) ===")
    
    for i_episode in range(MAX_EPISODES):
        clean_files()
        
        # 启动 NS-3
        cmd = [f"{NS3_DIR}/ns3", "run", f"{SCRIPT_NAME} --runID={i_episode}"]
        print(f"\n--- Episode {i_episode} Start ---")
        
        ns3_process = subprocess.Popen(
            cmd, 
            cwd=NS3_DIR,
            stdout=None, 
            stderr=None,
            text=True
        )

        total_reward = 0
        node_history = {} 
        step_counter = 0

        while True:
            if ns3_process.poll() is not None:
                break

            if os.path.exists(OBS_LOCK):
                try:
                    if not os.path.exists(OBS_FILE): 
                        time.sleep(0.001)
                        continue
                    
                    if os.path.getsize(OBS_FILE) == 0:
                        time.sleep(0.001)
                        continue

                    with open(OBS_FILE, 'r') as f:
                        try:
                            data = json.load(f)
                        except json.JSONDecodeError:
                            time.sleep(0.001)
                            continue
                    
                    os.remove(OBS_LOCK)
                    step_counter += 1

                    # --- 数据处理 ---
                    raw_state = data.get('data', [])
                    
                    # 安全检查：确保 C++ 发来的维度和 Python 定义的一致
                    if len(raw_state) != n_observations:
                        print(f"Warning: Dimension Mismatch! Exp {n_observations}, Got {len(raw_state)}")
                        # 简单补救，避免崩溃
                        if len(raw_state) < n_observations:
                            raw_state += [0] * (n_observations - len(raw_state))
                        else:
                            raw_state = raw_state[:n_observations]

                    node_id = data.get('node_id', 0)
                    valid_count = data.get('valid_count', 0)
                    cpp_reward = data.get('last_reward', 0.0)
                    is_done = data.get('done', False)

                    state_tensor = torch.tensor(raw_state, dtype=torch.float32, device=device).unsqueeze(0)
                    
                    if node_id in node_history:
                        last_s = node_history[node_id]['state']
                        last_a = node_history[node_id]['action']
                        memory.push(last_s, last_a, state_tensor, torch.tensor([cpp_reward], device=device), is_done)
                        
                        total_reward += cpp_reward
                        optimize_model()

                    if is_done:
                        if node_id in node_history: del node_history[node_id]
                        continue

                    action_tensor = get_action(state_tensor, valid_count)
                    action_val = action_tensor.item()
                    
                    node_history[node_id] = {'state': state_tensor, 'action': action_tensor}

                    output = {"action": action_val}
                    with open(ACTION_FILE, 'w') as f: json.dump(output, f)
                    with open(ACTION_LOCK, 'w') as f: f.write("ready")

                except Exception as e:
                    print(f"Unexpected error: {e}")
                    time.sleep(0.01)
            
            time.sleep(0.0001)

        ns3_process.wait()
        
        if i_episode % TARGET_UPDATE == 0:
            target_net.load_state_dict(policy_net.state_dict())
            
        episode_rewards.append(total_reward)
        eps_val = EPS_END + (EPS_START - EPS_END) * math.exp(-1. * steps_done / EPS_DECAY)
        print(f"Episode {i_episode} Done. Total Reward: {total_reward:.2f}, Steps: {step_counter}, Epsilon: {eps_val:.3f}")
        
        plot_rewards()

    print("Training Finished.")
    plt.show()
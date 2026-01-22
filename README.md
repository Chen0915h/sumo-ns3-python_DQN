NS3和NS3-AI安装教程

1.安装前注意事项（！！必读！！）

（1）Ubuntu的版本必须是22.04，用户需具有sudo权限

（2）必须安装conda

（3）需要protobuf的版本为3.20.3。如不是，办法如下：

$ pip install protobuf==3.20.3

$ pip show protobuf

2.安装NS3（经测试，NS3.38的版本是兼容当前NS3-AI版本）

（1）创建工作环境

$ cd

$ mkdir workspace

$ cd workspace

（2）克隆代码并进入ns-3-dev

$ git clone https://gitlab.com/nsnam/ns-3-dev.git

$ cd ns-3-dev

（3）检出NS3-3.38版本

$ git checkout -b ns-3.38-branch ns-3.38

（4）配置NS3

$ ./ns3 configure --enable-examples --enable-tests

$ ./ns3 build

（5）测试NS3

$ ./test.py

$ ./ns3 run first

3.安装NS3-AI（！！需使用发送压缩包，官方的代码有错！！）

（1）安装依赖环境

$ sudo apt install libboost-all-dev

$ sudo apt install libprotobuf-dev protobuf-compiler

$ sudo apt install pybind11-dev

（2）创建并进入conda环境

$ conda create -n ns3ai_env python=3.11

$ conda activate ns3ai_env

（3）上传NS3-AI代码至NS3安装目录下的./contrib/ai

MobaXterm上传即可！

（4）配置NS3-AI并启用Python接口

$ cd ~/workspace/ns-3-dev/

$ which python

$ ./ns3 configure --enable-examples -- -DPython_EXECUTABLE=/home/guiyuan/miniconda3/envs/ns3ai_env2/bin/python -DPython3_EXECUTABLE=/home/guiyuan/miniconda3/envs/ns3ai_env2/bin/python

$ ./ns3 build ai

$ pip install -e contrib/ai/python_utils

$ pip install -e contrib/ai/model/gym-interface/py

（5）编译运行示例

$ ./ns3 build ns3ai_apb_gym ns3ai_apb_msg_stru ns3ai_apb_msg_vec ns3ai_multibss ns3ai_rltcp_gym ns3ai_rltcp_msg ns3ai_ratecontrol_constant ns3ai_ratecontrol_ts ns3ai_ltecqi_msg ss_gym

$ cd ./contrib/ai/examples/a-plus-b/use-gym

$ python apb.py
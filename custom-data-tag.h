#ifndef CUSTOM_DATA_TAG_H
#define CUSTOM_DATA_TAG_H

#include "ns3/tag.h"
#include "ns3/vector.h"
#include "ns3/nstime.h"

using namespace ns3;

class CustomDataTag : public Tag {

public:
	CustomDataTag(); 
	// [修改] 构造函数增加 estimatedWaitTime 参数
	CustomDataTag(uint32_t tagType,Time timestamp,uint32_t total_SendToYou,uint32_t now_packetSize,
		uint32_t m_nodeId, uint32_t m_vehicleType, uint32_t AVGRole, double LNDegree, uint32_t managedNodeCounts,
    		Vector speed, double accel, Vector pos, double mov_angle, double throughout, double estimatedWaitTime);

	virtual ~CustomDataTag();

	static TypeId GetTypeId(void);
	virtual TypeId GetInstanceTypeId(void) const;
	virtual uint32_t GetSerializedSize(void) const;
	virtual void Serialize (TagBuffer i) const;
	virtual void Deserialize (TagBuffer i);
	virtual void Print (std::ostream & os) const;

// public attributes:

	uint32_t tagType; 
	Time timestamp; 
    uint32_t total_SendToYou; 
	uint32_t now_packetSize; 

	uint32_t m_nodeId; 
	uint32_t m_vehicleType; 
	uint32_t AVGRole; 
	double LNDegree;  
	uint32_t managedNodeCounts; 

    Vector speed; 
    double accel; 
    Vector pos;   
    double mov_angle; 
    double throughout; 

    // [新增] 本节点的预计排队时间 (秒)
    // 放入Tag中广播给邻居
    double estimatedWaitTime;
};

#endif
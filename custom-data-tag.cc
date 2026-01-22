#include "custom-data-tag.h"
#include "ns3/log.h"
#include "ns3/simulator.h"

NS_LOG_COMPONENT_DEFINE("CustomDataTag");
NS_OBJECT_ENSURE_REGISTERED (CustomDataTag);

CustomDataTag::CustomDataTag() {
    estimatedWaitTime = 0.0;
}

// [修改] 构造函数实现
CustomDataTag::CustomDataTag(uint32_t tagType1,Time timestamp1,uint32_t total_SendToYou1,uint32_t now_packetSize1,
		uint32_t m_nodeId1, uint32_t m_vehicleType1, uint32_t AVGRole1, double LNDegree1, uint32_t managedNodeCounts1,
    		Vector speed1, double accel1, Vector pos1, double mov_angle1, double throughout1, double estimatedWaitTime1)
{
	tagType = tagType1;
	timestamp = timestamp1;
	total_SendToYou = total_SendToYou1;
	now_packetSize = now_packetSize1;
	m_nodeId = m_nodeId1;
	m_vehicleType = m_vehicleType1;
	AVGRole = AVGRole1;
	LNDegree = LNDegree1;
	managedNodeCounts = managedNodeCounts1;
	speed = speed1;
	accel = accel1;
	pos = pos1;
	mov_angle = mov_angle1;
	throughout = throughout1;
    estimatedWaitTime = estimatedWaitTime1; // [新增]
}

CustomDataTag::~CustomDataTag() {
}

TypeId CustomDataTag::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::CustomDataTag")
    .SetParent<Tag> ()
    .AddConstructor<CustomDataTag> ();
  return tid;
}

TypeId CustomDataTag::GetInstanceTypeId (void) const
{
  return CustomDataTag::GetTypeId ();
}

uint32_t CustomDataTag::GetSerializedSize (void) const
{
	// 原有大小 + double的大小
	return sizeof(uint32_t) + sizeof (ns3::Time) + sizeof(uint32_t) + sizeof(uint32_t)
				+ sizeof(uint32_t) + sizeof (uint32_t) + sizeof(uint32_t) + sizeof(double) + sizeof(uint32_t)
					+ sizeof(ns3::Vector) + sizeof (double) + sizeof(ns3::Vector) + sizeof(double)
						+ sizeof(double) + sizeof(double); // [新增]
}

void CustomDataTag::Serialize (TagBuffer i) const
{
	i.WriteU32(tagType);
	i.WriteDouble(timestamp.GetDouble());
	i.WriteU32(total_SendToYou);
	i.WriteU32(now_packetSize);

	i.WriteU32(m_nodeId);
	i.WriteU32(m_vehicleType);
	i.WriteU32(AVGRole);
	i.WriteDouble(LNDegree);
	i.WriteU32(managedNodeCounts);

	i.WriteDouble(speed.x);
	i.WriteDouble(speed.y);
	i.WriteDouble(speed.z);
	i.WriteDouble(accel);
	i.WriteDouble(pos.x);
	i.WriteDouble(pos.y);
	i.WriteDouble(pos.z);
	i.WriteDouble(mov_angle);

	i.WriteDouble(throughout);
    i.WriteDouble(estimatedWaitTime); // [新增]
}

void CustomDataTag::Deserialize (TagBuffer i)
{
	tagType = i.ReadU32();
	timestamp =  Time::FromDouble (i.ReadDouble(), Time::NS);
	total_SendToYou = i.ReadU32();
	now_packetSize = i.ReadU32();

	m_nodeId = i.ReadU32();
	m_vehicleType = i.ReadU32();
	AVGRole = i.ReadU32();
	LNDegree = i.ReadDouble();
	managedNodeCounts = i.ReadU32();

	speed.x = i.ReadDouble();
	speed.y = i.ReadDouble();
	speed.z = i.ReadDouble();
	accel = i.ReadDouble();
	pos.x = i.ReadDouble();
	pos.y = i.ReadDouble();
	pos.z = i.ReadDouble();
	mov_angle = i.ReadDouble();

	throughout = i.ReadDouble();
    estimatedWaitTime = i.ReadDouble(); // [新增]
}

void CustomDataTag::Print (std::ostream &os) const{}
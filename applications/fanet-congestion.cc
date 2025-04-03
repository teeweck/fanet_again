#include "fanet-congestion.h"

#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-packet-processor.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("CongestionManager");

    TypeId CongestionManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("CongestionManager")
            .SetParent<ns3::Object>()
            .AddConstructor<CongestionManager>();
        return tid;
    }

    CongestionManager::CongestionManager()
        : m_mac(nullptr), m_isCongested(false), m_congestionTreshold(std::numeric_limits<uint32_t>::max())
    {

    }

    CongestionManager::~CongestionManager()
    {

    }

    void CongestionManager::Setup(Ptr<TdmaWifiMac> mac, size_t congestionThreshold)
    {
        m_mac = mac;
        m_isCongested = false;
        m_congestionTreshold = congestionThreshold;
    }

    void CongestionManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        Ipv4Address senderIp;
        if (header->GetIsBroadcast())
        {
            if (!header->GetIsBroadcastForwarding())
                senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();
            else senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received congestion request from Node " << header->GetNodeId());

        Simulator::ScheduleNow(&CongestionManager::SendResponse, this, app, header->GetNodeId(), senderIp);

        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void CongestionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        
    }

    void CongestionManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(REQUEST, CONGESTION, destAddress);

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);
        
        if (sentBytes > 0)
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                << app->GetNode()->GetId() << " sent Congestion request to Node " << nodeId);
        }
        else
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                << app->GetNode()->GetId() << " failed to send Congestion request to Node " << nodeId);            
        }
    }

    void CongestionManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        
        FANETHeader header = app->CreateHeader(RESPONSE, CONGESTION, destAddress);

        bool results = isCongested(app->packetProcessor);
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &results, sizeof(bool));
        packet->AddHeader(header);
        
        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        if (sentBytes > 0)
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                << app->GetNode()->GetId() << " sent Congestion Response to Node " << nodeId);
        }
        else
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                << app->GetNode()->GetId() << " failed to send Congestion Response to Node " << nodeId);            
        }
    }

    bool CongestionManager::isCongested(FANETPacketProcessor packetProcessor)
    {
        NS_LOG_UNCOND(packetProcessor.GetAddressQueue().size());
        NS_LOG_UNCOND(m_mac->GetQueueSize());
        return m_mac->GetQueueSize() > m_congestionTreshold || packetProcessor.GetAddressQueue().size() > m_congestionTreshold;
    }
}
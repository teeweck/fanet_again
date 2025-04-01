#include "fanet-congestion.h"

#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"

namespace ns3
{
    TypeId CongestionManager::GetTypeId()
    {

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

    }

    void CongestionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

    }

    void CongestionManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header;
        header.SetType(REQUEST);
        header.SetService(CONGESTION);
        if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        header.SetNodeId(app->GetNode()->GetId());
        if (destAddress.IsBroadcast()) {
            header.SetIsBroadcast(true);
            Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
            header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
            if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        }

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);
        
    }

    void CongestionManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {

    }

    bool CongestionManager::isCongested()
    {
        return m_mac->GetQueueSize() > m_congestionTreshold;
    }
}
#include "fanet-congestion.h"

#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"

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

    void CongestionManager::Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, Ptr<TdmaWifiMac> mac, size_t congestionThreshold, double timeout, uint32_t maxRetries)
    {
        m_mac = mac;
        m_isCongested = false;
        m_congestionTreshold = congestionThreshold;
        //m_congestionStatus.assign(nNodes, false);

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
    }

    void CongestionManager::StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &CongestionManager::SendRequest, this, app, nodeId, destAddress);
    }

    void CongestionManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        Ipv4Address senderIp;
        if (header->GetIsBroadcast())
        {
            // if (!header->GetIsBroadcastForwarding())
            //     senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();
            // else senderIp = header->GetBroadCastFrom();

            senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();

        CongestionRequestType reqType;
        packet->CopyData(reinterpret_cast<uint8_t*>(&reqType), sizeof(CongestionRequestType));

        if (reqType == CONGESTION_STATUS)
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " received congestion request from Node " << header->GetNodeId());
        else if (reqType == NETWORK_CONGESTION_STATUS)
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " received network congestion request from Node " << header->GetNodeId());
        else 
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " received erronous congestion request from Node " << header->GetNodeId());
            return;
        }

        Simulator::ScheduleNow(&CongestionManager::SendResponse, this, app, header->GetNodeId(), senderIp, reqType);

        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void CongestionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        CongestionData congestionStatus;
        packet->CopyData(reinterpret_cast<uint8_t*>(&congestionStatus), sizeof(congestionStatus));

        //m_congestionStatus[header->GetNodeId()] = congestionStatus;   

        app->netStatManager->m_networkStatisticInfo->StoreCongestionStatus(header->GetNodeId(), congestionStatus.isCongested, congestionStatus.lastUpdated);

        if (m_timeoutEvent[header->GetNodeId()].eventId.IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()].eventId);
            m_timeoutEvent[header->GetNodeId()].reqType = REQUEST_COMPLETED;
            m_retryCount[header->GetNodeId()] = 0;
        }

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received congestion response from Node " << header->GetNodeId()
            << " with congestion status: " << (congestionStatus.isCongested ? "Congested" : "Not Congested"));
    }

    void CongestionManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, CongestionRequestType reqType)
    {
        if (reqType == REQUEST_COMPLETED || reqType == REQUEST_FAILED)
        {
            NS_LOG_ERROR("Congestion request have already been completed/failed.");
            return;
        }

        FANETHeader header = app->CreateHeader(REQUEST, CONGESTION, destAddress);

        Ptr<Packet> packet = Create<Packet>(&reqType, sizeof(CongestionRequestType));
        packet->AddHeader(header);

        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i].eventId = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), destAddress);
                m_timeoutEvent[i].reqType = reqType;
            }
        }
        else if (FANETAddressHelper::IsClusterBroadcast(destAddress))
        {
            Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app);
            if (clusterNodeApp)
            {
                NodeContainer cluster = m_fanet->clusters[clusterNodeApp->GetClusterIndex()];
                for (uint32_t i = 0; i < cluster.GetN(); i++)
                {
                    if (app->GetNode()->GetId() == cluster.Get(i)->GetId()) continue;

                    m_timeoutEvent[cluster.Get(i)->GetId()].eventId = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), destAddress);
                    m_timeoutEvent[cluster.Get(i)->GetId()].reqType = reqType;
                }
            }
        }
        else
        {
            m_timeoutEvent[nodeId].eventId = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, nodeId, destAddress);
            m_timeoutEvent[nodeId].reqType = reqType;
        }
            
        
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

    void CongestionManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, CongestionRequestType reqType)
    {
        
        FANETHeader header = app->CreateHeader(RESPONSE, CONGESTION, destAddress);

        CongestionData results = CongestionData{ .isCongested = isCongested(app->packetProcessor), .lastUpdated = Simulator::Now().GetSeconds()};
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &results, sizeof(CongestionData));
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

    bool CongestionManager::isCongested(Ptr<FANETPacketProcessor> packetProcessor)
    {
        return m_mac->GetQueueSize() > m_congestionTreshold || packetProcessor->GetAddressQueue().size() > m_congestionTreshold;
    }

    void CongestionManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for congestion response from Node " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, destAddress, m_timeoutEvent[nodeId].reqType);
            FANETByteTracker::timeoutCount++;
        }
        else
        {
            m_timeoutEvent[nodeId].reqType = REQUEST_FAILED;
            NS_LOG_ERROR("Max retries reached for Node " << nodeId << ". Giving up.");
        }
    }


}
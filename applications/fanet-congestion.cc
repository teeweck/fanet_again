#include "fanet-congestion.h"

#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/gdt-app.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("CongestionManager");

    CongestionStatusTracker CongestionManager::m_congestionStatusTracker;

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

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
    }

    void CongestionManager::QueryNodeCongestionStatus(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &CongestionManager::SendRequest, this, app, nodeId, destAddress);
    }

    void CongestionManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        Ipv4Address senderIp;
        if (header->GetIsBroadcast())
        {
            senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received congestion request from Node " << header->GetNodeId());

        // Send the response packet
        Simulator::ScheduleNow(&CongestionManager::SendResponse, this, app, header->GetNodeId(), senderIp);

        FANETCommunication::HandleNetworkBroadcast(app, header, packet);
    }

    void CongestionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        CongestionData data;
        packet->CopyData((uint8_t*) &data, sizeof(CongestionData));
   
        // Store the received congestion status and add it to the tracker
        app->netStatManager->m_networkStatisticInfo->StoreNetworkCongestionStatus(header->GetNodeId(), data);
        m_congestionStatusTracker.RecordStatus(data.isCongested);
        
        // Store own congestion status as well
        app->netStatManager->m_networkStatisticInfo->StoreNetworkCongestionStatus(app->GetNode()->GetId(), CongestionData{.isCongested = isCongested(app->packetProcessor), .lastUpdated = Simulator::Now().GetSeconds()});

        // Check if timeout event for the dest node request is still running if it is cancel it
        if (m_timeoutEvent[header->GetNodeId()].IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()]);
            // reset the retry count for that dest node for future requests
            m_retryCount[header->GetNodeId()] = 0;
        }

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received congestion response from Node " << header->GetNodeId()
            << " with congestion status: " << (data.isCongested ? "Congested" : "Not Congested"));
    }

    void CongestionManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(REQUEST, CONGESTION_QUERY, destAddress);

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        // To handle when the GDT wants to query its cluster heads
        if (nodeId == 0 && destAddress == Ipv4Address("0.0.0.0"))
        {
            Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);
            gdtApp->SendPacketToClusterHeads(packet);
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, GDT Node " 
                << app->GetNode()->GetId() << " sent Congestion request to Cluster Heads");

            for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
            {
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i]));
            }
            return;
        }

        // Send the query
        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        // Handle the Scheduling of timeouts for the different cases
        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId());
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
                    // Skip itself
                    if (app->GetNode()->GetId() == cluster.Get(i)->GetId()) continue;
                    m_timeoutEvent[cluster.Get(i)->GetId()] = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, cluster.Get(i)->GetId());
                }
            }
        }
        else
            m_timeoutEvent[nodeId] = Simulator::Schedule(Seconds(m_timeout), &CongestionManager::HandleTimeout, this, app, nodeId);
        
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
        
        FANETHeader header = app->CreateHeader(RESPONSE, CONGESTION_QUERY, destAddress);

        // Get the congestion status and store own congestion status
        bool results = isCongested(app->packetProcessor);
        double time = Simulator::Now().GetSeconds();
        app->netStatManager->m_networkStatisticInfo->StoreCongestionStatus(results, time);
        
        // Sending the Congestion Status
        CongestionData data = app->netStatManager->m_networkStatisticInfo->GetCongestionSatus();
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &data, sizeof(CongestionData));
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

    void CongestionManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for congestion response from Node " << app->GetNode()->GetId() << " to "<< nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, FANETAddressHelper::GetIpv4FromNodeId(nodeId));
            FANETByteTracker::CongestionQueryReqTimeouts++;
        }
        else
        {
            NS_LOG_ERROR("Max retries for congestion request reached for Node " << app->GetNode()->GetId() << " to " << nodeId << ". Giving up.");
        }
    }
}
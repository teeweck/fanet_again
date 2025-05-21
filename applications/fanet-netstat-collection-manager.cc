#include "fanet-netstat-collection-manager.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("NetstatCollectionManager");

    TypeId NetstatCollectionManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("NetstatCollectionManager")
            .SetParent<ns3::Object>()
            .AddConstructor<NetstatCollectionManager>()
            .AddAttribute(  "timeout",
                            "Amount of time to wait after a request is made, before resending the request",
                            DoubleValue(7.0),
                            MakeDoubleAccessor(&NetstatCollectionManager::m_timeout),
                            MakeDoubleChecker<double>())
            .AddAttribute(  "maxRetries",
                            "Max number of times to resend a request, before giving up",
                            UintegerValue(3),
                            MakeUintegerAccessor(&NetstatCollectionManager::m_maxRetries),
                            MakeUintegerChecker<uint32_t>())
            .AddAttribute(  "waitTime",
                "Amount of time to wait before sending the collated network statistic to gdt",
                DoubleValue(7.0),
                MakeDoubleAccessor(&NetstatCollectionManager::m_waitTime),
                MakeDoubleChecker<double>());

        return tid;
    }

    NetstatCollectionManager::NetstatCollectionManager()
    {

    }

    NetstatCollectionManager::~NetstatCollectionManager()
    {

    }

    void NetstatCollectionManager::Setup(double timeout, uint32_t maxRetries, double waitTime)
    {
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_waitTime = waitTime;
    }

    void NetstatCollectionManager::StartGatherNetstat(double startTime, double interval)
    {
        Simulator::Schedule(Seconds(startTime), &NetstatCollectionManager::GatherNetstat, this, interval);
    }

    void NetstatCollectionManager::GatherNetstat(double interval)
    {
        SendRequest();
        Simulator::Schedule(Seconds(interval), &NetstatCollectionManager::GatherNetstat, this, interval);
    }

    void NetstatCollectionManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId()
            << " received Netstat Collection request from GDT");

        Simulator::Schedule(Seconds(0.0), &NetworkStatisticManager::QueryNetStat, app->netStatManager);
        // Time to wait for the querying of netstat before sending the currently collated response
        // Note that setting the value too low results in some data being incomplete
        Simulator::Schedule(Seconds(m_waitTime), &NetstatCollectionManager::SendResponse, this);
    }

    void NetstatCollectionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, GDT received Netstat Collection response from node " << header->GetNodeId());

        std::string netstatStr;
        uint32_t packetSize = packet->GetSize();
        netstatStr.resize(packetSize);
        packet->CopyData(reinterpret_cast<uint8_t*>(&netstatStr[0]), packetSize); 

        json parsed;
        if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
        {
            std::string decompressedNetstat = FANETCommunication::DecompressString(netstatStr);
            parsed = json::parse(decompressedNetstat);
        }
        else
            parsed = json::parse(netstatStr);

        // Storing of all collated netstat data from the cluster head into the network wide info storage
        Ptr<NetworkStatisticInfo> netstatInfo = app->netStatManager->m_networkStatisticInfo;
        netstatInfo->LoadNetworkStatisticJson(parsed);
        
        // Storing own netstat into the network wide info storage
        bool status = app->netStatManager->m_congestionManager->isCongested(app->packetProcessor);
        netstatInfo->StoreCongestionStatus(status, Simulator::Now().GetSeconds());
        netstatInfo->StoreNetworkCongestionStatus(0, netstatInfo->GetOwnCongestionStatus());
        netstatInfo->StoreNetworkLatency(0, netstatInfo->GetOwnLatency());
        netstatInfo->StoreNetworkRSSI(0, netstatInfo->GetOwnRSSI());
        netstatInfo->StoreNetworkTxPLR(0, netstatInfo->GetOwnTxPLR());


        // Cancel the timeout event
        EventId event = m_timeoutEvent[header->GetNodeId()].timeoutEvent;     
        if (event.IsRunning())
            Simulator::Cancel(event);
        m_timeoutEvent.erase(header->GetNodeId());
    }

    void NetstatCollectionManager::SendRequest()
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(GetObject<Node>()->GetApplication(0));
        FANETHeader header = app->CreateHeader(PacketType::REQUEST, ServiceType::NETSTAT_QUERY, Ipv4Address("0.0.0.0"));
        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        // Send the Query request to all the cluster heads
        Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);
        gdtApp->SendPacketToClusterHeads(packet);

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, GDT sent netstat query request to cluster heads");

        // Setting up the timeout event for the cluster heads
        for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
        {
            uint32_t nodeId = FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i]);
            m_timeoutEvent[nodeId] = RequestEvent {
                .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &NetstatCollectionManager::HandleTimeout, this, nodeId),
                .type = RequestType::NETSTAT_QUERY,
                .status = RequestStatus::IN_PROGRESS,
                .retryCount = 0
            };
        }
    }

    void NetstatCollectionManager::ResendRequest(uint32_t nodeId)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(GetObject<Node>()->GetApplication(0));
        FANETHeader header = app->CreateHeader(PacketType::REQUEST, ServiceType::NETSTAT_QUERY, Ipv4Address("0.0.0.0"));
        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        FANETCommunication::SendPacket(app, packet, FANETAddressHelper::GetIpv4FromNodeId(nodeId));        
    }

    void NetstatCollectionManager::SendResponse()
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(GetObject<Node>()->GetApplication(0));
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app))
        {
            FANETHeader header = app->CreateHeader(PacketType::RESPONSE, ServiceType::NETSTAT_QUERY, clusterNodeApp->GetGdtIp());
            std::string netstat = app->netStatManager->m_networkStatisticInfo->GetNetworkStatisticJsonStr();
            Ptr<Packet> packet;

            if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
            {
                std::string compressedNetstat = FANETCommunication::CompressString(netstat);
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(compressedNetstat.data()), compressedNetstat.size());
            }
            else
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(netstat.data()), netstat.size());
            packet->AddHeader(header);

            FANETCommunication::SendPacket(app, packet, clusterNodeApp->GetGdtIp());

            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
                << "s, Node " << app->GetNode()->GetId() 
                << " sent collated network statistic to GDT");
        }
    }

    void NetstatCollectionManager::HandleTimeout(uint32_t nodeId)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(GetObject<Node>()->GetApplication(0));

        if (m_timeoutEvent[nodeId].retryCount < m_maxRetries)
        {
            m_timeoutEvent[nodeId].retryCount = m_timeoutEvent[nodeId].retryCount + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for netstat query response from Node " << nodeId 
                << ". Retrying (" << m_timeoutEvent[nodeId].retryCount << "/" << m_maxRetries << ")...");

            ResendRequest(nodeId);
            FANETByteTracker::NetstatQueryReqTimeouts++;
        }
        else
        {
            NS_LOG_INFO("Max retries for netstat query request reached for Node " << nodeId << ". Giving up.");
            m_timeoutEvent.erase(nodeId);
        }
    }

}
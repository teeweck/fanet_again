#include "fanet-latency.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/inet-socket-address.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/FANETAddressHelper.h"


namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("LatencyManager");

    TypeId LatencyManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("LatencyManger")
            .SetParent<ns3::Object>()
            .AddConstructor<LatencyManager>();

        return tid;
    }

    LatencyManager::LatencyManager() 
    {
    }

    LatencyManager::~LatencyManager()
    {
        
    }

    void LatencyManager::Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries)
    {
        m_fanet = fanet;

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
    }

    void LatencyManager::MeasureLatencyToNode(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &LatencyManager::SendRequest, this, app, nodeId, destAddress, RequestType::NETSTAT_UPDATE);
    }

    void LatencyManager::QueryNodeLatencyData(double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Ptr<Node> node = GetObject<Node>();
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));

        Simulator::Schedule(Seconds(startTime), &LatencyManager::SendRequest, this, app, nodeId, destAddress, RequestType::NETSTAT_QUERY);
    }

    void LatencyManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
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

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received latency " << (header->GetService() == ServiceType::LATENCY_UPDATE ? "update" : "query")
            << " request from Node " << header->GetNodeId());

        // Sent back the time the packet was sent from the sender node for it to calculate the RTT
        if (header->GetService() == LATENCY_UPDATE)
        {
            double sentTime;
            packet->CopyData(reinterpret_cast<uint8_t*> (&sentTime), sizeof(double));
            Simulator::ScheduleNow(&LatencyManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_UPDATE, sentTime);
        }
        else
            Simulator::ScheduleNow(&LatencyManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_QUERY, 0.0);
       

        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void LatencyManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        if (header->GetService() == ServiceType::LATENCY_UPDATE)
        {

            double rcvTime = Simulator::Now().GetSeconds();

            double sentTime;
            packet->CopyData((uint8_t*) &sentTime, sizeof(double));

            double RTT = CalculateLatency(sentTime, rcvTime);

            app->netStatManager->m_networkStatisticInfo->StoreLatency(header->GetNodeId(), RTT, rcvTime);

            NS_LOG_INFO("At time " << rcvTime
                << "s, Node " << app->GetNode()->GetId() 
                << " received latency update response from Node " << header->GetNodeId()
                << ". RTT = " << RTT);
        }
        else
        {
            std::string latencyString;
            uint32_t packetSize = packet->GetSize();
            latencyString.resize(packetSize);  // Resize string to match the packet size
            packet->CopyData(reinterpret_cast<uint8_t*>(&latencyString[0]), packetSize);

            json parsed = json::parse(latencyString);

            std::map<uint32_t, RTTData> nodeLatency;
            for (const auto& [nodeIdStr, rttData] : parsed.items())
            {
                uint32_t nodeId = static_cast<uint32_t>(std::stoul(nodeIdStr));
                nodeLatency[nodeId] = RTTData{.RTT = rttData["rtt"], .lastUpdated = rttData["lastUpdated"]};
            }
            app->netStatManager->m_networkStatisticInfo->StoreNetworkLatency(header->GetNodeId(), nodeLatency);

            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " received latency query response from Node " << header->GetNodeId());
        }


        if (m_timeoutEvent[header->GetNodeId()].timeoutEvent.IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()].timeoutEvent);
            m_timeoutEvent[header->GetNodeId()].status = RequestStatus::COMPLETED;
            m_retryCount[header->GetNodeId()] = 0;
        }
    }

    void LatencyManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type)
    {
        FANETHeader header;
        Ptr<Packet> packet;
        if (type == RequestType::NETSTAT_UPDATE)
        {
            header = app->CreateHeader(REQUEST, LATENCY_UPDATE, destAddress);
            double sendTime = Simulator::Now().GetSeconds();
            packet = Create<Packet>((uint8_t*) &sendTime, sizeof(sendTime));
            NS_LOG_INFO("At time " << sendTime << "s, Node " 
                << app->GetNode()->GetId() << " sent Latency update request to Node " << nodeId);
        }
        else 
        {
            header = app->CreateHeader(REQUEST, LATENCY_QUERY, destAddress);
            packet = Create<Packet>();
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                << app->GetNode()->GetId() << " sent Latency query request to Node " << nodeId);
        }

        packet->AddHeader(header);
        int result = FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i].timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId());
                m_timeoutEvent[i].type = type;
                m_timeoutEvent[i].status = RequestStatus::IN_PROGRESS;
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

                    m_timeoutEvent[cluster.Get(i)->GetId()].timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, cluster.Get(i)->GetId());
                    m_timeoutEvent[cluster.Get(i)->GetId()].type = type;
                    m_timeoutEvent[cluster.Get(i)->GetId()].status = RequestStatus::IN_PROGRESS;
                }
            }
        }
        else
        {
            m_timeoutEvent[nodeId].timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, nodeId);
            m_timeoutEvent[nodeId].type = type;
            m_timeoutEvent[nodeId].status = RequestStatus::IN_PROGRESS;
        }
            
        

    }

    void LatencyManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType req, double sentTime)
    {
        // Send back the response packet with the latency calculated and 
        Ptr<Packet> packet;
        FANETHeader header;
        if (req == RequestType::NETSTAT_UPDATE)
        {
            header = app->CreateHeader(RESPONSE, LATENCY_UPDATE, destAddress);
            packet = Create<Packet>((uint8_t*) &sentTime, sizeof(sentTime));
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " sent latency update response to Node " << nodeId);
        }
        else
        {
            header = app->CreateHeader(RESPONSE, LATENCY_QUERY, destAddress);
            std::string latencyJsonStr = app->netStatManager->m_networkStatisticInfo->GetLatencyJsonStr();
            packet = Create<Packet>(reinterpret_cast<const uint8_t*>(latencyJsonStr.data()),  latencyJsonStr.size());
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " sent latency query response to Node " << nodeId);
        }
             
        packet->AddHeader(header);

        FANETCommunication::SendPacket(app, packet, Ipv4Address::ConvertFrom(destAddress));


    }

    double LatencyManager::CalculateLatency(double sentTime, double rcvTime) { return rcvTime - sentTime; }

    void LatencyManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for latency response from Node " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, FANETAddressHelper::GetIpv4FromNodeId(nodeId), m_timeoutEvent[nodeId].type);
            FANETByteTracker::timeoutCount++;
        }
        else
        {
            m_timeoutEvent[nodeId].status = RequestStatus::FAILED;
            NS_LOG_ERROR("Max retries for latency reached for Node " << app->GetNode()->GetId() << " to " << nodeId << ". Giving up.");
        }
    }
}
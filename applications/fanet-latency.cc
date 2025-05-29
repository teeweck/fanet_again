#include "fanet-latency.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/inet-socket-address.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/fanet-simulation-config.h"


namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("LatencyManager");

    RTTTracker LatencyManager::m_rttTracker;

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
            senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " received latency " << (header->GetService() == ServiceType::LATENCY_UPDATE ? "update" : "query")
            << " request from Node " << header->GetNodeId());

        // Schedule the sending of response
        if (header->GetService() == LATENCY_UPDATE)
        {
            double sentTime;
            packet->CopyData(reinterpret_cast<uint8_t*> (&sentTime), sizeof(double));
            Simulator::ScheduleNow(&LatencyManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_UPDATE, sentTime);
        }
        else
            Simulator::ScheduleNow(&LatencyManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_QUERY, 0.0);
       

        FANETCommunication::HandleNetworkBroadcast(app, header, packet);
    }

    void LatencyManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        if (header->GetService() == ServiceType::LATENCY_UPDATE)
        {

            double rcvTime = Simulator::Now().GetSeconds();

            double sentTime;
            packet->CopyData((uint8_t*) &sentTime, sizeof(double));

            // Calculate store the RTT data
            double RTT = CalculateLatency(sentTime, rcvTime);
            m_rttTracker.RecordRTT(RTT);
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

            // Handle decompression if neccessary
            json parsed;
            if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
            {
                std::string decompressedLatencyString = FANETCommunication::DecompressString(latencyString);
                parsed = json::parse(decompressedLatencyString);
            }
            else 
                parsed = json::parse(latencyString);

            // Store the data obtained from that node
            std::map<uint32_t, RTTData> nodeLatency;
            for (const auto& [nodeIdStr, rttData] : parsed.items())
            {
                uint32_t nodeId = static_cast<uint32_t>(std::stoul(nodeIdStr));
                nodeLatency[nodeId] = RTTData{.RTT = rttData["rtt"], .lastUpdated = rttData["lastUpdated"]};
            }
            app->netStatManager->m_networkStatisticInfo->StoreNetworkLatency(header->GetNodeId(), nodeLatency);
            app->netStatManager->m_networkStatisticInfo->StoreNetworkLatency(app->GetNode()->GetId(), app->netStatManager->m_networkStatisticInfo->GetOwnLatency());

            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << "s, Node " << app->GetNode()->GetId() 
                << " received latency query response from Node " << header->GetNodeId());
        }

        // Cancel the timeout event for that node
        auto &requests = m_timeoutEvent[header->GetNodeId()];
        RequestType type = header->GetService() == ServiceType::LATENCY_UPDATE ? RequestType::NETSTAT_UPDATE : RequestType::NETSTAT_QUERY;
        auto it = std::find_if(requests.begin(), requests.end(), [type](const RequestEvent &event) { return event.type == type; });
        if (it != requests.end())
        {
            if (it->timeoutEvent.IsRunning())
                Simulator::Cancel(it->timeoutEvent);
            
            it->status = RequestStatus::COMPLETED;
            requests.erase(it);
        }
    }

    void LatencyManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type)
    {
        // If request alr in progress skip it
        if (IsRequestInProgress(nodeId, type))
        {
            NS_LOG_INFO("At time, " << Simulator::Now().GetSeconds() 
                                    << ". Request of latency " << (type == RequestType::NETSTAT_UPDATE ? "update" : "query") 
                                    << " to node " << nodeId << " already in progress. Skipping new request.");
            return;
        }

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

        // Handle when GDT wants to send to its cluster heads
        if (nodeId == 0 && destAddress == Ipv4Address("0.0.0.0"))
        {
            Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);
            gdtApp->SendPacketToClusterHeads(packet);
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, GDT Node " 
                << app->GetNode()->GetId() << " sent Latency request to Cluster Heads");

            for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
            {
                uint64_t reqId = GenerateRequestId();
                uint32_t id = FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i]);
                m_timeoutEvent[id].push_back(RequestEvent {
                    .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, id, reqId),
                    .type = type,
                    .status = RequestStatus::IN_PROGRESS,
                    .requestId = reqId
                });
            }
            return;
        }

        int result = FANETCommunication::SendPacket(app, packet, destAddress);
        

        // Setting up the timeout events for the appropriate node base on the destAddress
        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                uint64_t reqId = GenerateRequestId();
                m_timeoutEvent[nodeId].push_back(RequestEvent {
                    .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), reqId),
                    .type = type,
                    .status = RequestStatus::IN_PROGRESS,
                    .requestId = reqId
                });
            }
        }
        else if (FANETAddressHelper::IsClusterBroadcast(destAddress))
        {
            Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app);

            if (type == RequestType::NETSTAT_UPDATE && clusterNodeApp->chPromoManager.GetCHStatus())
            {
                FANETCommunication::SendPacket(app, packet, clusterNodeApp->GetGdtIp());
            }
            
            if (clusterNodeApp)
            {
                NodeContainer cluster = m_fanet->clusters[clusterNodeApp->GetClusterIndex()];
                for (uint32_t i = 0; i < cluster.GetN(); i++)
                {
                    if (app->GetNode()->GetId() == cluster.Get(i)->GetId()) continue;

                    uint64_t reqId = GenerateRequestId();
                    m_timeoutEvent[cluster.Get(i)->GetId()].push_back(RequestEvent {
                        .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), reqId),
                        .type = type,
                        .status = RequestStatus::IN_PROGRESS,
                        .requestId = reqId
                    });
                }
            }
        }
        else
        {
            uint64_t reqId = GenerateRequestId();
            m_timeoutEvent[nodeId].push_back(RequestEvent {
                .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, nodeId, reqId),
                .type = type,
                .status = RequestStatus::IN_PROGRESS,
                .requestId = reqId
            });
        }
    }

    void LatencyManager::ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it)
    {
        FANETHeader header;
        Ptr<Packet> packet;
        if (it->type == RequestType::NETSTAT_UPDATE)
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

        // Schedule a new timeout event for the request
        it->timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, nodeId, it->requestId);
    }

    void LatencyManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType req, double sentTime)
    {
        Ptr<Packet> packet;
        FANETHeader header;
        if (req == RequestType::NETSTAT_UPDATE)
        {
            header = app->CreateHeader(RESPONSE, LATENCY_UPDATE, destAddress);
            packet = Create<Packet>((uint8_t*) &sentTime, sizeof(sentTime));
        }
        else
        {
            header = app->CreateHeader(RESPONSE, LATENCY_QUERY, destAddress);
            std::string latencyJsonStr = app->netStatManager->m_networkStatisticInfo->GetLatencyJsonStr();
            if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
            {
                std::string compressedLatencyJsonStr = FANETCommunication::CompressString(latencyJsonStr);
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(compressedLatencyJsonStr.data()),  compressedLatencyJsonStr.size());

            }
            else 
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(latencyJsonStr.data()),  latencyJsonStr.size());
        }
             
        packet->AddHeader(header);

        FANETCommunication::SendPacket(app, packet, Ipv4Address::ConvertFrom(destAddress));
        

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent latency " << (req == RequestType::NETSTAT_UPDATE ? "update" : "query") 
            << " response to Node " << nodeId);
    }

    double LatencyManager::CalculateLatency(double sentTime, double rcvTime) { return rcvTime - sentTime; }

    void LatencyManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, uint64_t reqId)
    {
        auto &requests = m_timeoutEvent[nodeId];
        auto it = std::find_if(requests.begin(), requests.end(), [reqId](const RequestEvent& event){ return event.requestId == reqId; });

        if (it != requests.end())
        {
            if (it->retryCount < m_maxRetries)
            {
                it->retryCount++;
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for latency response from Node " << nodeId 
                            << ". Retrying (" << it->retryCount << "/" << m_maxRetries << ")...");

                ResendRequest(app, nodeId, FANETAddressHelper::GetIpv4FromNodeId(nodeId), it);
 
                if (it->type == RequestType::NETSTAT_UPDATE)
                    FANETByteTracker::LatencyUpdateReqTimeouts++;
                else
                    FANETByteTracker::LatencyQueryReqTimeouts++;
            }
            else 
            {
                it->status = RequestStatus::FAILED;
                NS_LOG_ERROR("Max retries for latency reached for Node " << app->GetNode()->GetId() << " to " << nodeId << ". Giving up.");
                requests.erase(it);
            }
        }
    }

    uint64_t LatencyManager::GenerateRequestId()
    {
        return ++curRequestId;
    }

    bool LatencyManager::IsRequestInProgress(uint32_t nodeId, RequestType type)
    {
        auto it = m_timeoutEvent.find(nodeId);

        if (it == m_timeoutEvent.end())
            return false;

        const auto& requestList = it->second;
        for (const auto& request : requestList)
        {
            if (request.type == type && request.status == RequestStatus::IN_PROGRESS)
            {
                return true;
            }
        }

        return false;
    }

}
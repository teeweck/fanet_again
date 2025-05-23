#include "ns3/fanet-plr.h"
#include "fanet-application.h"
#include "ns3/fanet-communication.h"
#include "ns3/simulator.h"
#include <cstring>
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/fanet-simulation-config.h"

// Current most of the methods in this manager has alot of lines might want to break it into small methods in the future
namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("PLRManager");

    PLRTracker PLRManager::m_plrTracker;

    TypeId PLRManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("PLRManager")
            .SetParent<ns3::Object>()
            .AddConstructor<PLRManager>();

        return tid;
    }

    PLRManager::PLRManager()
    {

    }

    PLRManager::~PLRManager()
    {

    }

    void PLRManager::Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries)
    {
        m_sequenceNumberPLR.assign(nNodes, 0);
        m_expectedSeqPLR.assign(nNodes, 0);
        m_receivedPacketsPLR.assign(nNodes, 0);
        m_lostPacketsPLR.assign(nNodes, 0);
        m_packetsSentPLR.assign(nNodes, 0);
        m_seqNumRcv.resize(nNodes);

        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
    }

    void PLRManager::StartPLRTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval)
    {
        Simulator::Schedule(Seconds(startTime), &PLRManager::SendData, this, app, nodeId, destAddress, pktsToSend, interval);
    }

    void PLRManager::QueryNodePLRData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &PLRManager::SendRequest, this, app, nodeId, destAddress, RequestType::NETSTAT_QUERY);
    }

    void PLRManager::HandleData(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;
        //if (HasReceivedNetworkBroadcast(app, header)) return;

        uint32_t seqNum;
        packet->CopyData((uint8_t*) &seqNum, sizeof(uint32_t));

        uint32_t nodeId = header->GetNodeId();

        // handling for correct sequence of plr packets
        if (seqNum >= m_expectedSeqPLR[nodeId])
        {
            m_lostPacketsPLR[nodeId] += (seqNum - m_expectedSeqPLR[nodeId]);
            m_receivedPacketsPLR[nodeId]++;
            m_expectedSeqPLR[nodeId] = seqNum + 1;
            m_seqNumRcv[nodeId].insert(seqNum);
        } 
        // handling for incorrect sequence of plr packets e.g. receive seq 2->3->4->1
        //if this occured, check for the possibility of an out of orther sequence in the test
        // if the sequence number has already been received it indicates a new test has been initiated
        else 
        {
            if (m_seqNumRcv[nodeId].count(seqNum) == 0)
            {
                if (m_lostPacketsPLR[nodeId] != 0)
                    m_lostPacketsPLR[nodeId]--;
                m_receivedPacketsPLR[nodeId]++;
                m_seqNumRcv[nodeId].insert(seqNum);
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s. Node " << app->GetNode()->GetId() << " received out of order seq no. " << seqNum << " from Node " << nodeId);
            }
            else
            {
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s. Node " << app->GetNode()->GetId() << " dectected new PLR test from Node " << nodeId << ". Resetting counters.");
                m_lostPacketsPLR[nodeId] = seqNum == 0 ? 0 : seqNum;  //reset and account for the packets that could have been lost at the start of new test
                m_receivedPacketsPLR[nodeId] = 1;  // Start counting received packets
                m_expectedSeqPLR[nodeId] = seqNum + 1;
                m_seqNumRcv[nodeId].clear();
                m_seqNumRcv[seqNum];
            }
        }
        

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
            << app->GetNode()->GetId() << " received PLR packet from Node " << header->GetNodeId() << " (Seq no. = " << seqNum << ") . Current PLR: " << CalculatePLR(nodeId) * 100 << "%");

        //HandleNetworkBroadcast(app, header, packet, from);
        FANETCommunication::HandleNetworkBroadcast(app, header, packet);
    }

    void PLRManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;
        //if (HasReceivedNetworkBroadcast(app, header)) return;

        Ipv4Address senderIp;
        if (header->GetIsBroadcast())
        {
            senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();
        
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " received PLR " << (header->GetService() == PLR_UPDATE ? "update" : "query") 
            << " request from Node " << header->GetNodeId());
        
        if (header->GetService() == PLR_UPDATE)
        {
            double plr = CalculatePLR(header->GetNodeId());

            // Store the PLR data into its on RxPLR
            app->netStatManager->m_networkStatisticInfo->StoreRxPLR(header->GetNodeId(), plr, Simulator::Now().GetSeconds());
            m_plrTracker.AddPLR(plr);

            // Clear the vectors to prepare for the next test
            m_seqNumRcv[header->GetNodeId()].clear();
            m_expectedSeqPLR[header->GetNodeId()] = 0;
            m_lostPacketsPLR[header->GetNodeId()] = 0;
            m_receivedPacketsPLR[header->GetNodeId()] = 0;
            Simulator::ScheduleNow(&PLRManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_UPDATE);
        }
        else
            Simulator::ScheduleNow(&PLRManager::SendResponse, this, app, header->GetNodeId(), senderIp, RequestType::NETSTAT_QUERY);

        FANETCommunication::HandleNetworkBroadcast(app, header, packet);
    }

    void PLRManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        // PLR Update Handler
        if (header->GetService() == ServiceType::PLR_UPDATE)
        {
            double plr;
            packet->CopyData(reinterpret_cast<uint8_t*>(&plr), sizeof(plr));

            // Reset vectors for next test
            m_packetsSentPLR[header->GetNodeId()] = 0;
            m_sequenceNumberPLR[header->GetNodeId()] = 0;
            
            // Store the txPLR into its own storage
            app->netStatManager->m_networkStatisticInfo->StoreTxPLR(header->GetNodeId(), plr, Simulator::Now().GetSeconds());
        }

        // PLR Query Handler
        else 
        {
            std::string plrString;
            uint32_t packetSize = packet->GetSize();
            plrString.resize(packetSize);
            packet->CopyData(reinterpret_cast<uint8_t*>(&plrString[0]), packetSize);

            json parsed;
            // Handle compression
            if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
            {
                std::string decompressedPlrString = FANETCommunication::DecompressString(plrString);
                parsed = json::parse(decompressedPlrString);
            }
            else
                parsed = json::parse(plrString);

            // Store the received collated PLR data
            std::map<uint32_t, PLRData> nodePLR;
            for (const auto& [nodeIdStr, plrData] : parsed.items())
            {
                uint32_t nodeId = static_cast<uint32_t>(std::stoul(nodeIdStr));
                nodePLR[nodeId] = PLRData{.plr = plrData["plr"], .lastUpdated = plrData["lastUpdated"]};
            }
            // Store in the aggregated TxPLR storage
            app->netStatManager->m_networkStatisticInfo->StoreNetworkTxPLR(header->GetNodeId(), nodePLR);

            // Store own PLR data
            app->netStatManager->m_networkStatisticInfo->StoreNetworkTxPLR(app->GetNode()->GetId(), app->netStatManager->m_networkStatisticInfo->GetOwnTxPLR());
        }

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                    << app->GetNode()->GetId() << " received PLR "
                    << (header->GetService() == PLR_UPDATE ? "update" : "query")
                    << " response from Node " << header->GetNodeId());

        // Cancel timeout request now that the response packet has been received
        auto &requests = m_timeoutEvent[header->GetNodeId()];
        RequestType type = header->GetService() == ServiceType::PLR_UPDATE ? RequestType::NETSTAT_UPDATE : RequestType::NETSTAT_QUERY;
        auto it = std::find_if(requests.begin(), requests.end(), [type](const RequestEvent &event) { return event.type == type; });
        if (it != requests.end())
        {
            if (it->timeoutEvent.IsRunning())
                Simulator::Cancel(it->timeoutEvent);
            
            it->status = RequestStatus::COMPLETED;
            requests.erase(it);
        }
    }

    void PLRManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type)
    {
        // Create Header according to the request type
        FANETHeader header;
        if (type == RequestType::NETSTAT_UPDATE)
        {
            header = app->CreateHeader(REQUEST, PLR_UPDATE, destAddress);
            m_packetsSentPLR[app->GetNode()->GetId()] = 0;
            m_sequenceNumberPLR[app->GetNode()->GetId()] = 0;
        }
        else 
            header = app->CreateHeader(REQUEST, PLR_QUERY, destAddress);

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        // If GDT wants to send to all its cluster heads
        if (nodeId == 0 && destAddress == Ipv4Address("0.0.0.0"))
        {
            Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);

            // Send the packet to all the cluster head. NOTE: This is a P2P
            gdtApp->SendPacketToClusterHeads(packet);
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, GDT Node " 
                << app->GetNode()->GetId() << " sent PLR " << (type == RequestType::NETSTAT_UPDATE ? "update" : "query") << " request to Cluster Heads");

            // Set up the timeout event for all the cluster heads
            for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
            {
                uint64_t reqId = GenerateRequestId();
                uint32_t id = FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i]);
                m_timeoutEvent[id].push_back(RequestEvent {
                    .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, id, reqId),
                    .type = type,
                    .status = RequestStatus::IN_PROGRESS,
                    .requestId = reqId
                });
            }
            return;
        }

        FANETCommunication::SendPacket(app, packet, destAddress);

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent PLR " << (type == RequestType::NETSTAT_UPDATE ? "update" : "query")
            << " request to " << nodeId);

        // Set up timeout event accordingly depending on the destAddress
        // if broadcast, set up the timeout even for all the nodes
        // if cluster broadcast set up the timeout even for only the cluster node
        // if p2p, only set it up for that node
        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                uint64_t reqId = GenerateRequestId();
                m_timeoutEvent[nodeId].push_back(RequestEvent {
                    .timeoutEvent = Simulator::Schedule(Seconds(m_timeout),  &PLRManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), reqId),
                    .type = type,
                    .status = RequestStatus::IN_PROGRESS,
                    .requestId = reqId
                });
            }
        }
        else if (FANETAddressHelper::IsClusterBroadcast(destAddress))
        {
            Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app);
            if (clusterNodeApp->chPromoManager.GetCHStatus() && type == RequestType::NETSTAT_UPDATE)
                FANETCommunication::SendPacket(app, packet, clusterNodeApp->GetGdtIp());
        
            if (clusterNodeApp)
            {
                NodeContainer cluster = m_fanet->clusters[clusterNodeApp->GetClusterIndex()];
                for (uint32_t i = 0; i < cluster.GetN(); i++)
                {
                    if (app->GetNode()->GetId() == cluster.Get(i)->GetId()) continue;

                    uint64_t reqId = GenerateRequestId();
                    m_timeoutEvent[cluster.Get(i)->GetId()].push_back(RequestEvent {
                        .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), reqId),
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
                .timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, nodeId, reqId),
                .type = type,
                .status = RequestStatus::IN_PROGRESS,
                .requestId = reqId
            });
        }


    }

    void PLRManager::ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it)
    {
        // Recreate the packet with the correct request type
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

        // Send the packet
        int result = FANETCommunication::SendPacket(app, packet, destAddress);

        // Set up the timeout event for request
        it->timeoutEvent = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, nodeId, it->requestId);
    }

    double PLRManager::CalculatePLR(uint32_t nodeId) {
        uint32_t received = m_receivedPacketsPLR[nodeId];
        uint32_t lost = m_lostPacketsPLR[nodeId];
        uint32_t total = received + lost;

        if (total == 0) {
            return 0.0; 
        }

        return static_cast<double>(lost) / total;
    }

    void PLRManager::SendData(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval)
    {
        // Send the PLR data packet with increment seq no. until pktsToSend is reached
        if (m_packetsSentPLR[nodeId] < pktsToSend)
        {
            FANETHeader header = app->CreateHeader(DATA, PLR, destAddress);

            Ptr<Packet> packet = Create<Packet>((uint8_t*) &m_sequenceNumberPLR[nodeId], sizeof(uint32_t));
            packet->AddHeader(header);

            // For when GDT wants to send to all its cluster heads
            if (nodeId == 0 && destAddress == Ipv4Address("0.0.0.0"))
            {
                Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);
                gdtApp->SendPacketToClusterHeads(packet);
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, GDT Node " 
                    << " sent PLR packet to Cluster Heads (Seq No. = " 
                    << m_sequenceNumberPLR[nodeId] << ")");

                m_sequenceNumberPLR[0]++;
                m_packetsSentPLR[0]++;
                for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
                {
                    m_sequenceNumberPLR[FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i])]++;
                    m_packetsSentPLR[FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i])]++;
                }

                Simulator::Schedule(Seconds(interval), &PLRManager::SendData, this, app, nodeId, destAddress, pktsToSend, interval);
                return;
            }
            
            int bytesSent = FANETCommunication::SendPacket(app, packet, destAddress);

            if (bytesSent > 0)
            {
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                    << app->GetNode()->GetId() << " sent PLR packet to destination (Seq No. = " 
                    << m_sequenceNumberPLR[nodeId] << ") Node " << nodeId);
            }
            else 
            {
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                    << app->GetNode()->GetId() << " failed to send PLR packet to destination (Seq No. = " 
                    << m_sequenceNumberPLR[nodeId] << ") Node " << nodeId);
            }

            // Increment the seq no. for each node depending on dest addr.
            if (destAddress.IsBroadcast())
            {
                for (size_t i = 0; i < m_sequenceNumberPLR.size(); i++)
                {
                    m_sequenceNumberPLR[i]++;
                    m_packetsSentPLR[i]++;
                }
            } 
            else if (FANETAddressHelper::IsClusterBroadcast(destAddress))
            {
                Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app);
                if (clusterNodeApp->chPromoManager.GetCHStatus())
                    FANETCommunication::SendPacket(app, packet, clusterNodeApp->GetGdtIp());
                
                uint32_t clusterId = clusterNodeApp->GetClusterIndex();
                NodeContainer cluster = m_fanet->clusters[clusterId];
                for (uint32_t i = 0; i < cluster.GetN(); i++)
                {
                    // if (app->GetNode()->GetId() == cluster.Get(i)->GetId()){
                    //     continue;
                    // }
                    m_sequenceNumberPLR[cluster.Get(i)->GetId()]++;
                    m_packetsSentPLR[cluster.Get(i)->GetId()]++;
                }
            }
            else 
            {
                m_sequenceNumberPLR[nodeId]++;
                m_packetsSentPLR[nodeId]++;
            } 

            // Schedule the next sending of the data packet
            Simulator::Schedule(Seconds(interval), &PLRManager::SendData, this, app, nodeId, destAddress, pktsToSend, interval);
        } 

        // When all the data packets have been sent for that node
        else 
        {
            // Reset the number of packets that have been sent
            m_packetsSentPLR[nodeId] = 0;
            NS_LOG_DEBUG("All PLR packets have been sent");
            // Send the update request to obtain the TxPLR from this node to the target node
            SendRequest(app, nodeId, destAddress, RequestType::NETSTAT_UPDATE);
        }
    }

    void PLRManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type)
    {
        FANETHeader header;
        Ptr<Packet> packet;

        if (type == RequestType::NETSTAT_UPDATE)
        {
            // Send the updated RxPLR to the node that started test
            header = app->CreateHeader(PacketType::RESPONSE, ServiceType::PLR_UPDATE, destAddress);
            std::map<uint32_t, PLRData> rxPLR = app->netStatManager->m_networkStatisticInfo->GetRxPLR();
            double plr = rxPLR.at(nodeId).plr;
            packet = Create<Packet>(reinterpret_cast<const uint8_t*>(&plr), sizeof(double));
        }
        else
        {
            header = app->CreateHeader(PacketType::RESPONSE, ServiceType::PLR_QUERY, destAddress);
            std::string plrJsonStr = app->netStatManager->m_networkStatisticInfo->GetTxPLRJsonStr();

            // Compress the str if flag is true
            if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
            {
                std::string compressedPlrJsonStr = FANETCommunication::CompressString(plrJsonStr);
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(compressedPlrJsonStr.data()), compressedPlrJsonStr.size());
            }
            else 
                packet = Create<Packet>(reinterpret_cast<const uint8_t*>(plrJsonStr.data()), plrJsonStr.size());
        }
        packet->AddHeader(header);
        FANETCommunication::SendPacket(app, packet, destAddress);

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent PLR " << (type == RequestType::NETSTAT_UPDATE ? "update" : "query") 
            << " response to Node " << nodeId);
    }


    void PLRManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, uint64_t reqId)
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
                    FANETByteTracker::PLRUpdateReqTimeouts++;
                else 
                    FANETByteTracker::PLRQueryReqTimeouts++;
            }
            else 
            {
                it->status = RequestStatus::FAILED;
                NS_LOG_ERROR("Max retries for latency reached for Node " << app->GetNode()->GetId() << " to " << nodeId << ". Giving up.");
                requests.erase(it);
                app->netStatManager->m_networkStatisticInfo->StoreTxPLR(nodeId, 1, Simulator::Now().GetSeconds());
            }
        }
    }

    uint64_t PLRManager::GenerateRequestId()
    {
        return ++curRequestId;
    }

    bool PLRManager::IsRequestInProgress(uint32_t nodeId, RequestType type)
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
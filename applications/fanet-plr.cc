#include "ns3/fanet-plr.h"
#include "fanet-application.h"
#include "ns3/fanet-communication.h"
#include "ns3/simulator.h"
#include <cstring>
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/FANETAddressHelper.h"


namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETPlr");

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
        m_networkPLR.resize(nNodes);

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
    }

    void PLRManager::StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval)
    {
        Simulator::Schedule(Seconds(startTime), &PLRManager::SendData, this, app, nodeId, destAddress, pktsToSend, interval);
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
        //if this occured, it means that the other node has scheduled a new PLR test
        else 
        {
            if (m_seqNumRcv[nodeId].count(seqNum) == 0)
            {
                m_lostPacketsPLR[nodeId]--;
                m_receivedPacketsPLR[nodeId]++;
                m_seqNumRcv[nodeId].insert(seqNum);
                NS_LOG_UNCOND("At time " << Simulator::Now().GetSeconds() << "s. Node " << app->GetNode()->GetId() << " received out of order seq no. " << seqNum << " from Node " << nodeId);
            }
            else
            {
                NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s. Node " << app->GetNode()->GetId() << " dectected new PLR test from Node " << nodeId << ". Resetting counters.");
                m_lostPacketsPLR[nodeId] = seqNum == 0 ? 0 : seqNum;  //reset and account for the packets that could have been lost at the start of new test
                m_receivedPacketsPLR[nodeId] = 1;  // Start counting received packets
                m_expectedSeqPLR[nodeId] = seqNum + 1;
                m_seqNumRcv[nodeId].clear();
            }
        }
        

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
            << app->GetNode()->GetId() << " received PLR packet from Node " << header->GetNodeId() << " (Seq no. = " << seqNum << ") . Current PLR: " << GetPLR(nodeId) * 100 << "%");

        //HandleNetworkBroadcast(app, header, packet, from);
        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void PLRManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;
        //if (HasReceivedNetworkBroadcast(app, header)) return;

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
            << " received PLR request from Node " << header->GetNodeId());
        
        SendResponse(app, header->GetNodeId(), senderIp);

        //HandleNetworkBroadcast(app, header, packet, from);
        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void PLRManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        double plr;
        packet->CopyData(reinterpret_cast<uint8_t*>(&plr), sizeof(plr));

        m_packetsSentPLR[header->GetNodeId()] = 0;
        m_sequenceNumberPLR[header->GetNodeId()] = 0;

        if (m_timeoutEvent[header->GetNodeId()].IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()]);
            m_retryCount[header->GetNodeId()] = 0;
        }

        StorePLR(header->GetNodeId(), plr, Simulator::Now().GetSeconds());

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
            << app->GetNode()->GetId() << " received PLR from Node " << header->GetNodeId() << ". PLR: " << plr * 100.0 << "%");
        
        // NS_LOG_INFO("---- Current PLRData for all nodes ----");
        // for (size_t i = 0; i < m_networkPLR.size(); ++i)
        // {
        //     const PLRData& data = m_networkPLR[i];
        //     NS_LOG_INFO("Node " << i << ": PLR = " << data.plr * 100 << "%, LastUpdated = " << data.lastUpdated << "s");
        // }
        // NS_LOG_INFO("---- End of PLRData ----");
    }

    void PLRManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(REQUEST, PLR, destAddress);
        // FANETHeader header;
        // header.SetType(REQUEST);
        // header.SetService(PLR);
        // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        // header.SetNodeId(app->GetNode()->GetId());
        // if (destAddress.IsBroadcast()) {
        //     header.SetIsBroadcast(true);
        //     Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
        //     header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
        //     if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        // }

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        m_packetsSentPLR[app->GetNode()->GetId()] = 0;
        m_sequenceNumberPLR[app->GetNode()->GetId()] = 0;

        FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), destAddress);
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

                    m_timeoutEvent[cluster.Get(i)->GetId()] = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), destAddress);
                }
            }
        }
        else
            m_timeoutEvent[nodeId] = Simulator::Schedule(Seconds(m_timeout), &PLRManager::HandleTimeout, this, app, nodeId, destAddress);
     

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent PLR request to " << nodeId);
    }

    double PLRManager::GetPLR(uint32_t nodeId) { return (double) m_lostPacketsPLR[nodeId] / (m_receivedPacketsPLR[nodeId] + m_lostPacketsPLR[nodeId]); }

    void PLRManager::SendData(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval)
    {
        if (m_packetsSentPLR[nodeId] < pktsToSend)
        {
            FANETHeader header = app->CreateHeader(DATA, PLR, destAddress);
            // FANETHeader header;
            // header.SetType(DATA);
            // header.SetService(PLR);
            // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
            // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
            // header.SetNodeId(app->GetNode()->GetId());
            // if (destAddress.IsBroadcast()) {
            //     header.SetIsBroadcast(true);
            //     Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
            //     header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
            //     if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
            // }

            Ptr<Packet> packet = Create<Packet>((uint8_t*) &m_sequenceNumberPLR[nodeId], sizeof(uint32_t));
            packet->AddHeader(header);
            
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


            Simulator::Schedule(Seconds(interval), &PLRManager::SendData, this, app, nodeId, destAddress, pktsToSend, interval);
        } 
        else 
        {
            m_packetsSentPLR[nodeId] = 0;
            NS_LOG_DEBUG("All PLR packets have been sent");
            SendRequest(app, nodeId, destAddress);
        }
    }

    void PLRManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(RESPONSE, PLR, destAddress);
        // FANETHeader header;
        // header.SetType(RESPONSE);
        // header.SetService(PLR);
        // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        // header.SetNodeId(app->GetNode()->GetId());

        double plr = GetPLR(nodeId);
        StorePLR(nodeId, plr, Simulator::Now().GetSeconds());
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &plr, sizeof(double));
        packet->AddHeader(header);
        
        FANETCommunication::SendPacket(app, packet, destAddress);
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent PLR response to Node " << nodeId);
    }


    void PLRManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for PLR response from Node " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, destAddress);
            FANETCommunication::timeoutCount++;
        }
        else
        {
            NS_LOG_ERROR("Max retries reached for Node " << nodeId << ". Giving up.");
        }
    }

    void PLRManager::StorePLR(uint32_t nodeId, double PLR, double time)
    {
        m_networkPLR[nodeId].plr = PLR;
        m_networkPLR[nodeId].lastUpdated = time;
    }
}
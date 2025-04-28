#include "fanet-latency.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/inet-socket-address.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/fanet-network-statistic.h"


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
        RTTData dummy;
        dummy.lastUpdated = -9999;
        dummy.RTT = -9999;
        //m_RTT.assign(nNodes, dummy);
        m_fanet = fanet;

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
    }

    void LatencyManager::StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &LatencyManager::SendRequest, this, app, nodeId, destAddress);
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
            << " received latency request from Node " << header->GetNodeId());

        // Sent back the time the packet was sent from the sender node for it to calculate the RTT
        double sentTime;
        packet->CopyData((uint8_t*) &sentTime, sizeof(double));

        Simulator::ScheduleNow(&LatencyManager::SendResponse, this, app, header->GetNodeId(), senderIp, sentTime);

        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void LatencyManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        double rcvTime = Simulator::Now().GetSeconds();

        double sentTime;
        packet->CopyData((uint8_t*) &sentTime, sizeof(double));

        double RTT = CalculateLatency(sentTime, rcvTime);

        app->netStatManager->m_networkStatisticInfo->StoreLatency(header->GetNodeId(), RTT, rcvTime);

        if (m_timeoutEvent[header->GetNodeId()].IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()]);
            m_retryCount[header->GetNodeId()] = 0;
        }
            

        NS_LOG_INFO("At time " << rcvTime
            << "s, Node " << app->GetNode()->GetId() 
            << " received latency response from Node " << header->GetNodeId()
            << ". RTT = " << RTT);
    }

    void LatencyManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {

        FANETHeader header = app->CreateHeader(REQUEST, LATENCY, destAddress);
        // FANETHeader header;
        // header.SetType(REQUEST);
        // header.SetService(LATENCY);
        // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        // header.SetNodeId(app->GetNode()->GetId());
        // if (destAddress.IsBroadcast()) {
        //     header.SetIsBroadcast(true);
        //     Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
        //     header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
        //     if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        // }

        double simTime = Simulator::Now().GetSeconds();
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &simTime, sizeof(double));
        packet->AddHeader(header);

        int result = FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), destAddress);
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

                    m_timeoutEvent[cluster.Get(i)->GetId()] = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), destAddress);
                }
            }
        }
        else
            m_timeoutEvent[nodeId] = Simulator::Schedule(Seconds(m_timeout), &LatencyManager::HandleTimeout, this, app, nodeId, destAddress);
        
        NS_LOG_INFO("At time " << simTime << "s, Node " 
            << app->GetNode()->GetId() << " sent Latency request to Node " << nodeId);
    }

    void LatencyManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, double sentTime)
    {
        // Send back the response packet with the latency calculated and 
        FANETHeader header = app->CreateHeader(RESPONSE, LATENCY, destAddress);
        // FANETHeader header;
        // header.SetType(RESPONSE);
        // header.SetService(LATENCY);
        // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        // header.SetNodeId(app->GetNode()->GetId());
        // if (destAddress.IsBroadcast()) {
        //     header.SetIsBroadcast(true);
        //     Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
        //     header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
        //     if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        // }

        Ptr<Packet> packet = Create<Packet>((uint8_t*) &sentTime, sizeof(double));
        packet->AddHeader(header);

        FANETCommunication::SendPacket(app, packet, Ipv4Address::ConvertFrom(destAddress));

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
            << "s, Node " << app->GetNode()->GetId() 
            << " sent latency response to Node " << nodeId);
    }

    double LatencyManager::CalculateLatency(double sentTime, double rcvTime) { return rcvTime - sentTime; }

    void LatencyManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for latency response from Node " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, destAddress);
            FANETByteTracker::timeoutCount++;
            NS_LOG_UNCOND(FANETByteTracker::timeoutCount);
        }
        else
        {
            NS_LOG_ERROR("Max retries reached for Node " << nodeId << ". Giving up.");
        }
    }
}
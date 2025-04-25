#include "fanet-rssi.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-network-statistic.h"  
#include "ns3/FANETAddressHelper.h"
#include "ns3/FANETHeader.h"
#include "ns3/FANETDeviceHelper.h"
#include "ns3/fanet-network-statistic-info.h"

#include <sstream>   
#include <iomanip>   

namespace ns3
{

    static void RSSITraceForwarder(Ptr<RSSIManager> rssiManager, 
                                    Ptr<const Packet> packet, 
                                    uint16_t channelFreqMhz,
                                    WifiTxVector txVector, 
                                    MpduInfo aMpdu,
                                    SignalNoiseDbm signalNoise,
                                    uint16_t snapshot) 
    {
        double rssi = signalNoise.signal;
        Ptr<Node> receiverNode = rssiManager->GetObject<Node>();
        uint32_t receiverId = receiverNode->GetId();

        

        WifiMacHeader hdr;
        Ptr<Packet> copy = packet->Copy();



        if (copy->PeekHeader(hdr)) {
            if (hdr.IsAck() || hdr.IsCts() || hdr.IsRts()) {
            // Ignore control frames
            return;
        }

            Mac48Address sender = hdr.GetAddr2(); 
            int nodeId = FANETDeviceHelper::GetNodeIdFromMac(sender);

            //NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() <<", Node " << receiverId << " Received packet from: " << nodeId << " with RSSI: " << rssi);
             
            //
            // Forward it to your manager
            //rssiManager->LogMeasuredRSSI(rssi, Simulator::Now().GetSeconds(), sender);

            Ptr<NetworkStatisticInfo> netStatInfo = receiverNode->GetObject<NetworkStatisticInfo>();
            netStatInfo->StoreRSSI(nodeId, rssi, Simulator::Now().GetSeconds());
        }

    }


    NS_LOG_COMPONENT_DEFINE("RSSIManager");

    void RSSIManager::SetupTrace(Ptr<FANETApplication> app)
    {

        Ptr<Node> node = app->GetNode();
        for (uint32_t i = 0; i < node->GetNDevices(); i++)
        {
            Ptr<NetDevice> dev = app->GetNode()->GetDevice(i);
            Ptr<WifiNetDevice> wifiDev = DynamicCast<WifiNetDevice>(dev);
            if (wifiDev)
            {
                Ptr<WifiPhy> phy = wifiDev->GetPhy();
                // Use MakeCallback with the correct signature for the callback
                phy->TraceConnectWithoutContext("MonitorSnifferRx",
                    MakeBoundCallback(&RSSITraceForwarder, this)); // Use member function reference
            }
        }

    }



    TypeId RSSIManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("RSSIManager")
            .SetParent<ns3::Object>()
            .AddConstructor<RSSIManager>();

        return tid;
    }

    RSSIManager::RSSIManager()
        : m_txPower(20.0)
    {

    }

    RSSIManager::~RSSIManager()
    {

    }

    void RSSIManager::Setup(double txPower, uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries)
    {
        m_txPower = txPower;
        m_RSSI.assign(nNodes, -1000);
        m_propModel = CreateObject<FriisPropagationLossModel>();

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_networkRSSI.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
    }

    double RSSIManager::GetRSSI(uint32_t nodeId)
    {
        return m_RSSI[nodeId];
    }

    std::vector<double> RSSIManager::GetAllRSSI() 
    {
        return m_RSSI;
    }

    void RSSIManager::UpdateRSSI(Ptr<Node> targetNode, NodeContainer nodes, double interval, bool isRecursive)
    {
        Ptr<FANETApplication> targetApp = DynamicCast<FANETApplication>(targetNode->GetApplication(0));
        for (uint32_t i = 0; i < nodes.GetN(); i++)
        {
            targetApp->netStatManager->m_rssiManager->m_RSSI[i] = targetNode->GetId() == nodes.Get(i)->GetId() ? 0.0 : CalculateRSSI(targetNode, nodes.Get(i));
        }

        if (isRecursive)
        {
            Simulator::Schedule(Seconds(interval), &RSSIManager::UpdateRSSI, this, targetNode, nodes, interval, isRecursive);
        }
    }

    void RSSIManager::UpdateRSSIV2(uint32_t nodeId, double rssi, double time)
    {

    }

    void RSSIManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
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
            << " received RSSI request from Node " << header->GetNodeId());
        
        SendResponse(app, header->GetNodeId(), senderIp);

        //HandleNetworkBroadcast(app, header, packet, from);
        FANETCommunication::HandleNetworkBroadcast(app, header, packet, from);
    }

    void RSSIManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        // Extract the string from the packet
        std::string rssiString;
        uint32_t packetSize = packet->GetSize();
        rssiString.resize(packetSize);  // Resize string to match the packet size
        packet->CopyData(reinterpret_cast<uint8_t*>(&rssiString[0]), packetSize);


        // Parse the string into individual RSSI values
        std::vector<double> rssiList;
        std::istringstream ss(rssiString);
        std::string rssiValue;
        while (std::getline(ss, rssiValue, ' ')) {
            try {
                // Convert each space-separated value to double
                rssiList.push_back(std::stod(rssiValue));
            } catch (const std::invalid_argument& e) {
                NS_LOG_WARN("Invalid RSSI value received: " << rssiValue);
            }
        }

        //StoreRSSI(header->GetNodeId(), rssiList, Simulator::Now().GetSeconds());

        //m_RSSIStorage[header->GetNodeId()] = rssiList;

        if (m_timeoutEvent[header->GetNodeId()].IsRunning())
        {
            Simulator::Cancel(m_timeoutEvent[header->GetNodeId()]);
            m_retryCount[header->GetNodeId()] = 0;
        }    
        
        // Log the received RSSI values
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " received RSSI from Node " << header->GetNodeId()
            << " : " << rssiString);   

        // for (uint32_t i = 0; i < m_networkRSSI.size(); ++i)
        // {
        //     if (!m_networkRSSI[i].rssi.empty())
        //     {
        //         std::ostringstream oss;
        //         for (double val : m_networkRSSI[i].rssi)
        //         {
        //             oss << val << " ";
        //         }
        //         NS_LOG_INFO("Node " << i << " RSSI values: " << oss.str());
        //     }
        // }

    }

    int RSSIManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(REQUEST, RSSI, destAddress);
        // FANETHeader header;
        // header.SetType(REQUEST);
        // header.SetService(RSSI); 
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

        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId(), destAddress);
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

                    m_timeoutEvent[cluster.Get(i)->GetId()] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, cluster.Get(i)->GetId(), destAddress);
                }
            }
        }
        else
            m_timeoutEvent[nodeId] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, nodeId, destAddress);

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent RSSI request to " << nodeId);
        return sentBytes;
    }

    int RSSIManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(RESPONSE, RSSI, destAddress);
        // FANETHeader header;
        // header.SetType(RESPONSE);
        // header.SetService(RSSI);
        // if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        // else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        // header.SetNodeId(app->GetNode()->GetId());

        // Get RSSI data and convert to a space-separated string with 3 decimal places
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3); // Ensure 3 decimal places

        for (size_t i = 0; i < m_RSSI.size(); ++i) {
            oss << m_RSSI[i];
            if (i != m_RSSI.size() - 1) {
                oss << " ";  // Add space between values
            }
        }
        std::string rssiString = oss.str();

        // Create a packet from the RSSI string
        Ptr<Packet> packet = Create<Packet>((uint8_t*)rssiString.c_str(), rssiString.size());
        packet->AddHeader(header);

        // Send the packet using FANETCommunication
        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        if (sentBytes > 0)
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
                << "s, Node " << app->GetNode()->GetId() 
                << " sent RSSI response to Node " << nodeId);
        }
        
        return sentBytes;
    }

    void RSSIManager::ScheduleRSSIUpdate(Ptr<FANETApplication> app, NodeContainer nodes, double startTime, double interval, bool isRecursive)
    {
        Ptr<Node> targetNode = app->GetNode();
        Simulator::Schedule(Seconds(startTime), &RSSIManager::UpdateRSSI, this, targetNode, nodes, interval, isRecursive);
    }
    
    void RSSIManager::StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &RSSIManager::SendRequest, this, app, nodeId, destAddress);
    }

    double RSSIManager::CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode)
    {
        Ptr<MobilityModel> srcMob = srcNode->GetObject<MobilityModel>();
        Ptr<MobilityModel> targetMob = targetNode->GetObject<MobilityModel>();
        return m_propModel->CalcRxPower(m_txPower, srcMob, targetMob);
    }

    void RSSIManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for RSSI response from Node " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, destAddress);
            FANETByteTracker::timeoutCount++;
        }
        else
        {
            NS_LOG_ERROR("Max retries reached for Node " << nodeId << ". Giving up.");
        }
    }

    // void RSSIManager::StoreRSSI(uint32_t nodeId, std::vector<double> rssi, double time)
    // {
    //     m_networkRSSI[nodeId].rssi = rssi;
    //     m_networkRSSI[nodeId].lastUpdated = time;
    // }

}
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
#include "ns3/fanet-simulation-config.h"

#include <sstream>   
#include <iomanip>   

namespace ns3
{
    RSSITracker RSSIManager::m_rssiTracker;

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
        m_propModel = CreateObject<FriisPropagationLossModel>();

        m_retryCount.assign(nNodes, 0);
        m_timeoutEvent.resize(nNodes);
        m_timeout = timeout;
        m_maxRetries = maxRetries;
        m_fanet = fanet;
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

        if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
        {
            rssiString = FANETCommunication::DecompressString(rssiString);
        }
        json parsed = json::parse(rssiString);

        // Store the received RSSI values obtained from the sender node in the apporiate index
        std::map<uint32_t, RSSIData> nodeRSSI;
        for (const auto& [nodeIdStr, rssiData] : parsed.items())
        {
            uint32_t nodeId = static_cast<uint32_t>(std::stoul(nodeIdStr));
            nodeRSSI[nodeId] = RSSIData{.rssi = rssiData["rssi"], .lastUpdated = rssiData["lastUpdated"]};
            m_rssiTracker.RecordRSSI(rssiData["rssi"]);
        }

        app->netStatManager->m_networkStatisticInfo->StoreNetworkRSSI(header->GetNodeId(), nodeRSSI);
        app->netStatManager->m_networkStatisticInfo->StoreNetworkRSSI(app->GetNode()->GetId(), app->netStatManager->m_networkStatisticInfo->GetOwnRSSI());


        // Parse the string into individual RSSI values
        // std::vector<double> rssiList;
        // std::istringstream ss(rssiString);
        // std::string rssiValue;
        // while (std::getline(ss, rssiValue, ' ')) {
        //     try {
        //         // Convert each space-separated value to double
        //         rssiList.push_back(std::stod(rssiValue));
        //     } catch (const std::invalid_argument& e) {
        //         NS_LOG_WARN("Invalid RSSI value received: " << rssiValue);
        //     }
        // }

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
            << " received RSSI from Node " << header->GetNodeId());
    
   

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
        FANETHeader header = app->CreateHeader(REQUEST, RSSI_QUERY, destAddress);

        Ptr<Packet> packet = Create<Packet>();
        packet->AddHeader(header);

        if (nodeId == 0 && destAddress == Ipv4Address("0.0.0.0"))
        {
            Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app);
            gdtApp->SendPacketToClusterHeads(packet);
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, GDT Node " 
                << app->GetNode()->GetId() << " sent RSSI request to Cluster Heads");

            for (size_t i = 0; i < gdtApp->CHAddresses.size(); i++)
            {
                m_timeoutEvent[FANETAddressHelper::GetNodeIdFromIpv4(gdtApp->CHAddresses[i])];
            }
            return 1;
        }


        int sentBytes = FANETCommunication::SendPacket(app, packet, destAddress);

        if (destAddress.IsBroadcast())
        {
            for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
            {
                if (app->GetNode()->GetId() == m_fanet->allNodes.Get(i)->GetId()) continue;
                m_timeoutEvent[i] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, m_fanet->allNodes.Get(i)->GetId());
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

                    m_timeoutEvent[cluster.Get(i)->GetId()] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, cluster.Get(i)->GetId());
                }
            }
        }
        else
            m_timeoutEvent[nodeId] = Simulator::Schedule(Seconds(m_timeout), &RSSIManager::HandleTimeout, this, app, nodeId);

        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " sent RSSI request to " << nodeId);
        return sentBytes;
    }

    int RSSIManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        FANETHeader header = app->CreateHeader(RESPONSE, RSSI_QUERY, destAddress);

        // Get RSSI data and convert to a space-separated string with 3 decimal places
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3); // Ensure 3 decimal places
        Ptr<NetworkStatisticInfo> netStatInfo = app->netStatManager->m_networkStatisticInfo;
        std::string rssiStr = netStatInfo->GetRSSIJsonStr();

        if (FANETSimulationConfig::GetInstance()->baseConfig.enableCompression)
        {
            rssiStr = FANETCommunication::CompressString(rssiStr);
        }

        // Create a packet from the RSSI string
        Ptr<Packet> packet = Create<Packet>(reinterpret_cast<const uint8_t*>(rssiStr.data()),  rssiStr.size());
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
    
    void RSSIManager::QueryNodeRssiData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress)
    {
        Simulator::Schedule(Seconds(startTime), &RSSIManager::SendRequest, this, app, nodeId, destAddress);
    }

    double RSSIManager::CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode)
    {
        Ptr<MobilityModel> srcMob = srcNode->GetObject<MobilityModel>();
        Ptr<MobilityModel> targetMob = targetNode->GetObject<MobilityModel>();
        return m_propModel->CalcRxPower(m_txPower, srcMob, targetMob);
    }

    void RSSIManager::HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId)
    {
        if (m_retryCount[nodeId] < m_maxRetries)
        {
            m_retryCount[nodeId] = m_retryCount[nodeId] + 1;
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << ", Timeout waiting for RSSI response from Node " << app->GetNode()->GetId() << " to " << nodeId 
                        << ". Retrying (" << m_retryCount[nodeId] << "/" << m_maxRetries << ")...");

            SendRequest(app, nodeId, FANETAddressHelper::GetIpv4FromNodeId(nodeId));
            FANETByteTracker::RSSIQueryReqTimeouts++;
        }
        else
        {
            NS_LOG_ERROR("Max retries for RSSI reached for Node " << app->GetNode()->GetId() << " to " << nodeId << ". Giving up.");
        }
    }
}
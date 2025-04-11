#include "fanet-rssi.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-network-statistic.h"  // or whatever the correct path is


#include <sstream>   
#include <iomanip>   

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("RSSIManager");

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

    void RSSIManager::Setup(double txPower, uint32_t nNodes)
    {
        m_txPower = txPower;
        m_RSSI.assign(nNodes, -1000);
        m_propModel = CreateObject<FriisPropagationLossModel>();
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

        // // Convert RSSI vector to a single string
        // std::ostringstream rssiStream;
        // rssiStream << "RSSI Values: [";
        // for (size_t i = 0; i < targetApp->m_rssiManager->m_RSSI.size(); i++)
        // {
        //     rssiStream << targetApp->m_rssiManager->m_RSSI[i];
        //     if (i < targetApp->m_rssiManager->m_RSSI.size() - 1)
        //     {
        //         rssiStream << ", ";
        //     }
        // }
        // rssiStream << "]";

        // NS_LOG_UNCOND(rssiStream.str());

        if (isRecursive)
        {
            Simulator::Schedule(Seconds(interval), &RSSIManager::UpdateRSSI, this, targetNode, nodes, interval, isRecursive);
        }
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

        // Log the received RSSI values
        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
            << "s, Node " << app->GetNode()->GetId() 
            << " received RSSI from Node " << header->GetNodeId()
            << " : " << rssiString);   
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

}
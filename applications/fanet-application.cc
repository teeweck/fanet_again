#include "fanet-application.h"
#include "ns3/core-module.h"
#include "ns3/log.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3 
{
    NS_LOG_COMPONENT_DEFINE("FANETApplication");

    FANETApplication::FANETApplication()
        : 
        m_socket(nullptr), 
        m_port(8080)
    {
        packetProcessor = CreateObject<FANETPacketProcessor>();
        netStatManager = CreateObject<NetworkStatisticManager>();
    }


    FANETApplication::~FANETApplication(){}

    void FANETApplication::SetPort(uint16_t port) { m_port = port; }

    Ptr<Socket> FANETApplication::GetSocket() { return m_socket; }

    uint16_t FANETApplication::GetPort() { return m_port; }


    void FANETApplication::EnableInfoLog()
    {
        LogComponentEnable("FANETApplication", LOG_LEVEL_INFO);
    }

    void FANETApplication::EnableDebugLog()
    {
        LogComponentEnable("FANETApplication", LOG_LEVEL_DEBUG);
    }

    void FANETApplication::RegisterHandlers()
    {
        netStatManager->RegisterNetStatHandlers(this);           
    }

    void FANETApplication::HandleRead(Ptr<Socket> socket)
    {
        FANETCommunication::ReceivePacket(this, socket);
    }

    void FANETApplication::DoInitialize()
    {
        if (!m_socket)
        {
            // Creation of the socket as well as its parameters.
            FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();

            m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
            InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), config->appConfig.gdtPort);
            m_socket->Bind(local);
            m_socket->SetRecvCallback(MakeCallback(&FANETApplication::HandleRead, this));

            m_socket->SetAttribute("RcvBufSize", UintegerValue(config->appConfig.rcvBufferSize));
            m_socket->SetIpTos(config->appConfig.ipTos);
            m_socket->SetAllowBroadcast(config->appConfig.allowBroadcast);

            // Enable the RSSI manager to start automatically storing the RSSIData calculated when receiving packets
            netStatManager->m_rssiManager->SetupTrace(this);
        }

        Application::DoInitialize();
    }

    FANETHeader FANETApplication::CreateHeader(PacketType type, ServiceType service, Ipv4Address destAddress)
    {
        Ptr<FANETApplication> app = this->GetObject<FANETApplication>();
        FANETHeader header;

        // Set the PacketType and ServiceType as inputed by the user
        header.SetType(type);
        header.SetService(service);

        // Check if this node is a GDT or a drone
        // if GDT set the ClusterId field to 
        if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(GDT_CLUSTER);
        else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());

        // Set the NodeId field with the id of this ndoe
        header.SetNodeId(GetNode()->GetId());

        // If broadcast, set the IsBroadcast field to true and the BroadcastFrom field to the Ipv4Address of this node
        if (destAddress.IsBroadcast()) {
            header.SetIsBroadcast(true);
            Ptr<Ipv4> ipv4 = GetNode()->GetObject<Ipv4>();
            header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());

            // If the node is GDT, set the IsBroadcastForwarding to true
            if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        }

        return header;        
    }
}
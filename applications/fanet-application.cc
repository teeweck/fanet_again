#include "fanet-application.h"
#include "ns3/core-module.h"
#include "ns3/log.h"
#include "ns3/fanet-communication.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"

namespace ns3 
{
    NS_LOG_COMPONENT_DEFINE("FANETApplication");

    FANETApplication::FANETApplication()
        : 
        m_socket(nullptr), 
        m_destAddr(Ipv4Address("0.0.0.0")), 
        m_port(8080)
    {
        packetProcessor = CreateObject<FANETPacketProcessor>();
        m_plrManager = CreateObject<PLRManager>();
        m_latencyManager = CreateObject<LatencyManager>();
        m_rssiManager = CreateObject<RSSIManager>();
        m_congestionManager = CreateObject<CongestionManager>();
    }


    FANETApplication::~FANETApplication(){}

    void FANETApplication::SetDestAddr(Ipv4Address destAddr) { m_destAddr = destAddr; }

    void FANETApplication::SetPort(uint16_t port) { m_port = port; }

    Ptr<Socket> FANETApplication::GetSocket() { return m_socket; }

    Ipv4Address FANETApplication::GetDestAddr() { return m_destAddr; }

    uint16_t FANETApplication::GetPort() { return m_port; }


    void FANETApplication::EnableInfoLog()
    {
        LogComponentEnable("FANETPlr", LOG_LEVEL_INFO);
        LogComponentEnable("FANETApplication", LOG_LEVEL_INFO);
    }

    void FANETApplication::EnableDebugLog()
    {
        LogComponentEnable("FANETPlr", LOG_LEVEL_DEBUG);
        LogComponentEnable("FANETApplication", LOG_LEVEL_DEBUG);
    }

    void FANETApplication::RegisterHandlers()
    {
        packetProcessor->RegisterHandler(serviceHandlers, DATA, PLR, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_plrManager->HandleData(this, header, packet, from); });
        packetProcessor->RegisterHandler(serviceHandlers, REQUEST, PLR, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_plrManager->HandleRequest(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, RESPONSE, PLR, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_plrManager->HandleResponse(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, REQUEST, LATENCY, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_latencyManager->HandleRequest(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, RESPONSE, LATENCY, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_latencyManager->HandleResponse(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, REQUEST, RSSI, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_rssiManager->HandleRequest(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, RESPONSE, RSSI, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_rssiManager->HandleResponse(this, header, packet, from ); });
        packetProcessor->RegisterHandler(serviceHandlers, REQUEST, CONGESTION, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_congestionManager->HandleRequest(this, header, packet, from); });
        packetProcessor->RegisterHandler(serviceHandlers, RESPONSE, CONGESTION, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { m_congestionManager->HandleResponse(this, header, packet, from); });
    }

    void FANETApplication::HandleRead(Ptr<Socket> socket)
    {
        FANETCommunication::ReceivePacket(this, socket);
    }

    void FANETApplication::DoInitialize()
    {
        if (!m_socket)
        {
            m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
            InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), m_port);
            m_socket->Bind(local);
            m_socket->SetAllowBroadcast(true);
            m_socket->SetRecvCallback(MakeCallback(&FANETApplication::HandleRead, this));
            m_socket->SetAttribute("RcvBufSize", UintegerValue(65536));
        }

        Application::DoInitialize();
    }

    FANETHeader FANETApplication::CreateHeader(PacketType type, ServiceType service, Ipv4Address destAddress)
    {
        Ptr<FANETApplication> app = this->GetObject<FANETApplication>();
        FANETHeader header;
        header.SetType(type);
        header.SetService(service);
        if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetClusterId(9999);
        else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header.SetClusterId(clusterNodeApp->GetClusterIndex());
        header.SetNodeId(GetNode()->GetId());
        if (destAddress.IsBroadcast()) {
            header.SetIsBroadcast(true);
            Ptr<Ipv4> ipv4 = GetNode()->GetObject<Ipv4>();
            header.SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
            if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header.SetIsBroadcastForwarding(true);
        }
        return header;        
    }
}
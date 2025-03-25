#include "fanet-latency.h"
#include "cluster-node-app.h"
#include "ns3/fanet-communication.h"


namespace ns3
{
    LatencyManager::LatencyManager()
    {

    }

    LatencyManager::~LatencyManager()
    {
        
    }

    void LatencyManager::Setup(uint32_t nNodes)
    {
        m_receiveLatency.assign(nNodes, 0);
        m_sendLatency.assign(nNodes, 0);
    }

    void LatencyManager::StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval)
    {
        
    }

    void LatencyManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        if (FANETCommunication::HasReceivedNetworkBroadcast(app, header)) return;

        Ipv4Address senderIp;
        if (header->GetIsBroadcast())
        {
            if (!header->GetIsBroadcastForwarding())
                senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();
            else senderIp = header->GetBroadCastFrom();
        }
        else
            senderIp = InetSocketAddress::ConvertFrom(from).GetIpv4();

        double rcvSimTime = Simulator::Now().GetSeconds();

        double sentTime;
        packet->CopyData((uint8_t*) &sentTime, sizeof(double));

        double latency = CalculateLatency(sentTime, rcvSimTime);

        m_receiveLatency[header->GetNodeId()] = latency;

        Ptr<FANETHeader> responseHeader = CreateObject<FANETHeader>();
        responseHeader->SetType(RESPONSE);  
        responseHeader->SetService(LATENCY);
        responseHeader->SetNodeId(app->GetNode()->GetId());
        responseHeader->SetClusterId(header->GetClusterId());
        responseHeader->SetNodeId(app->GetNode()->GetId());

        Ptr<Packet> responsePacket = Create<Packet>();
        responsePacket->AddHeader(*responseHeader);

        double sendTime = Simulator::Now().GetSeconds();
        double responseData[2] = {latency, sendTime};

        // continue from here
        responsePacket->AddAtEnd((uint8_t*) responseData, sizeof(responseData));

        NS_LOG_INFO("At time " << rcvSimTime
            << "s, Node " << app->GetNode()->GetId() 
            << " received PLR request from Node " << header->GetNodeId());
    }

    void LatencyManager::SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {
        Ptr<FANETHeader> header = CreateObject<FANETHeader>();
        header->SetType(REQUEST);
        header->SetService(LATENCY);
        if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header->SetClusterId(9999);
        else if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)) header->SetClusterId(clusterNodeApp->GetClusterIndex());
        header->SetNodeId(app->GetNode()->GetId());
        if (destAddress.IsBroadcast()) {
            header->SetIsBroadcast(true);
            Ptr<Ipv4> ipv4 = app->GetNode()->GetObject<Ipv4>();
            header->SetBroadcastFrom(ipv4->GetAddress(1, 0).GetLocal());
            if (Ptr<GDTApp> gdtapp = DynamicCast<GDTApp>(app)) header->SetIsBroadcastForwarding(true);
        }

        double simTime = Simulator::Now().GetSeconds();
        Ptr<Packet> packet = Create<Packet>((uint8_t*) &simTime, sizeof(double));
        packet->AddHeader(*header);

        FANETCommunication::SendPacket(app, packet, destAddress);
        NS_LOG_INFO("At time " << simTime << "s, Node " 
            << app->GetNode()->GetId() << " sent Latency request to Node " << nodeId);
    }

    void LatencyManager::SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress)
    {

    }

    double LatencyManager::GetLatency(uint32_t nodeId)
    {

    }

    double LatencyManager::CalculateLatency(double sentTime, double rcvTime) { return rcvTime - sentTime; }


}
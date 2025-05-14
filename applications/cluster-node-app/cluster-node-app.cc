#include "cluster-node-app.h"
#include "ns3/fanet-communication.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("ClusterNodeApp");

    ClusterNodeApp::ClusterNodeApp()
        : m_isClusterHead(false),
        m_clusterBaseIP("0.0.0.0")
    {

    }

    ClusterNodeApp::~ClusterNodeApp()
    {
        if (m_socket)
        {
            m_socket->Close();
            m_socket = nullptr;
        }
    }

    void ClusterNodeApp::SetUp(Ipv4Address gdtIp, NodeContainer clusterNodes, Ipv4InterfaceContainer clusterInterfaces, uint16_t port, uint32_t clusterIndex, Ipv4Address clusterBaseIP)
    {
        m_destAddr = gdtIp;
        m_gdtIp = gdtIp;
        m_port = port;
        m_clusterIndex = clusterIndex;
        m_clusterBaseIP = clusterBaseIP;

        // Insert the GDT Info into the address book
        m_addressBook.push_back(ContactableNodesInfo{ .nodeId = 0, .addr = gdtIp });

        // Loop through the provided NodeContainer and Ipv4InterfaceContainer to extract the appropriate ID and Ipv4Address to be inserted into the address book
        for (uint32_t i = 0; i < clusterNodes.GetN(); i++)
        {
            if (GetNode()->GetId() == clusterNodes.Get(i)->GetId()) continue;
            m_addressBook.push_back(ContactableNodesInfo{ .nodeId = clusterNodes.Get(i)->GetId(), .addr = clusterInterfaces.GetAddress(i) });
        }

        chPromoManager.Setup(gdtIp);
    }

    void ClusterNodeApp::StartApplication()
    {

        //NS_LOG_DEBUG("Node " << GetNode()->GetId() << " application to notify gdt that it became clusterhead started");
    }

    void ClusterNodeApp::StopApplication()
    {
        if (m_socket)
        {
            m_socket->Close();
            m_socket = nullptr;
        }
    }

    void ClusterNodeApp::DoInitialize()
    {
        RegisterHandlers();
        // Calls the base class DoInitialize to create the socket as well as other set-ups
        FANETApplication::DoInitialize();
    }

    void ClusterNodeApp::RegisterHandlers() 
    {
        // Calls the base class RegisterHandlers
        FANETApplication::RegisterHandlers();
        // Register the handler for HELLO packet with CH_PROMO service to for proper handling of the packet with this fields when received
        packetProcessor->RegisterHandler(serviceHandlers, HELLO, CH_PROMO, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { chPromoManager.HandleCHPromo(this, header, packet, from); });
    }

    void ClusterNodeApp::EnableInfoLog()
    {
        FANETApplication::EnableInfoLog();
        LogComponentEnable("ClusterNodeApp", LOG_LEVEL_INFO);
    }

    void ClusterNodeApp::EnableDebugLog()
    {
        FANETApplication::EnableDebugLog();
        LogComponentEnable("ClusterNodeApp", LOG_LEVEL_DEBUG);
    }

    uint32_t ClusterNodeApp::GetClusterIndex() { return m_clusterIndex; }

    Ipv4Address ClusterNodeApp::GetClusterBaseIP() { return  m_clusterBaseIP; }

    Ipv4Address ClusterNodeApp::GetClusterBroadcastIP() 
    { 
        // Return the Ipv4Address of the cluster base IP with the last octet set to 255
        // This assumes that the base IP of clusters is X.X.X.0
        return Ipv4Address( m_clusterBaseIP.Get() | 0x000000FF); 
    }

    Ipv4Address ClusterNodeApp::GetGdtIp() { return m_gdtIp; }

    void ClusterNodeApp::PrintAddressBook()
    {
        std::cout << "========== Node " << GetNode()->GetId()
                << " Address Book ==============" << std::endl;

        // Loop through the address book and print out the fields
        for (size_t i = 0; i < m_addressBook.size(); i++)
        {
            std::cout << i << ") " << m_addressBook[i].nodeId << " : " << m_addressBook[i].addr << std::endl;
        }

        std::cout << "=============================================" << std::endl;
    }
}
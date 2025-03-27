#include "fanet-rssi.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("RSSIManager");

    RSSIManager::RSSIManager()
        : m_txPower(20.0)
    {

    }

    RSSIManager::~RSSIManager()
    {

    }

    void RSSIManager::Setup(double txPower)
    {
        m_txPower = txPower;
    }

    double RSSIManager::GetRSSI(uint32_t nodeId)
    {
        return m_RSSI[nodeId];
    }

    std::vector<double> RSSIManager::GetAllRSSI()
    {
        return m_RSSI;
    }

    void RSSIManager::UpdateRSSI(NodeContainer nodes, Ptr<Node> thisNode)
    {
        for (uint32_t i = 0; i < nodes.GetN(); i++)
        {
            m_RSSI[i] = thisNode == nodes.Get(i) ? 0.0 : CalculateRSSI(thisNode, nodes.Get(i));
        }
    }

    void RSSIManager::HandleRequest(Ptr<Node> thisNode, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

    }

    void RSSIManager::HandleResponse(Ptr<Node> thisNode, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        
    }

    int RSSIManager::SendRequest(Ptr<Node> thisNode, uint32_t nodeId, Ipv4Address destAddress)
    {

    }

    int RSSIManager::SendResponse(Ptr<Node> thisNode, uint32_t nodeId, Ipv4Address destAddress)
    {

    }

    double RSSIManager::CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode)
    {
        Ptr<MobilityModel> srcMob = srcNode->GetObject<MobilityModel>();
        Ptr<MobilityModel> targetMob = targetNode->GetObject<MobilityModel>();
        
        return propModel->CalcRxPower(m_txPower, srcMob, targetMob);
    }

}
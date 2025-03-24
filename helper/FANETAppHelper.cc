#include "FANETAppHelper.h"

#include "ns3/FANETTopologyHelper.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETAppHelper");

    TypeId FANETAppHelper::GetTypeId()
    {
        static TypeId tid = 
            TypeId("ns3::FANETAppHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETAppHelper>()
                .AddAttribute(  "gdtPort",
                                "Port number that GDT app socket binds to",
                                UintegerValue(8080),
                                MakeUintegerAccessor(&FANETAppHelper::m_gdtPort),
                                MakeUintegerChecker<uint16_t>())
                .AddAttribute(  "clusterPort",
                                "Port number that cluster node app socket binds to",
                                UintegerValue(8080),
                                MakeUintegerAccessor(&FANETAppHelper::m_clusterPort),
                                MakeUintegerChecker<uint16_t>());
            
    }

    FANETAppHelper::FANETAppHelper()
    {

    }

    FANETAppHelper::~FANETAppHelper()
    {

    }

    void FANETAppHelper::InstallBasicFanetApp(Ptr<FANETTopologyHelper> fanet, Ptr<FANETAddressHelper> ipv4)
    {

    }

    void FANETAppHelper::InstallPLRTest(Ptr<Node> node, double startTime, Ipv4Address destAddr, uint32_t pktsToSend, double interval)
    {

    }
}
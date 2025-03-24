#include "FANETAppHelper.h"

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
        return tid;
    }

    FANETAppHelper::FANETAppHelper()
    {

    }

    FANETAppHelper::~FANETAppHelper()
    {

    }

    void FANETAppHelper::InstallBasicFanetApp(double simDuration, Ptr<FANETTopologyHelper> fanet, Ptr<FANETAddressHelper> ipv4)
    {
        InstallApplication<GDTApp>(
            fanet->GDTNode.Get(0), 0.0, simDuration,
            [this, fanet](Ptr<GDTApp> app) {
                app->SetPort(m_gdtPort);
                app->EnableInfoLog();
                app->m_plrManager->Setup(fanet->allNodes.GetN());
            }     
        );

        for (size_t i = 0; i < fanet->clusters.size(); i++)
        {
            for (uint32_t j = 0; j < fanet->clusters[i].GetN(); j++)
            {
                InstallApplication<ClusterNodeApp>(
                    fanet->clusters[i].Get(j), 0.0, simDuration,
                    [this, i, fanet, ipv4](Ptr<ClusterNodeApp> app) {
                        app->SetUp(ipv4->GDTInterface.GetAddress(0), m_clusterPort, i, ipv4->GetClusterBaseIP(i));
                        app->m_plrManager->Setup(fanet->allNodes.GetN());   
                        app->EnableInfoLog();
                    }
                ); 
            }
        }
    }

    void FANETAppHelper::InstallPLRTest(Ptr<Node> node, double startTime, Ipv4Address destAddr, uint32_t pktsToSend, double interval)
    {

    }
}
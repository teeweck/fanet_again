#include "FANETRoutingHelper.h"
#include "ns3/core-module.h"
#include "ns3/aodv-module.h"
#include "ns3/dsdv-module.h"
#include "ns3/olsr-module.h"
#include "ns3/dsr-module.h"
#include "ns3/ff-mac-common.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3
{

    NS_LOG_COMPONENT_DEFINE("FANETRoutingHelper");

    TypeId FANETRoutingHelper::GetTypeId()
    {
        static TypeId tid =
            TypeId("ns3::FANETRoutingHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETRoutingHelper>()
                .AddAttribute(  "routingProtocol",
                "Set routing protocol used by the fanet",
                EnumValue(AODV),
                MakeEnumAccessor(&FANETRoutingHelper::m_protocol),
                MakeEnumChecker(
                    AODV, "AODV",
                    OLSR, "OLSR",
                    DSDV, "DSDV",
                    DSR,  "DSR"
                ));

        return tid;
    }

    FANETRoutingHelper::FANETRoutingHelper(){

    }

    FANETRoutingHelper::~FANETRoutingHelper(){

    }

    void FANETRoutingHelper::SetRoutingProtocol(RoutingProtocol protocol)
    {
        m_protocol = protocol;
    }

    void FANETRoutingHelper::InstallInternetStackToAllNodes(NodeContainer nodes){
        this->internet.SetRoutingHelper(this->list);
        this->internet.Install(nodes);
    }

    void FANETRoutingHelper::SetAODV(NodeContainer nodes) {
        AodvHelper aodv;
        AodvConfig config = FANETSimulationConfig::GetInstance()->aodvConfig;

        // Set all AODV parameters explicitly
        aodv.Set("HelloInterval", TimeValue(config.helloInterval));
        aodv.Set("TtlStart", UintegerValue(config.ttlStart));
        aodv.Set("TtlIncrement", UintegerValue(config.ttlIncrement));
        aodv.Set("TtlThreshold", UintegerValue(config.ttlThreshold));
        aodv.Set("TimeoutBuffer", UintegerValue(config.timeoutBuffer));
        aodv.Set("RreqRetries", UintegerValue(config.rreqRetries));
        aodv.Set("RreqRateLimit", UintegerValue(config.rreqRateLimit));
        aodv.Set("RerrRateLimit", UintegerValue(config.rerrRateLimit));
        aodv.Set("NodeTraversalTime", TimeValue(config.nodeTraversalTime));  
        aodv.Set("NextHopWait", TimeValue(config.nextHopWait));            
        aodv.Set("ActiveRouteTimeout", TimeValue(config.activeRouteTimeout));
        aodv.Set("MyRouteTimeout", TimeValue(config.myRouteTimeout));
        aodv.Set("BlackListTimeout", TimeValue(config.blackListTimeout));
        aodv.Set("DeletePeriod", TimeValue(config.deletePeriod));
        aodv.Set("NetDiameter", UintegerValue(config.netDiameter));
        aodv.Set("NetTraversalTime", TimeValue(config.netTraversalTime));
        aodv.Set("PathDiscoveryTime", TimeValue(config.pathDiscoveryTime));
        aodv.Set("MaxQueueLen", UintegerValue(config.maxQueueLen));
        aodv.Set("MaxQueueTime", TimeValue(config.maxQueueTime));
        aodv.Set("AllowedHelloLoss", UintegerValue(config.allowedHelloLoss));
        aodv.Set("GratuitousReply", BooleanValue(config.gratuitousReply));
        aodv.Set("DestinationOnly", BooleanValue(config.destinationOnly));
        aodv.Set("EnableHello", BooleanValue(config.enableHello));
        aodv.Set("EnableBroadcast", BooleanValue(config.enableBroadcast));

        // Add AODV routing protocol to the helper list with priority 100
        this->list.Add(aodv, 100);

        // Install the internet stack with this routing protocol to all nodes
        InstallInternetStackToAllNodes(nodes);
    }


    void FANETRoutingHelper::SetOLSR(NodeContainer nodes){
        OlsrHelper olsr;
        OlsrConfig config = FANETSimulationConfig::GetInstance()->olsrConfig;

        // Adjust OSLR parameters here
        olsr.Set("HelloInterval", TimeValue(config.helloInterval));
        olsr.Set("TcInterval", TimeValue(config.tcInterval));
        olsr.Set("MidInterval", TimeValue(config.midInterval));
        olsr.Set("HnaInterval", TimeValue(config.hnaInterval));
        olsr.Set("Willingness", EnumValue(config.willingness));
        
        this->list.Add(olsr, 100);
        InstallInternetStackToAllNodes(nodes);
    }

    void FANETRoutingHelper::SetDSDV(NodeContainer nodes){
        DsdvHelper dsdv;
        DsdvConfig config = FANETSimulationConfig::GetInstance()->dsdvConfig;

        // Adjust DSDV parameters here
        dsdv.Set("PeriodicUpdateInterval", TimeValue(config.periodicUpdateInterval));
        dsdv.Set("SettlingTime", TimeValue(config.settlingTime));
        dsdv.Set("MaxQueueLen", UintegerValue(config.maxQueueLen));
        dsdv.Set("MaxQueuedPacketsPerDst", UintegerValue(config.maxQueuedPacketsPerDst));
        dsdv.Set("MaxQueueTime", TimeValue(config.maxQueueTime));
        dsdv.Set("EnableBuffering", BooleanValue(config.enableBuffering));
        dsdv.Set("EnableWST", BooleanValue(config.enableWST));
        dsdv.Set("Holdtimes", UintegerValue(config.holdtimes));
        dsdv.Set("WeightedFactor", DoubleValue(config.weightedFactor));
        dsdv.Set("EnableRouteAggregation", BooleanValue(config.enableRouteAggregation));
        dsdv.Set("RouteAggregationTime", TimeValue(config.routeAggregationTime));

        this->list.Add(dsdv, 100);
        InstallInternetStackToAllNodes(nodes);
    }

    RoutingProtocol FANETRoutingHelper::GetRoutingProtocol() { return m_protocol; }

    void FANETRoutingHelper::InstallRoutingProtocol(NodeContainer nodes)
    {
        switch (GetRoutingProtocol())
        {
            case AODV: {
                // TODO: add functionality to include all the different settings for AODV
                SetAODV(nodes);
                break;
            }

            case OLSR: {
                SetOLSR(nodes);
                break;
            }

            case DSDV: {
                SetDSDV(nodes);
                break;
            }

            default: {
                NS_LOG_UNCOND("Invalid Routing Protocol");
                exit(FAILURE);
            }
        }
    }
}
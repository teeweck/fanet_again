#include "fanet-simulation-config.h"
#include "ns3/json.hpp"

namespace ns3
{
    using json = nlohmann::json;

    FANETSimulationConfig* FANETSimulationConfig::GetInstance()
    {
        return SimulationSingleton<FANETSimulationConfig>::Get();
    }

    void FANETSimulationConfig::LoadFromJson(const std::string& path)
    {
        std::ifstream file(path);
        json config;
        file >> config;

        // Top Level
        baseConfig.nClusters = config["nClusters"];
        baseConfig.nClusterNodesStr = config["nClusterNodes"].get<std::string>();
        baseConfig.cycleDuration = config["cycleDuration"];
        baseConfig.netanimFilename = config["filename"];
        baseConfig.simulationDuration = config["simulationDuration"];
        baseConfig.enableCompression = config["enableCompression"];
        baseConfig.ParseClusterNodesStr();
        baseConfig.CalculateNNodes();

        // Application
        appConfig.gdtPort = config["appData"]["gdtPort"];
        appConfig.clusterPort = config["appData"]["clusterPort"];
        appConfig.pktProcDelay = config["appData"]["pktProcDelay"];
        appConfig.pktSendDelay = config["appData"]["pktSendDelay"];
        appConfig.rcvBufferSize = config["appData"]["rcvBufferSize"];
        appConfig.ipTos = config["appData"]["ipTos"];
        appConfig.allowBroadcast = config["appData"]["allowBroadcast"];

        // Devices
        deviceConfig.chUpdateInterval = config["fanetDevices"]["chUpdateInterval"];
        deviceConfig.txPowerStart = config["fanetDevices"]["txPowerStart"];
        deviceConfig.txPowerEnd = config["fanetDevices"]["txPowerEnd"];
        deviceConfig.rxSensitivity = config["fanetDevices"]["rxSensitivity"];

        deviceConfig.wifiStandard = GetEnumFromMap(wifiStandardMap, config["fanetDevices"]["wifiStandard"], "Invalid WiFi standard");
        deviceConfig.propagationLossModel1 = config["fanetDevices"]["propagationLossModel1"];
        deviceConfig.propagationLossModel2 = config["fanetDevices"]["propagationLossModel2"];
        deviceConfig.wifiChannelPropagationDelay = config["fanetDevices"]["wifiChannelPropagationDelay"];
        deviceConfig.macType = config["fanetDevices"]["macType"];

        deviceConfig.constSpeedDelayConfig.speed = config["fanetDevices"]["delayModelConfig"]["constantSpeed"]["speed"];

        auto lossConfig = config["fanetDevices"]["lossModelConfig"];
        deviceConfig.friis.frequency = lossConfig["friis"]["frequency"];
        deviceConfig.friis.systemLoss = lossConfig["friis"]["systemLoss"];
        deviceConfig.friis.minLoss = lossConfig["friis"]["minLoss"];

        deviceConfig.twoRayGround.frequency = lossConfig["twoRayGround"]["frequency"];
        deviceConfig.twoRayGround.systemLoss = lossConfig["twoRayGround"]["systemLoss"];
        deviceConfig.twoRayGround.minDistance = lossConfig["twoRayGround"]["minDistance"];
        deviceConfig.twoRayGround.heightAboveZ = lossConfig["twoRayGround"]["heightAboveZ"];

        deviceConfig.nakagami.distance1 = lossConfig["nakagami"]["distance1"];
        deviceConfig.nakagami.distance2 = lossConfig["nakagami"]["distance2"];
        deviceConfig.nakagami.m0 = lossConfig["nakagami"]["m0"];
        deviceConfig.nakagami.m1 = lossConfig["nakagami"]["m1"];
        deviceConfig.nakagami.m2 = lossConfig["nakagami"]["m2"];

        deviceConfig.logDist.exponent = lossConfig["logDistance"]["exponent"];
        deviceConfig.logDist.refDistance = lossConfig["logDistance"]["referenceDistance"];
        deviceConfig.logDist.refLoss = lossConfig["logDistance"]["referenceLoss"];

        // Mobility 
        mobilityConfig.gdtX = config["mobility"]["gdtX"];
        mobilityConfig.gdtY = config["mobility"]["gdtY"];
        mobilityConfig.radius = config["mobility"]["radius"];
        mobilityConfig.clusterMobilityType = config["mobility"]["clusterMobilityType"].get<std::string>();
        if (mobilityConfig.clusterMobilityType == "random")
        {
            auto rConfig = config["mobility"]["randomMobilityConfig"];
            randMobilityConfig.clusterPlacementRadius = rConfig["clusterPlacementRadius"];
            randMobilityConfig.mobilityBoundRadius = rConfig["mobilityBoundRadius"];
            randMobilityConfig.minSpeed = rConfig["minSpeed"];
            randMobilityConfig.maxSpeed = rConfig["maxSpeed"];
        }
        else if (mobilityConfig.clusterMobilityType == "inline")
        {
            inlineMobilityConfig.spacing = config["mobility"]["inLineMobilityConfig"]["spacing"];
        }

        // Routing
        routingProtocol = routingProtocolMap[config["router"]["routingProtocol"].get<std::string>()];

        // AODV
        if (routingProtocol == RoutingProtocol::AODV) {
            auto aodvJson = config["router"]["aodv"];

            aodvConfig.helloInterval = Time(Seconds(aodvJson["HelloInterval"]));
            aodvConfig.ttlStart = aodvJson["TtlStart"];
            aodvConfig.ttlIncrement = aodvJson["TtlIncrement"];
            aodvConfig.ttlThreshold = aodvJson["TtlThreshold"];
            aodvConfig.timeoutBuffer = aodvJson["TimeoutBuffer"];
            aodvConfig.rreqRetries = aodvJson["RreqRetries"];
            aodvConfig.rreqRateLimit = aodvJson["RreqRateLimit"];
            aodvConfig.rerrRateLimit = aodvJson["RerrRateLimit"];
            aodvConfig.nodeTraversalTime = Time(MilliSeconds(aodvJson["NodeTraversalTime"]));
            aodvConfig.nextHopWait = Time(MilliSeconds(aodvJson["NextHopWait"]));
            aodvConfig.activeRouteTimeout = Time(Seconds(aodvJson["ActiveRouteTimeout"]));
            aodvConfig.myRouteTimeout = Time(Seconds(aodvJson["MyRouteTimeout"]));
            aodvConfig.blackListTimeout = Time(Seconds(aodvJson["BlackListTimeout"]));
            aodvConfig.deletePeriod = Time(Seconds(aodvJson["DeletePeriod"]));
            aodvConfig.netDiameter = aodvJson["NetDiameter"];
            aodvConfig.netTraversalTime = Time(Seconds(aodvJson["NetTraversalTime"]));
            aodvConfig.pathDiscoveryTime = Time(Seconds(aodvJson["PathDiscoveryTime"]));
            aodvConfig.maxQueueLen = aodvJson["MaxQueueLen"];
            aodvConfig.maxQueueTime = Time(Seconds(aodvJson["MaxQueueTime"]));
            aodvConfig.allowedHelloLoss = aodvJson["AllowedHelloLoss"];
            aodvConfig.gratuitousReply = aodvJson["GratuitousReply"];
            aodvConfig.destinationOnly = aodvJson["DestinationOnly"];
            aodvConfig.enableHello = aodvJson["EnableHello"];
            aodvConfig.enableBroadcast = aodvJson["EnableBroadcast"];
        }
        else if (routingProtocol == RoutingProtocol::OLSR)
        {
            auto olsrJson = config["router"]["olsr"];
            olsrConfig.helloInterval = Time(Seconds(olsrJson["HelloInterval"]));
            olsrConfig.helloInterval = Time(Seconds(olsrJson["HelloInterval"]));
            olsrConfig.tcInterval    = Time(Seconds(olsrJson["TcInterval"]));
            olsrConfig.midInterval   = Time(Seconds(olsrJson["MidInterval"]));
            olsrConfig.hnaInterval   = Time(Seconds(olsrJson["HnaInterval"]));
            olsrConfig.willingness   = olsrJson["Willingness"];
        }
        else if (routingProtocol == RoutingProtocol::DSDV)
        {
            auto dsdvJson = config["router"]["dsdv"];
            
            dsdvConfig.periodicUpdateInterval  = Time(Seconds(dsdvJson["PeriodicUpdateInterval"]));
            dsdvConfig.settlingTime            = Time(Seconds(dsdvJson["SettlingTime"]));
            dsdvConfig.maxQueueLen             = dsdvJson["MaxQueueLen"];
            dsdvConfig.maxQueuedPacketsPerDst = dsdvJson["MaxQueuedPacketsPerDst"];
            dsdvConfig.maxQueueTime           = Time(Seconds(dsdvJson["MaxQueueTime"]));
            dsdvConfig.enableBuffering        = dsdvJson["EnableBuffering"];
            dsdvConfig.enableWST              = dsdvJson["EnableWST"];
            dsdvConfig.holdtimes              = dsdvJson["Holdtimes"];
            dsdvConfig.weightedFactor         = dsdvJson["WeightedFactor"];
            dsdvConfig.enableRouteAggregation = dsdvJson["EnableRouteAggregation"];
            dsdvConfig.routeAggregationTime   = Time(Seconds(dsdvJson["RouteAggregationTime"]));
        }
 

        // IP Config
        baseNetworkAddress = Ipv4Address(config["ipv4"]["baseNetworkAddress"].get<std::string>().c_str());
        baseLinkAddress = Ipv4Address(config["ipv4"]["baseLinkAddress"].get<std::string>().c_str());
        baseSubnetMask = Ipv4Mask(config["ipv4"]["baseSubnetMask"].get<std::string>().c_str());

        // Network Statistics
        updateInterval = config["networkStatistics"]["netstatUpdateInterval"];

        netstatCollectionConfig.startTime = config["networkStatistics"]["netstatCollection"]["startTime"];
        netstatCollectionConfig.interval = config["networkStatistics"]["netstatCollection"]["interval"];
        netstatCollectionConfig.maxRetryCount = config["networkStatistics"]["netstatCollection"]["maxRetryCount"];
        netstatCollectionConfig.timeout = config["networkStatistics"]["netstatCollection"]["timeout"];
        netstatCollectionConfig.waitTime = config["networkStatistics"]["netstatCollection"]["waitTime"];

        congestionManagerConfig.congestionThreshold = config["networkStatistics"]["congestionManager"]["congestionThreshold"];
        congestionManagerConfig.timeoutConfig.maxRetryCount = config["networkStatistics"]["congestionManager"]["maxRetryCount"];
        congestionManagerConfig.timeoutConfig.timeout = config["networkStatistics"]["congestionManager"]["timeout"];

        latencyManagerConfig.maxRetryCount = config["networkStatistics"]["latencyManager"]["maxRetryCount"];
        latencyManagerConfig.timeout = config["networkStatistics"]["latencyManager"]["timeout"];

        rssiManagerConfig.maxRetryCount = config["networkStatistics"]["rssiManager"]["maxRetryCount"];
        rssiManagerConfig.timeout = config["networkStatistics"]["rssiManager"]["timeout"];

        plrManagerConfig.dataPktToSend = config["networkStatistics"]["plrManager"]["dataPktToSend"];
        plrManagerConfig.dataPktInterval = config["networkStatistics"]["plrManager"]["dataPktInterval"];
        plrManagerConfig.timeoutConfig.maxRetryCount = config["networkStatistics"]["plrManager"]["maxRetryCount"];
        plrManagerConfig.timeoutConfig.timeout = config["networkStatistics"]["plrManager"]["timeout"];

        // Simulation Statistics
        simulationStatisticConfig.enableDataSaving = config["simulationStatistics"]["enableDataSaving"];
        simulationStatisticConfig.byteTrackerConfig.filename = config["simulationStatistics"]["byteTracker"]["filename"].get<std::string>();
        simulationStatisticConfig.byteTrackerConfig.units = config["simulationStatistics"]["byteTracker"]["units"].get<std::string>();
        simulationStatisticConfig.plrTrackerConfig.numBuckets = config["simulationStatistics"]["PLRTracker"]["numBuckets"];
        simulationStatisticConfig.plrTrackerConfig.filename = config["simulationStatistics"]["PLRTracker"]["filename"].get<std::string>();
        simulationStatisticConfig.rttTrackerConfig.numBuckets = config["simulationStatistics"]["RTTTracker"]["numBuckets"];
        simulationStatisticConfig.rttTrackerConfig.bucketSize = config["simulationStatistics"]["RTTTracker"]["bucketSize"];
        simulationStatisticConfig.rttTrackerConfig.filename = config["simulationStatistics"]["RTTTracker"]["filename"].get<std::string>();
        simulationStatisticConfig.rssiTrackerConfig.numBuckets = config["simulationStatistics"]["RSSITracker"]["numBuckets"];
        simulationStatisticConfig.rssiTrackerConfig.filename = config["simulationStatistics"]["RSSITracker"]["filename"].get<std::string>();
        simulationStatisticConfig.congestionTrackerConfig.filename = config["simulationStatistics"]["CongestionStatusTracker"]["filename"].get<std::string>();
    }

    void FANETSimulationConfig::PrintConfig() const
    {
        NS_LOG_UNCOND("=== FANET Simulation Configuration ===");

        // Base Config
        NS_LOG_UNCOND("[Base Config]");
        NS_LOG_UNCOND("nClusters: " << baseConfig.nClusters);
        NS_LOG_UNCOND("nClusterNodes: " << baseConfig.nClusterNodesStr);
        NS_LOG_UNCOND("nNodes: " << baseConfig.nNodes);
        NS_LOG_UNCOND("cycleDuration: " << baseConfig.cycleDuration);
        NS_LOG_UNCOND("simulationDuration: " << baseConfig.simulationDuration);
        NS_LOG_UNCOND("netanimFilename: " << baseConfig.netanimFilename);
        NS_LOG_UNCOND("enableCompression: " << baseConfig.enableCompression);

        // Application Config
        NS_LOG_UNCOND("\n[App Config]");
        NS_LOG_UNCOND("gdtPort: " << appConfig.gdtPort);
        NS_LOG_UNCOND("clusterPort: " << appConfig.clusterPort);
        NS_LOG_UNCOND("pktProcDelay: " << appConfig.pktProcDelay);
        NS_LOG_UNCOND("pktSendDelay: " << appConfig.pktSendDelay);
        NS_LOG_UNCOND("rcvBufferSize: " << appConfig.rcvBufferSize);
        NS_LOG_UNCOND("ipTos: " << appConfig.ipTos);
        NS_LOG_UNCOND("allowBroadcast: " << appConfig.allowBroadcast);

        // Device Config
        NS_LOG_UNCOND("\n[Device Config]");
        NS_LOG_UNCOND("chUpdateInterval: " << deviceConfig.chUpdateInterval);
        NS_LOG_UNCOND("txPowerStart: " << deviceConfig.txPowerStart);
        NS_LOG_UNCOND("txPowerEnd: " << deviceConfig.txPowerEnd);
        NS_LOG_UNCOND("WifiStandard: " << deviceConfig.wifiStandard);
        NS_LOG_UNCOND("WifiChannelPropagationDelay: " << deviceConfig.wifiChannelPropagationDelay);
        NS_LOG_UNCOND("PropagationLossModel1: " << deviceConfig.propagationLossModel1);
        NS_LOG_UNCOND("PropagationLossModel2: " << deviceConfig.propagationLossModel2);
        NS_LOG_UNCOND("MacType: " << deviceConfig.macType);

        // Mobility
        NS_LOG_UNCOND("\n[Mobility]");
        NS_LOG_UNCOND("centerX: " << mobilityConfig.gdtX);
        NS_LOG_UNCOND("centerY: " << mobilityConfig.gdtY);

        // Routing
        NS_LOG_UNCOND("\n[Routing]");
        NS_LOG_UNCOND("routingProtocol: " << routingProtocol);

        // IP Config
        NS_LOG_UNCOND("\n[IP Config]");
        NS_LOG_UNCOND("baseNetworkAddress: " << baseNetworkAddress);
        NS_LOG_UNCOND("baseLinkAddress: " << baseLinkAddress);
        //NS_LOG_UNCOND("baseSubnetMask: " << baseSubnetMask);

        // Network Statistics
        NS_LOG_UNCOND("\n[Network Statistics]");
        NS_LOG_UNCOND("updateInterval: " << updateInterval);
        NS_LOG_UNCOND("[Netstat Collection]");
        NS_LOG_UNCOND("startTime: " << netstatCollectionConfig.startTime);
        NS_LOG_UNCOND("interval: " << netstatCollectionConfig.interval);
        NS_LOG_UNCOND("maxRetryCount: " << netstatCollectionConfig.maxRetryCount);
        NS_LOG_UNCOND("timeout: " << netstatCollectionConfig.timeout);
        NS_LOG_UNCOND("waitTime: " << netstatCollectionConfig.waitTime);

        NS_LOG_UNCOND("[Congestion Manager]");
        NS_LOG_UNCOND("congestionThreshold: " << congestionManagerConfig.congestionThreshold);
        NS_LOG_UNCOND("maxRetryCount: " << congestionManagerConfig.timeoutConfig.maxRetryCount);
        NS_LOG_UNCOND("timeout: " << congestionManagerConfig.timeoutConfig.timeout);

        NS_LOG_UNCOND("[Latency Manager]");
        NS_LOG_UNCOND("maxRetryCount: " << latencyManagerConfig.maxRetryCount);
        NS_LOG_UNCOND("timeout: " << latencyManagerConfig.timeout);

        NS_LOG_UNCOND("[RSSI Manager]");
        NS_LOG_UNCOND("maxRetryCount: " << rssiManagerConfig.maxRetryCount);
        NS_LOG_UNCOND("timeout: " << rssiManagerConfig.timeout);

        NS_LOG_UNCOND("[PLR Manager]");
        NS_LOG_UNCOND("dataPktToSend: " << plrManagerConfig.dataPktToSend);
        NS_LOG_UNCOND("dataPktInterval: " << plrManagerConfig.dataPktInterval);
        NS_LOG_UNCOND("maxRetryCount: " << plrManagerConfig.timeoutConfig.maxRetryCount);
        NS_LOG_UNCOND("timeout: " << plrManagerConfig.timeoutConfig.timeout);

        // Simulation Statistics
        NS_LOG_UNCOND("\n[Simulation Statistics]");
        NS_LOG_UNCOND("enableDataSaving: " << simulationStatisticConfig.enableDataSaving);
        NS_LOG_UNCOND("[Byte Tracker]");
        NS_LOG_UNCOND("filename: " << simulationStatisticConfig.byteTrackerConfig.filename);
        NS_LOG_UNCOND("units: " << simulationStatisticConfig.byteTrackerConfig.units);

        NS_LOG_UNCOND("[PLR Tracker]");
        NS_LOG_UNCOND("numBuckets: " << simulationStatisticConfig.plrTrackerConfig.numBuckets);
        NS_LOG_UNCOND("filename: " << simulationStatisticConfig.plrTrackerConfig.filename);

        NS_LOG_UNCOND("[RTT Tracker]");
        NS_LOG_UNCOND("numBuckets: " << simulationStatisticConfig.rttTrackerConfig.numBuckets);
        NS_LOG_UNCOND("bucketSize: " << simulationStatisticConfig.rttTrackerConfig.bucketSize);
        NS_LOG_UNCOND("filename: " << simulationStatisticConfig.rttTrackerConfig.filename);

        NS_LOG_UNCOND("[RSSI Tracker]");
        NS_LOG_UNCOND("numBuckets: " << simulationStatisticConfig.rssiTrackerConfig.numBuckets);
        NS_LOG_UNCOND("filename: " << simulationStatisticConfig.rssiTrackerConfig.filename);

        NS_LOG_UNCOND("[Congestion Tracker]");
        NS_LOG_UNCOND("filename: " << simulationStatisticConfig.congestionTrackerConfig.filename);

        NS_LOG_UNCOND("======================================");
    }

}
#ifndef FANET_SIMULATION_CONFIG_H
#define FANET_SIMULATION_CONFIG_H

#include "ns3/core-module.h"
#include "ns3/wifi-module.h"
#include "ns3/FANETRoutingHelper.h"

namespace ns3
{
    template <typename T>
    T GetEnumFromMap(const std::unordered_map<std::string, T>& map, const std::string& key, const std::string& errorMsgPrefix) {
        auto it = map.find(key);
        if (it != map.end()) {
            return it->second;
        }
        NS_ABORT_MSG(errorMsgPrefix << ": " << key);
    }


    typedef struct _baseConfig {
        uint32_t nNodes;
        std::string nClusterNodesStr;
        std::vector<uint32_t> nClusterNodes;
        uint32_t nClusters;
        uint32_t cycleDuration;
        std::string netanimFilename;
        double simulationDuration;
        bool enableCompression;

        // Member function to parse the cluster nodes string
        void ParseClusterNodesStr() {
            std::stringstream ss(nClusterNodesStr);
            uint32_t value;
            nClusterNodes.clear();  // Ensure it's empty before filling
            while (ss >> value) {
                nClusterNodes.push_back(value);
            }
        }

        void CalculateNNodes() {
            if (nClusterNodes.empty()) return;

            nNodes = 1;
            for (size_t i = 0; i < nClusterNodes.size(); i++)
            {
                nNodes += nClusterNodes[i];
            }
        }

    } BaseConfig;

    typedef struct _appConfig {
        uint16_t gdtPort;
        uint16_t clusterPort;
        uint32_t pktProcDelay;
        uint32_t pktSendDelay;
        uint32_t rcvBufferSize;
        uint8_t ipTos;
        bool allowBroadcast;
    } AppConfig;

    typedef struct _netstatCollectionConfig {
        double startTime;
        double timeout;
        double interval;
        double waitTime;
        uint32_t maxRetryCount; 
    } NetstatCollectionConfig;

    typedef struct _timeoutConfig {
        uint32_t maxRetryCount;
        double timeout;
    } TimeoutConfig;

    typedef struct _congestionManagerConfig {
        uint32_t congestionThreshold;
        TimeoutConfig timeoutConfig;
    } CongestionManagerConfig;

    typedef struct _plrManagerConfig {
        uint32_t dataPktToSend;
        double dataPktInterval;
        TimeoutConfig timeoutConfig;
    } PlrManagerConfig;

    typedef struct _plrTrackerConfig {
        std::string filename;
        int numBuckets;
    } PlrTrackerConfig;

    typedef struct _rttTrackerConfig {
        std::string filename;
        int numBuckets;
        double bucketSize;
    } RttTrackerConfig;

    typedef struct _rssiTrackerConfig {
        std::string filename;
        int numBuckets;
    } RssiTrackerConfig;

    typedef struct _congestionTrackerConfig {
        std::string filename;
    } CongestionTrackerConfig;

    typedef struct _byteTrackerConfig {
        std::string filename;
        std::string units;
    } ByteTrackerConfig;

    typedef struct _simulationStatisticConfig {
        bool enableDataSaving;
        ByteTrackerConfig byteTrackerConfig;
        PlrTrackerConfig plrTrackerConfig;
        RttTrackerConfig rttTrackerConfig;
        RssiTrackerConfig rssiTrackerConfig;
        CongestionTrackerConfig congestionTrackerConfig;
    } SimulationStatisticConfig;

    typedef struct _aodvConfig {
        Time helloInterval;
        uint16_t ttlStart;
        uint16_t ttlIncrement;
        uint16_t ttlThreshold;
        uint16_t timeoutBuffer;
        uint32_t rreqRetries;
        uint32_t rreqRateLimit;
        uint32_t rerrRateLimit;
        Time nodeTraversalTime;
        Time nextHopWait;
        Time activeRouteTimeout;
        Time myRouteTimeout;
        Time blackListTimeout;
        Time deletePeriod;
        uint32_t netDiameter;
        Time netTraversalTime;
        Time pathDiscoveryTime;
        uint32_t maxQueueLen;
        Time maxQueueTime;
        uint16_t allowedHelloLoss;
        bool gratuitousReply;
        bool destinationOnly;
        bool enableHello;
        bool enableBroadcast;
    } AodvConfig;

    typedef struct _olsrConfig {
        ns3::Time helloInterval;   // HELLO messages emission interval
        ns3::Time tcInterval;      // TC messages emission interval
        ns3::Time midInterval;     // MID messages emission interval
        ns3::Time hnaInterval;     // HNA messages emission interval
        uint32_t willingness; // 0 - never, 1 - low, 3 - default, 6 - high, 7 - always
    } OlsrConfig;


    typedef struct _DsdvConfig {
        Time periodicUpdateInterval;
        Time settlingTime;
        uint32_t maxQueueLen;
        uint32_t maxQueuedPacketsPerDst;
        Time maxQueueTime;
        bool enableBuffering;
        bool enableWST;
        uint32_t holdtimes;
        double weightedFactor;
        bool enableRouteAggregation;
        Time routeAggregationTime;
    } DsdvConfig;

    typedef struct _constSpeedDelayConfig {
        double speed;
    } ConstSpeedDelayConfig;

    typedef struct _friisLossConfig {
        double frequency;
        double systemLoss;
        double minLoss;
    } FriisLossConfig;

    typedef struct _twoRayGroundLossConfig {
        double frequency;
        double systemLoss;
        double minDistance;
        double heightAboveZ;
    } TwoRayGroundLossConfig;

    typedef struct _nakagamiLossConfig {
        double distance1;
        double distance2;
        double m0;
        double m1;
        double m2;
    } NakagamiLossConfig;

    typedef struct _logDistanceLossConfig {
        double exponent;
        double refDistance;
        double refLoss;
    } LogDistanceLossConfig;


    typedef struct _deviceConfig {
        double chUpdateInterval;
        double txPowerStart;
        double txPowerEnd;
        double rxSensitivity;

        WifiStandard wifiStandard = WIFI_STANDARD_80211b; /**< WiFi standard used for clusters. */
        std::string wifiChannelPropagationDelay; /**< Propagation delay model for cluster WiFi channels. */
        std::string propagationLossModel1; /**< Propagation loss model for clusters. */
        std::string propagationLossModel2;
        std::string macType; /**< MAC type used for cluster devices. */

        ConstSpeedDelayConfig constSpeedDelayConfig;

        FriisLossConfig friis;
        TwoRayGroundLossConfig twoRayGround;
        NakagamiLossConfig nakagami;
        LogDistanceLossConfig logDist;
    } DeviceConfig;

    typedef struct _randomMobilityConfig {
        double clusterPlacementRadius;
        double mobilityBoundRadius;
        double minSpeed;
        double maxSpeed;
    } RandomMobilityConfig;

    typedef struct _inLineMobilityConfig {
        double spacing;
    } InLineMobilityConfig;

    typedef struct _mobilityConfig {
        double gdtX;
        double gdtY;
        double radius;
        std::string clusterMobilityType;
    } MobilityConfig;

    class FANETSimulationConfig
    {
        public:
            
            FANETSimulationConfig() = default;
            static FANETSimulationConfig* GetInstance();

            void LoadFromJson(const std::string& path);

            void PrintConfig() const;

            // Overall Simulation Configurations
            BaseConfig baseConfig;

            // Application Configurations
            AppConfig appConfig;

            // Network Device Configurations
            DeviceConfig deviceConfig;

            // Mobility Configurations
            MobilityConfig mobilityConfig;
            RandomMobilityConfig randMobilityConfig;
            InLineMobilityConfig inlineMobilityConfig;

            // Routing Configurations
            RoutingProtocol routingProtocol;
            AodvConfig aodvConfig;
            OlsrConfig olsrConfig;
            DsdvConfig dsdvConfig;


            // Fanet Addressing Configurations
            Ipv4Address baseNetworkAddress;
            Ipv4Address baseLinkAddress;
            Ipv4MaskValue baseSubnetMask;

            // Network Statistics Configurations
            double updateInterval;
            NetstatCollectionConfig netstatCollectionConfig;
            CongestionManagerConfig congestionManagerConfig;
            TimeoutConfig latencyManagerConfig;
            TimeoutConfig rssiManagerConfig;
            PlrManagerConfig plrManagerConfig;

            // Simulation Statistic Configurations
            SimulationStatisticConfig simulationStatisticConfig;

        private:
            std::unordered_map<std::string, WifiStandard> wifiStandardMap = {
                {"WIFI_STANDARD_80211a", WIFI_STANDARD_80211a},
                {"WIFI_STANDARD_80211b", WIFI_STANDARD_80211b},
                {"WIFI_STANDARD_80211g", WIFI_STANDARD_80211g},
                {"WIFI_STANDARD_80211p", WIFI_STANDARD_80211p},
                {"WIFI_STANDARD_80211n", WIFI_STANDARD_80211n},
                {"WIFI_STANDARD_80211ac", WIFI_STANDARD_80211ac},
                {"WIFI_STANDARD_80211ax", WIFI_STANDARD_80211ax},
                {"WIFI_STANDARD_80211ad", WIFI_STANDARD_80211ad},
                {"WIFI_STANDARD_80211be", WIFI_STANDARD_80211be}
            };

            std::unordered_map<std::string, RoutingProtocol> routingProtocolMap = {
                {"AODV", AODV},
                {"OLSR", OLSR},
                {"DSDV", DSDV},
                {"DSR", DSR}
            };
            
    };
}

#endif
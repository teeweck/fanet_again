#include "FANETMobilityHelper.h"
#include "ns3/core-module.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3
{

    NS_LOG_COMPONENT_DEFINE("FANETMobilityHelper");

    TypeId FANETMobilityHelper::GetTypeId()
    { 
        static TypeId tid =
            TypeId("ns3::FANETMobilityHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETMobilityHelper>();

        return tid;
    }

    // Constructor
    FANETMobilityHelper::FANETMobilityHelper() {}

    // Destructor
    FANETMobilityHelper::~FANETMobilityHelper() {}

    // Set the GDT node at a fixed position
    void FANETMobilityHelper::SetGDTMobility(NodeContainer& gdtNode) {

        Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
        auto mobilityConfig = FANETSimulationConfig::GetInstance()->mobilityConfig;
        positionAlloc->Add(Vector(mobilityConfig.gdtX, mobilityConfig.gdtY, 0.0)); // Static GDT Node
        mobility.SetPositionAllocator(positionAlloc);
        
        mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
        mobility.Install(gdtNode);

        NS_LOG_INFO("GDT mobility set");
    }


    // Set random mobility for cluster members within a sector around their CH
    void FANETMobilityHelper::SetClusterMemberMobility(NodeContainer& clusterMembers, double xCenter, double yCenter, double angle) {
        auto mobilityConfig = FANETSimulationConfig::GetInstance()->mobilityConfig;
        if (mobilityConfig.clusterMobilityType == "random")
        {
            auto rConfig = FANETSimulationConfig::GetInstance()->randMobilityConfig;
            mobility.SetPositionAllocator("ns3::RandomRectanglePositionAllocator", 
            "X", StringValue("ns3::UniformRandomVariable[Min=" + std::to_string(xCenter - rConfig.clusterPlacementRadius) + "|Max=" + std::to_string(xCenter + rConfig.clusterPlacementRadius) + "]"),
            "Y", StringValue("ns3::UniformRandomVariable[Min=" + std::to_string(yCenter - rConfig.clusterPlacementRadius) + "|Max=" + std::to_string(yCenter + rConfig.clusterPlacementRadius) + "]"));

            // Set the Mobility Model with larger bounds for Random Walk
            mobility.SetMobilityModel("ns3::RandomWalk2dMobilityModel", 
                "Bounds", RectangleValue(Rectangle(xCenter - rConfig.mobilityBoundRadius, xCenter + rConfig.mobilityBoundRadius, yCenter - rConfig.mobilityBoundRadius, yCenter + rConfig.mobilityBoundRadius)),
                "Speed", StringValue("ns3::UniformRandomVariable[Min=" + std::to_string(rConfig.minSpeed) + "|Max=" + std::to_string(rConfig.maxSpeed) + "]")
            );
        }
        else if (mobilityConfig.clusterMobilityType == "inLine")
        {
            SetClusterMembersInLineWithAngle(clusterMembers, xCenter, yCenter, 1000, angle);
        }
        else 
            NS_FATAL_ERROR("Unsupported PropagationLossModel: " << mobilityConfig.clusterMobilityType);

        mobility.Install(clusterMembers);
    }

    void FANETMobilityHelper::ApplyMobilityWireless(Ptr<FANETTopologyHelper> fanet) {
        NodeContainer singleCH;
        SetGDTMobility(fanet->GDTNode);

        auto mobilityConfig = FANETSimulationConfig::GetInstance()->mobilityConfig;

        double radius = mobilityConfig.radius;  // Distance of cluster heads from GDT
        double angleStep = 360.0 / fanet->clusters.size();  // Evenly space CHs in a circular pattern

        for (size_t i = 0; i < fanet->clusters.size(); i++) {
            double angleRad = (angleStep * i) * (M_PI / 180.0);
            double xCH = mobilityConfig.gdtX + radius * cos(angleRad);
            double yCH = mobilityConfig.gdtY + radius * sin(angleRad);
            
            // Set mobility for members of this cluster to be around the area of their assignment
            SetClusterMemberMobility(fanet->clusters[i], xCH, yCH, angleRad);
        }

        NS_LOG_INFO("Cluster Nodes mobility set");
    }


    Ptr<Node> FANETMobilityHelper::GetClosestNode(Ptr<Node> target, NodeContainer nodes)
    {
        Ptr<MobilityModel> targetMobility = target->GetObject<MobilityModel>();

        double minDistance = std::numeric_limits<double>::max();
        Ptr<Node> closestNode = nullptr;

        // Iterate through all nodes in the cluster to find the closest one
        for (uint32_t j = 0; j < nodes.GetN(); j++)
        {
            Ptr<Node> node = nodes.Get(j);
            Ptr<MobilityModel> nodeMobility = node->GetObject<MobilityModel>();

            if (nodeMobility && targetMobility)
            {
                double distance = targetMobility->GetDistanceFrom(nodeMobility);

                if (distance < minDistance)
                {
                    minDistance = distance;
                    closestNode = node;
                }
            }
        }

        return closestNode;
    }

void FANETMobilityHelper::SetClusterMembersInLineWithAngle(
    NodeContainer& clusterMembers,
    double startX, double startY,
    double spacing,
    double angle)
{
    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
    
    // Normalize direction vector (unit length)
    double dx = std::cos(angle);
    double dy = std::sin(angle);

    for (uint32_t i = 0; i < clusterMembers.GetN(); ++i)
    {
        double x = startX + i * spacing * dx;
        double y = startY + i * spacing * dy;
        positionAlloc->Add(Vector(x, y, 0.0));
    }

    mobility.SetPositionAllocator(positionAlloc);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(clusterMembers);
}



}
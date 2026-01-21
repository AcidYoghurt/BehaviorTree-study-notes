#pragma once

#include "position_2d.hpp"
#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{
    // 节点1
    class CalculateGoal: public BT::SyncActionNode
    {
    public:
        CalculateGoal(const std::string& name, const BT::NodeConfig& config):
          SyncActionNode(name,config)
        {}

        static BT::PortsList providedPorts()
        {
            auto goalPort = BT::OutputPort<BT::Pose2D>("goal");
            return { goalPort };
        }

        BT::NodeStatus tick() override
        {
            BT::Pose2D mygoal = {1.1, 2.3};
            setOutput<BT::Pose2D>("goal", mygoal);
            return BT::NodeStatus::SUCCESS;
        }
    };

    // 节点2
    class PrintTarget: public BT::SyncActionNode
    {
    public:
        PrintTarget(const std::string& name, const BT::NodeConfig& config):
            SyncActionNode(name,config)
        {}

        static BT::PortsList providedPorts()
        {
            auto targetPort = BT::InputPort<BT::Pose2D>("target", "把目标点打印在终端中");
            return { targetPort };
        }

        BT::NodeStatus tick() override
        {
            auto res = getInput<BT::Pose2D>("target");
            if( !res )
            {
                throw BT::RuntimeError("读取端口[target]出错:", res.error());
            }
            BT::Pose2D target = res.value();
            printf("目标点位: [ %.1f, %.1f ]\n", target.x, target.y );
            return BT::NodeStatus::SUCCESS;
        }
    };
}  // namespace DummyNodes

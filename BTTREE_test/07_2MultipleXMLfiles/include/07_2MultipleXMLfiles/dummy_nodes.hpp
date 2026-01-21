#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{

    class SaySomething : public BT::SyncActionNode
    {
    public:
        SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            auto messagePort = BT::InputPort<std::string>("message");

            return { messagePort };
        }

        BT::NodeStatus tick() override
        {
            BT::Expected<std::string> msg = getInput<std::string>("message");
            if (!msg)
            {
                throw BT::RuntimeError("读取黑板中端口[message]出错: ",msg.error() );
            }
            std::cout << "机器人说: " << msg.value() << std::endl;
            return BT::NodeStatus::SUCCESS;
        }
    };

}  // namespace DummyNodes
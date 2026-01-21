#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace chr = std::chrono;

namespace DummyNodes
{
    // 节点1
    class IsDoorClosed : public BT::ConditionNode
    {
    public:
        IsDoorClosed(const std::string& name,const BT::NodeConfiguration& config)
          : BT::ConditionNode(name, config)
        {}

        static BT::PortsList providedPorts()
        {
            auto door_lockedPort =  BT::InputPort<bool>("door_locked");
            return { door_lockedPort };
        }

        BT::NodeStatus tick() override
        {
            std::cout << "执行IsDoorClosed节点"<<std::endl;
            auto msg = getInput<bool>("door_locked");
            if (!msg)
                throw BT::RuntimeError("[IsDoorClosed] 缺少端口[door_locked]");
            return msg.value() ? BT::NodeStatus::FAILURE: BT::NodeStatus::SUCCESS;
        }
    };

    // 节点2
    BT::NodeStatus PassThroughDoor()
    {
        std::cout << "执行PassThroughDoor节点"<<std::endl;
        return BT::NodeStatus::SUCCESS;
    }

    // 节点3
    class OpenDoor : public BT::SyncActionNode
    {
    public:
        OpenDoor(const std::string& name, const BT::NodeConfiguration& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            auto door_lockedPort =  BT::OutputPort<bool>("door_locked");
            return { door_lockedPort };
        }

        BT::NodeStatus tick() override
        {
            std::cout << "执行OpenDoor节点"<<std::endl;

            // 业务代码,这里假设这个节点没有成功开门
            bool door_locked = false;
            setOutput("door_locked",door_locked);

            return door_locked ?  BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
        }
    };

    // 节点4
    class PickLock : public BT::SyncActionNode
    {
    public:
        PickLock(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            auto door_lockedPort =  BT::InputPort<bool>("door_locked");
            return { door_lockedPort };
        }

        BT::NodeStatus tick() override
        {
            std::cout << "执行PickLock节点"<<std::endl;
            // 业务代码,这里假设这个节点没有成功开门
            bool door_locked = false;
            setOutput("door_locked",door_locked);

            return door_locked ?  BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
        }
    };

    // 节点5
    class SmashDoor : public BT::SyncActionNode
    {
    public:
        SmashDoor(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            auto door_lockedPort =  BT::OutputPort<bool>("door_locked");
            return { door_lockedPort };
        }

        BT::NodeStatus tick() override
        {
            std::cout << "执行SmashDoor节点"<<std::endl;

            // 业务代码,这里把门关上了
            setOutput("door_locked",false);

            return BT::NodeStatus::SUCCESS;
        }
    };

}  // namespace DummyNodes
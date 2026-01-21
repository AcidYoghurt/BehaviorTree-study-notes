#pragma once

#include "pose_2d.hpp"
#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace chr = std::chrono;

namespace DummyNodes
{

    class SleepAction : public BT::ThreadedAction
    {
    public:
        SleepAction(const std::string& name, const BT::NodeConfig& config)
          : BT::ThreadedAction(name, config)
        {}

        static BT::PortsList providedPorts()
        {
            auto msecPort = BT::InputPort<int>("msec");
            return { msecPort };
        }

    private:
        BT::NodeStatus tick() override
        {
            // 从黑板中读取值
            int msec = 0;
            getInput("msec", msec);

            // 不可中断的阻塞调用（这里用sleep来假设）
            std::this_thread::sleep_for(std::chrono::milliseconds(msec));

            // 事后检查是否已被 halt
            if (isHaltRequested())
            {
                std::cout << "[SleepAction] 忽略结果 (被中断)\n";
                return BT::NodeStatus::FAILURE;
            }
            else
            {
                std::cout << "[SleepAction] 阻塞任务完成\n";
                return BT::NodeStatus::SUCCESS;
            }
        }
    };


}  // namespace DummyNodes
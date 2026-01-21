#pragma once

#include "pose_2d.hpp"
#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace chr = std::chrono;

namespace DummyNodes
{
    // 节点1
    BT::NodeStatus IsDoorClosed()
    {
        std::cout << "[ Battery: OK ]" << std::endl;
        return BT::NodeStatus::SUCCESS;
    }

    // 节点2
    class SaySomething : public BT::SyncActionNode
    {
    public:
        SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            // 定义 输入端口（InputPort）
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

	// 节点3
    class MoveBaseAction : public BT::StatefulActionNode
    {
    public:
        // 任何带有端口的节点的构造函数都必须这样写
        MoveBaseAction(const std::string& name, const BT::NodeConfig& config)
          : StatefulActionNode(name, config)
        {}

        // 定义端口函数
        static BT::PortsList providedPorts()
        {
            auto goalPort  = BT::InputPort<BT::Pose2D>("goal");
            return{ goalPort };
        }

        // onStart()函数在节点开始时会被调用一次
        BT::NodeStatus onStart() override
        {
            if ( !getInput<BT::Pose2D>("goal", _goal))
            {
                throw BT::RuntimeError("黑板中没有输入端口[goal]");
            }
            printf("[ MoveBase: 发送任务请求 ]. goal: x=%f y=%f theta=%f\n",_goal.x, _goal.y, _goal.theta);

            // 我们假设这个任务需要2秒的时间来完成
            _completion_time = chr::system_clock::now() + chr::milliseconds(220);
            return BT::NodeStatus::RUNNING;
        }

        // 如果 onStart() 返回 RUNNING，将持续调用此方法，直到返回 SUCCESS 或 FAILURE为止
        BT::NodeStatus onRunning() override
        {
            // 【IMPORTANT】这个延时是一个很重要的点，
            // 它其实没有任何的业务逻辑作用，
            // 它是用来限制onRunning()函数的调用频率，以防止onRunning()函数被高频调用从而把CPU吃满
            std::this_thread::sleep_for(chr::milliseconds(10));

            if(chr::system_clock::now() >= _completion_time)
            {
                std::cout << "[ MoveBase: 完成任务 ]" << std::endl;
                return BT::NodeStatus::SUCCESS;
            }
            else
            {
                std::cout << "[ MoveBase: 正在执行导航任务 ]" << std::endl;
                return BT::NodeStatus::RUNNING;
            }
        }

        // 当节点被中断时执行这个函数
        void onHalted() override
        {
            printf("[ MoveBase: 被中断 ]");
        }

    private:
        BT::Pose2D _goal;
        chr::system_clock::time_point _completion_time; // 模拟这个任务完成所要完成的时间
    };

}  // namespace DummyNodes
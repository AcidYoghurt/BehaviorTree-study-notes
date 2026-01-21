#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{

    // 带有输入端口的 SyncActionNode
    class SaySomething : public BT::SyncActionNode
    {
    public:
        // 注意点1：构造函数要传入 const BT::NodeConfig& config
        SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        // 注意点2：定义一个静态函数，来声明端口
        static BT::PortsList providedPorts()
        {
            // 定义 输入端口（InputPort）
            auto messagePort = BT::InputPort<std::string>("message");

            // 还可以定义其他的端口
            // auto IDPort = BT::InputPort(std::string)("ID");
            // auto textPort = BT::InputPort(std::string)("text");

            return { messagePort };
        }

        BT::NodeStatus tick() override
        {
            // 注意点3：通过 getInput 访问 providedPorts()中定义的端口
            BT::Expected<std::string> msg = getInput<std::string>("message");
            if (!msg)
            {
                throw BT::RuntimeError("读取黑板中端口[message]出错: ",msg.error() );
            }
            std::cout << "机器人说: " << msg.value() << std::endl;
            return BT::NodeStatus::SUCCESS;
        }
    };

    class ThinkWhatToSay : public BT::SyncActionNode
    {
    public:
        ThinkWhatToSay(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
        { }

        static BT::PortsList providedPorts()
        {
            // 定义 输出端口(OutputPort)
            auto messagePort = BT::OutputPort<std::string>("text");
            return { messagePort };
        }

        BT::NodeStatus tick() override
        {
            // 往端口写入数据
            setOutput("text", "The answer is 42" );
            return BT::NodeStatus::SUCCESS;
        }
    };

}  // namespace DummyNodes

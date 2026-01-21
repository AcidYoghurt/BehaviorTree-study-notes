#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{

    class Action_B: public BT::SyncActionNode
    {
    public:
        // 正常的构造函数
        Action_B(const std::string& name, const BT::NodeConfig& config):
            SyncActionNode(name, config)
        {

        }

        // 获取自定义参数
        // 我们希望这个方法只在第一个 tick() 之前调用，而且仅调用一次。
        void initialize(int arg_int, const std::string& arg_str)
        {
            _arg1 = arg_int;
            _arg2 = arg_str;
        }

        // 这个例子不需要任何端口
        static BT::PortsList providedPorts()
        {
            return {};
        }


        BT::NodeStatus tick() override
        {
            std::cout << "[Action_B] 自定义参数一："<<_arg1<<",自定义参数二："<<_arg2<<std::endl;
            return BT::NodeStatus::SUCCESS;
        }

    private:
        int _arg1;
        std::string _arg2;
    };

}  // namespace DummyNodes
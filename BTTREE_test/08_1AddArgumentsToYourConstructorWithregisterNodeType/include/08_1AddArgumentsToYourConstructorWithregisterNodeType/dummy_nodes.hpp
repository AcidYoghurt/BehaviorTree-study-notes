#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{

    class Action_B: public BT::SyncActionNode
    {

    public:
        // 给构造函数传输额外的参数
        Action_B(const std::string& name, const BT::NodeConfig& config, int arg_int, std::string arg_str):
            SyncActionNode(name, config),   // 初始化父节点
            _arg1(arg_int),                 // 自定义参数1
            _arg2(arg_str)               // 自定义参数2
        {

        }

        // 这个例子不需要任何端口，但是上面使用了带config参数的构造函数，所以这里必须要有
        static BT::PortsList providedPorts()
        {
            return {};
        }


        BT::NodeStatus tick() override
        {
            std::cout<<"[Action_B] 接收到参数1: "<<_arg1<<std::endl;
            std::cout<<"[Action_B] 接收到参数2: "<<_arg2<<std::endl;
            return BT::NodeStatus::SUCCESS;
        }

    private:
        int _arg1;
        std::string _arg2;
    };

}  // namespace DummyNodes
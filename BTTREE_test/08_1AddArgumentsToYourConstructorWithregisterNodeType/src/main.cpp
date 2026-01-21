#include "behaviortree_cpp/bt_factory.h"
#include "08_1AddArgumentsToYourConstructorWithregisterNodeType/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点
    factory.registerNodeType<DummyNodes::Action_B>("Action_B", 42, "hello world");

    // 创建主树
    auto tree = factory.createTreeFromFile("../config/main_tree.xml");
    tree.tickWhileRunning();

    return 0;
}
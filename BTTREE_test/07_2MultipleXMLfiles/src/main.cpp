#include "behaviortree_cpp/bt_factory.h"
#include "07_2MultipleXMLfiles/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点
    factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");

    // 创建主树
    auto tree = factory.createTreeFromFile("../config/main_tree.xml");
    tree.tickWhileRunning();

    return 0;
}
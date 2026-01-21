#include "behaviortree_cpp/bt_factory.h"
#include "02BlackboardAndPorts/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点只用注册一次
    factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");
    factory.registerNodeType<DummyNodes::ThinkWhatToSay>("ThinkWhatToSay");

    auto tree = factory.createTreeFromFile("../config/my_tree.xml");
    tree.tickWhileRunning();
    return 0;
}

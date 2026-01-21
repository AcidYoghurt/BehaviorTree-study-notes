#include "behaviortree_cpp/bt_factory.h"
#include "05ComposeBehaviorsUsingSubtrees/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点
    factory.registerNodeType<DummyNodes::IsDoorClosed>("IsDoorClosed");
    factory.registerSimpleCondition("PassThroughDoor",std::bind(DummyNodes::PassThroughDoor));
    factory.registerNodeType<DummyNodes::OpenDoor>("OpenDoor");
    factory.registerNodeType<DummyNodes::PickLock>("PickLock");
    factory.registerNodeType<DummyNodes::SmashDoor>("SmashDoor");

    // 注册树
    auto tree = factory.createTreeFromFile("../config/my_tree.xml");

    tree.tickWhileRunning();

    return 0;
}
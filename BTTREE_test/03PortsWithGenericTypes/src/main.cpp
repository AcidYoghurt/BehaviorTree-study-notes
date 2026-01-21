#include "behaviortree_cpp/bt_factory.h"
#include "04ReactiveAndAsynchronousBehaviors/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;
    factory.registerNodeType<DummyNodes::CalculateGoal>("CalculateGoal");
    factory.registerNodeType<DummyNodes::PrintTarget>("PrintTarget");

    auto tree = factory.createTreeFromFile("../config/my_tree.xml");
    tree.tickWhileRunning();

    return 0;
}
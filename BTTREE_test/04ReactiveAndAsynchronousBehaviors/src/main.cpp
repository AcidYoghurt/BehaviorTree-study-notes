#include "behaviortree_cpp/bt_factory.h"
#include "04ReactiveAndAsynchronousBehaviors/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;
    factory.registerSimpleCondition("BatteryOK", std::bind(DummyNodes::CheckBattery));
    factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");
    factory.registerNodeType<DummyNodes::MoveBaseAction>("MoveBase");
    auto tree = factory.createTreeFromFile("../config/my_tree2.xml");


    std::cout << "--- 执行一次\n";
    auto status = tree.tickOnce();  // tickOnce让树一步一步执行，如果是tickWhileRunning，则会让树一次执行完毕
    std::cout << "--- 当前状态: " << toStr(status) << "\n\n";

    while(status == BT::NodeStatus::RUNNING)
    {
        // 睡眠以防止CPU忙等待
        tree.sleep(std::chrono::milliseconds(100));

        std::cout << "--- 执行一次\n";
        status = tree.tickOnce();
        std::cout << "--- 当前状态: " << toStr(status) << "\n\n";
    }

    return 0;
}
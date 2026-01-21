#include "behaviortree_cpp/bt_factory.h"
#include "01MyFirstTree/dummy_nodes.hpp"

int main()
{
    // 变量
    DummyNodes::GripperInterface gripper;

    /*
     * 创建行为树工厂对象
     * 作用：注册节点 + 根据 XML 创建行为树
     */
    BT::BehaviorTreeFactory factory;

    /*
     * 注册节点
     */
    // 方式一：通过 继承 SyncActionNode 来创建节点
    factory.registerNodeType<DummyNodes::ApproachObject>("ApproachObject");

    // 方式二：通过使用函数指针注册 SimpleActionNode 来创建节点。
    // 可以使用 lambda表达式 或 std::bind
    factory.registerSimpleCondition("CheckBattery", std::bind(DummyNodes::CheckBattery));
    factory.registerSimpleAction("OpenGripper", [&](BT::TreeNode&){ return gripper.open();});
    factory.registerSimpleAction("CloseGripper", [&](BT::TreeNode&)->auto{ return gripper.close();});

    /*
     * 根据 XML 创建行为树
     */
    auto tree = factory.createTreeFromFile("../config/my_tree.xml");   // 从xml文件创建行为树
    tree.tickWhileRunning();    // 给行为树发送执行信号

    return 0;
}


#include "behaviortree_cpp/bt_factory.h"
#include "08_2AddArgumentsToYourConstructorWithInitialize/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点（现在我们不会直接往构造函数扔自定义参数）
    factory.registerNodeType<DummyNodes::Action_B>("Action_B");

    // 创建主树
    auto tree = factory.createTreeFromFile("../config/main_tree.xml");

    // 定义一个visitor变量。这个变量将会帮我们初始化那些自定义变量
    auto visitor = [](BT::TreeNode* node)->void{
        // 检查 父类TreeNode的指针node 是否指向了 子类Action_B的对象
        auto action_B_node = dynamic_cast<DummyNodes::Action_B*>(node);

        if (action_B_node)
        {
            // 检查节点的name属性(为某个节点实例单独传参)
            if (action_B_node->name() == "action1")
            {
                action_B_node->initialize(69, "action1_param");
            }
            else if (action_B_node->name() == "action2")
            {
                action_B_node->initialize(100, "action2_param");
            }
        }

        // 同理，我们也可以以相同的方式检查 父类TreeNode的指针node 是否指向了 子类Action_A的对象
        // ....
    };

    tree.applyVisitor(visitor);

    // 执行树
    tree.tickWhileRunning();

    return 0;
}
#include "behaviortree_cpp/bt_factory.h"
#include "07_1MultipleXMLfiles/dummy_nodes.hpp"

int main()
{
    BT::BehaviorTreeFactory factory;

    // 注册节点
    factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");

    // 注册树（通过遍历config文件夹的xml文件来注册树）
    std::string search_directory = "../config";
    for (auto const& entry : std::filesystem::directory_iterator(search_directory))
    {
        if( entry.path().extension() == ".xml")
        {
            factory.registerBehaviorTreeFromFile(entry.path().string());
        }
    }

    // 创建主树
    std::cout << "----- MainTree tick ----" << std::endl;
    auto main_tree = factory.createTree("MainTree");
    main_tree.tickWhileRunning();

    std::cout << std::endl;

    // 也可以单独创建子树
    std::cout << "----- SubA tick ----" << std::endl;
    auto subA_tree = factory.createTree("SubTreeA");
    subA_tree.tickWhileRunning();

    return 0;
}
#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/bt_observer.h"


int main()
{
    BT::BehaviorTreeFactory factory;
    auto tree = factory.createTreeFromFile("../config/main_tree.xml");

    // 创建 TreeObserver对象
    BT::TreeObserver observer(tree);

    // 创建一个map变量，用于存放 UID ↔ fullPath 的映射关系
    std::map<uint16_t, std::string> ordered_UID_to_path;
    // 遍历打印 UID ↔ fullPath 的映射关系
    std::cout<<"遍历打印 UID ↔ fullPath 的映射关系"<<std::endl;
    for(const auto& [name, uid]: observer.pathToUID()) {
        ordered_UID_to_path[uid] = name;
        std::cout << uid << " -> " << name << std::endl;
    }

    std::cout << "----------------" << std::endl;

    // 执行树
    tree.tickWhileRunning();

    std::cout << "----------------" << std::endl;

    // observer.getStatistics：通过 fullPath 查询统计，用于看到每个节点 成功了几次？跑了几次？失败了几次？
    // 参数:节点的 fullPath（完整路径）
    const auto& last_action_stats = observer.getStatistics("last_action");
    assert(last_action_stats.transitions_count > 0);

    // 用 UID 查询统计 + 打印完整统计表
    std::cout<<"用 UID 查询统计 + 打印完整统计表"<<std::endl;
    for(const auto& [uid, name]: ordered_UID_to_path) {
        const auto& stats = observer.getStatistics(uid);

        std::cout << "[" << name
                  << "] \tT/S/F:  " << stats.transitions_count
                  << "/" << stats.success_count
                  << "/" << stats.failure_count
                  << std::endl;
    }

    return 0;
}
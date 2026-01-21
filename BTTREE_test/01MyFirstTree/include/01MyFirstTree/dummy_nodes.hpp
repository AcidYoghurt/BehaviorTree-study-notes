#pragma once

#include "behaviortree_cpp/behavior_tree.h"
#include "behaviortree_cpp/bt_factory.h"

namespace DummyNodes
{
  // 一个继承了SyncActionNode的类
  class ApproachObject : public BT::SyncActionNode
  {
  public:
    ApproachObject(const std::string& name) : BT::SyncActionNode(name, {})
    {}

    BT::NodeStatus tick() override
    {
      std::cout << "ApproachObject: " << this->name() << std::endl;
      return BT::NodeStatus::SUCCESS;
    }
  };

  // 一个普通函数
  BT::NodeStatus CheckBattery()
  {
    std::cout << "[ Battery: OK ]" << std::endl;
    return BT::NodeStatus::SUCCESS;
  }


  // 一个普通类
  class GripperInterface
  {
  public:
    GripperInterface() : _opened(true)
    {}

    BT::NodeStatus open()
    {
      _opened = true;
      std::cout << "GripperInterface::open" << std::endl;
      return BT::NodeStatus::SUCCESS;
    }

    BT::NodeStatus close()
    {
      std::cout << "GripperInterface::close" << std::endl;
      _opened = false;
      return BT::NodeStatus::SUCCESS;
    }

  private:
    bool _opened;
  };

}  // namespace DummyNodes

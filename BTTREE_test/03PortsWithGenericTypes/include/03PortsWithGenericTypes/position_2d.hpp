#pragma once
#include <behaviortree_cpp/basic_types.h>

namespace BT
{
    // 定义数据结构
    struct Pose2D
    {
        double x;
        double y;
    };

    // 定义主模板（必须）
    template <typename T>
    T convertFromString(StringView str);

    // 这是主模板的一个特化
    // Position2D 序列化为 字符串
    template <>
    inline Pose2D convertFromString<Pose2D>(StringView str) // 这是BT树推荐的写法
    {
        auto parts = splitString(StringView(str), ';');
        if (parts.size() != 2)
        {
            throw RuntimeError("非法输入");
        }
        else
        {
            Pose2D output;
            output.x     = convertFromString<double>(parts[0]);
            output.y     = convertFromString<double>(parts[1]);
            return output;
        }
    }
    // 这样设计的目的是以后还可以添加多个模板特化（类似于函数的重载，但是这两个完全不是一个东西）
    // 例如：
    // template <> int              convertFromString<int>(std::string str);
    // template <> double           convertFromString<double>(std::string str);
    // template <> std::vector<int> convertFromString<std::vector<int>>(std::string str);

    // 定义主模板（可选）
    template <typename T>
    T convertFromPosition2D(Pose2D position_2d);

    // 这是主模板的一个特化
    // 字符串 反序列化为 Position2D
    template<>
    inline std::string convertFromPosition2D<std::string>(Pose2D position_2d)
    {
        return  std::to_string(position_2d.x)+";"+std::to_string(position_2d.y);
    }
    // std::pair<double,double> convertFromPosition2D<std::pair<double,double>>(Position2D position_2d)
    // std::pair<std::vector<double>> convertFromPosition2D<std::vector<double>>(Position2D position_2d)

} // namespace BT

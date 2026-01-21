#pragma once
#include <behaviortree_cpp/basic_types.h>

namespace BT
{
    // 定义数据结构
    struct Pose2D
    {
        double x;
        double y;
        double theta;
    };

    // 定义主模板（必须）
    template <typename T>
    T convertFromString(StringView str);

    // 这是主模板的一个特化
    // Pose2D 序列化为 字符串
    template <>
    inline Pose2D convertFromString<Pose2D>(StringView str) // 这是BT树推荐的写法
    {
        auto parts = splitString(StringView(str), ';');
        if (parts.size() != 3)
        {
            throw RuntimeError("非法输入");
        }
        else
        {
            Pose2D output;
            output.x = convertFromString<double>(parts[0]);
            output.y = convertFromString<double>(parts[1]);
            output.theta = convertFromString<double>(parts[2]);
            return output;
        }
    }
} // namespace BT

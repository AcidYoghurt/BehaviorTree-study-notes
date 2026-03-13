# 1 什么是BT树

- 相比于有限状态机（FSM），BT树的区别是什么？
  - FSM 是“我现在处于什么状态？”，即 **状态驱动**
  - 行为树是“我现在该做什么任务？”，即 **任务驱动**



## 1.1 tick信号

### tick信号是什么？

- tick信号就是BT树中的流动的信号，一个tick信号被发送到树的根节点，并沿着树传播，直到到达**```叶节点（即没有分支的节点）【这里牵扯到数据结构的知识，建议去学习一下数据结构的树】```**。

- 当每个节点接收到tick信号时，都会执行一个回调函数，即**tick()**函数，tick()函数必须返回
  - SUCCESS（成功）
  - FAILURE（失败）
  - RUNNING（运行中）【异步节点才有】

  （如下所示👇）

  ```c++
  #include <behaviortree_cpp/bt_factory.h>
  
  class ApproachObject : public BT::SyncActionNode
  {
  public:
      ApproachObject(const std::string& name) : SyncActionNode(name,{})
      {
      }
  
      // 必须要重写tick()函数，这个tick()函数就是回调函数
      // 里面必定要写返回SUCCESS、FAILURE、RUNNING的逻辑
      BT::NodeStatus tick() override
      {
          std::cout << "ApproachObject: " << this->name() << std::endl;
          return BT::NodeStatus::SUCCESS;
      }
  };
  ```

  

### tick的工作原理

<img src="assets/sequence_animation-4155a892772542caf81fa16c824c91f8.svg" alt="sequence_animation-4155a892772542caf81fa16c824c91f8"  />

- 解释一下图片里面有什么？
  - 最上面的黑点：tick信号的触发源，也就是说我们触发这个BT树就是在这个黑点触发
  - 黄色的会流动的点：tick信号
  - Sequence节点：是ControlNode的一种，它按顺序执行其子节点（先执行OpenDoor，再执行Walk，再执行CloseDoor）
    - 如果子节点都成功，它也会返回 SUCCESS。
    - 如果三个子节点中有一个失败，Sequence节点就返回FAILURE
- 这张图片是怎么运行的？
  - 第一次触发将Sequence（序列节点）设置为 RUNNING 状态（变为**橙色**）。
  - 序列触发第一个子节点**OpenDoor**，执行OpenDoor的```tick()函数```，并返回 SUCCESS（变为**绿色**）。
  - 因此，第二个子节点**Walk**被触发，执行Walk的```tick()函数```，并返回 SUCCESS（变为**绿色**）。
  - 因此，第三个子节点"**CloseDoor**"被触发，执行CloseDoor的```tick()函数```并返回 SUCCESS（变为**绿色**）。
  - 当最后一个子节点**CloseDoor**完成后，整个序列Sequence节点将从运行状态切换到成功状态。



### tick的前置和后置条件

- 这里虽然说的是tick函数，但实际上 tick的前置和后置条件 是写在xml文件里面的，如

  ```xml
  <OpenDoor _skipIf="!door_closed" _onSuccess="result:=OK" _onFailure="result:=ERROR"/>
  ```

- **tick的前置和后置条件** 其实就是节点的 **预处理** 和 **后处理**：
  
  - **前置条件**：在节点的`tick()`执行之前（Pre）自动运行
  - **后置条件**：在节点的`tick()`执行之后（Post）自动运行



#### 前置条件

| 名称           | 描述                                                         |
| -------------- | :----------------------------------------------------------- |
| **_skipIf**    | 如果条件为真，跳过此节点，并返回 SUCCESS                     |
| **_failureIf** | 如果条件为真，跳过此节点，并返回 FAILURE                     |
| **_successIf** | 如果条件为真，跳过此节点，并返回 SUCCESS                     |
| **_while**     | 如果条件为真，会tick节点，并且返回节点返回的值<br />如果条件由真变假，会**中断 RUNNING 节点**，并返回 SUCCESS<br />如果条件为假，跳过此节点，并返回 SUCCESS |

例如：

这是一个序列，节点依次执行：

- 先执行MoveBase，MoveBase有一个输入端口target和一个输出端口return（这里还没讲，在之后的2.2会讲，这里理解为节点的输入和输出）
- MoveBase执行完成后，如果返回的error_code为1,则执行RecoveryOne，否则跳过RecoveryOne
- RecoveryOne节点返回 SUCCESS（执行成功和跳过都会返回 SUCCESS），如果error_code为2,则执行RecoveryTwo，否则跳过RecoveryTwo

![1.1-1](assets/1.1-1.svg)



#### 后置条件

| 名称           | 描述                                      |
| -------------- | ----------------------------------------- |
| **_onSuccess** | 如果节点返回 SUCCESS，执行脚本            |
| **_onFailure** | 如果节点返回 FAILURE，执行脚本            |
| **_post**      | 如果节点返回 SUCCESS 或 FAILURE，执行脚本 |
| **_onHalted**  | 如果 RUNNING 节点被停止，执行脚本         |

例如：

左边是行为树，右边的单独的MoveBase是对左边的树中的MoveBase节点的声明

这里只讲解这个MoveBase：

- MoveBase节点执行完毕后，如果返回 SUCCESS，则会改变黑板中的result变量的值为OK
- 如果返回 FAILURE，则会改变黑板中的result变量的值为ERROR
- 这个result的意义就是告诉后面执行的节点：导航是否成功

![1.1-2](assets/1.1-2.svg)



## 1.2 同步节点与异步节点

我们必须要理解两个主要概念，这样才能更好地设计出响应式行为树：

- BT.CPP 上下文中 **"并发"** 与 **"并行"** 的区别。

- **"异步"** 动作与 **"同步"** 动作的差异。

### 并发与并行

> [!NOTE] 
>
> **什么是并发和并行？**
>
> - **并发** 是指两个或多个任务可以在同一段时间段内运行。（但是如果你学习过操作系统就知道，并发是同一个核心执行多个任务，在微观上它们其实是多个任务交替执行。这就意味着任务A阻塞的话任务B必定会被阻塞）
>
> - **并行** 是多个核心运行不同的任务。（这就意味着如果任务A在核心A运行，任务B在核心B运行，当任务A被阻塞时任务B并不会受到影响）

1. **BT.CPP是以什么方式运行的？**

   BT.CPP 会**并发**执行所有节点。换句话说：
   - 树执行引擎是**单线程**。
   - 所有 `tick()` 方法都是**顺序**执行的。
   - 如果任何 `tick()` 方法阻塞，整个执行流程将被阻塞。



2. **那么，既然BT.CPP是以并发来执行是一个既定事实，我们就应该通过```并发```和```异步```执行来实现响应式行为，也就是说：**

   - 一个执行时间较长的动作应尽快返回 RUNNING 状态，而不应该一直阻塞BT.CPP的主线程。**（我们可以想一下，当我们的主线程一直被一个程序阻塞时，如果我们的代码里面还写了这个程序的监听逻辑和中断逻辑，那么这两个逻辑都无法运行）**

   - 当我们使用**异步**时，该动作会发送RUNNING状态给树执行器（即告诉树执行器已启动并需要更多时间来返回 SUCCESS 或 FAILURE 状态）。我们需要轮询调用该节点以确认状态是否改变。


   - 但是如果该动作是在一次 Tick 中无法非阻塞执行、也无法被安全中断，那么就需要把这个任务委托给**另一个进程**（使用进程间通信）或**另一个线程**。




### 同步与异步

1. 一个异步节点是：

   - 在调用时，可以返回 RUNNING, SUCCESS, FAILURE。

   - 在调用方法 `halt()` 时，可以尽快停止。




2. 当您的树执行一个返回 RUNNING 的异步动作时，该状态通常会```向回传播``` ，整个树被视为处于 RUNNING 状态。举个例子：

   - 现在的状况是："ActionE"是异步的并且处于 RUNNING 状态；

   - 当一个节点处于 RUNNING 状态时，通常其父节点也会返回 RUNNING。
     - 因为 **向回传播**，整个树都会处于 RUNNING状态


   ![tree in running state](assets/RunningTree-6247b58f3119ffcc695094305dfd07c7-1767340271024-3.svg)





### 多线程的问题

> [!WARNING] 
>
> 早期用“新线程 = 异步 Action”是个误区：
>
> 它既增加并发复杂度，又没有真正解决行为树对可控、中断执行的要求。

原因：

- **访问黑板时引入了线程安全问题**：Blackboard 原本假设是在 Tick 线程中被访问的，一旦你在 Action 里开线程，就引入了**并发读写问题**。
- **你很可能根本不需要新线程**：作者反对这种思想 “我这个动作要等 500ms，那我就开个线程吧”。
  - BT的正确做法：**非阻塞Tick**、状态保存在节点内部、多次 Tick 逐步推进
  - **举个例子**：当我们写ros2中调用service的代码时
    - **错误做法**：假设我们不知道ros2的service调用有 **同步调用** 和 **异步调用**，而我们就用了同步调用，此时我们发现这个同步调用会阻塞主线程，然后我们就新开一个线程来运行这个同步service调用。**但是这个操作本身就是错误。**
    - **正确做法**：在 tick() 函数里面使用 **ros2的异步service调用**```（非阻塞Tick）```，ros2会帮我们管理service调用，我们只需要轮询查询service是否完成。

- **线程并不会自动让 Action 真正“异步”**：当我们对放入线程的Action调用halt()函数来停止程序时，但是线程还在运行，这就可能遇见 僵尸线程、已被 halt的Action仍然产生副作用、难以复现的并发bug 等问题



## 1.3 节点类型

###  1.3.1 ControlNode（控制节点）

#### 1.3.1.1 ControlNode概述

- 它们做什么？

  > 根据**子节点的返回结果**和**自身规则**，决定执行流程。
  >
  > 比如上面的Sequence节点就是控制节点，只有在Sequence节点的三个子节点都返回成功（子节点返回的结果），Sequence节点才会返回成功（自身规则）

- 这一类节点的子节点可以有多少个：```1-N个```

- 典型返回逻辑：
  - **Sequence**：按顺序执行子节点，所有子节点返回成功，ControlNode才返回成功
  - **Fallbacks**：从左往右依次执行节点，当有一个子节点返回成功，ControlNode就返回成功，如果第一个子节点返回失败就尝试第二个，第二个子节点返回失败就尝试第三个...全都返回失败ControlNode才返回失败

  

#### 1.3.1.2具体有什么节点？

<p align="center">具体节点如下图所示👇</p>

<img src="assets/image-20251229224720939.png" alt="image-20251229224720939" style="zoom:50%;" />

> ``1.Sequence类节点``
>
> - 目前BehaviourTree提供了三种Sequence类节点类型：
>   - Sequence（序列）
>   - ReactiveSequence（响应式序列）
>   - SequenceWithMemory（带记忆的序列）
> - 它们都遵循以下规则：
>   - 在触发第一个子节点之前，节点状态变为 **RUNNING**。
>   - 如果一个子节点返回 **SUCCESS**，它将触发下一个子节点。
>   - 如果**最后一个**子节点也返回 **SUCCESS**，所有子节点都会停止，并且序列返回 **SUCCESS**。
>   - 如果其中一个子节点返回 **FAILURE** ，所有子节点都会停止，并且序列返回 **FAILURE**。
> - 三种控制节点之间的差异：
>   - **重启**:表示整个序列将从列表的第一个子节点重新开始。
>   - **再次触发**：表示下次触发序列时，将再次触发相同的子节点。已经返回 SUCCESS 的先前兄弟节点不会再次触发。
>
> | 控制节点的类型                     | 子节点返回 FAILURE | 子节点返回 RUNNING |
> | ---------------------------------- | :----------------: | :----------------: |
> | Sequence（序列）                   |        重启        |      再次触发      |
> | ReactiveSequence（响应式序列）     |        重启        |        重启        |
> | SequenceWithMemory（带记忆的序列） |      再次触发      |      再次触发      |
>
> > ```(1)Sequence（序列）```
> >
> > ![Sequence](assets/Sequence.svg)
> >
> > - 没有什么好说的，只具有Sequence类节点中最基本的属性
>
> > ```(2)ReactiveSequence（响应式序列）```
> >
> > ![ReactiveSequence](assets/ReactiveSequence.svg)
> >
> > - `isEnemyVisible` ：**同步** 条件，具有 **SUCCESS** **FAILURE** 状态
> >   - 如果执行成功返回 SUCCESS（即能看见敌人），就执行`ApproachEnemy`
> >   - 如果执行失败并返回 FAILURE（即看不见敌人），```ReactiveSequence```返回 FAILURE。
> > - `ApproachEnemy` ：**异步** 动作，具有 **SUCCESS** **FAILURE** **RUNNING** 状态
> >   - 在最终完成之前一直返回 RUNNING 状态，或者返回 FAILURE，此时 ```ReactiveSequence``` 就会重新执行子序列（即重新轮流执行 isEnemyVisible 和 ApproachEnemy）。
> >   - 返回 SUCCESS 时，```ReactiveSequence```返回 SUCCESS
>
> > ```(3)SequenceWithMemory（带记忆的序列）```
> >
> > - 这是一个必须仅访问地点 A、B 和 C 一次的巡逻代理/机器人。
> >   - 假设 **GoTo(A)** 执行成功
> >   - 如果动作 **GoTo(B)** 失败，**GoTo(A)** 将不会再次被触发。
> >   - 如果动作 **GoTo(C)** 失败，**GoTo(A)** 和 **GoTo(B)** 将不会再次被触发。
> > - 另一方面，**isBatteryOK** 必须在每个触发时进行检查，因此其父节点必须是 `ReactiveSequence`。
> >
> > ![SequenceWithMemory](assets/SequenceWithMemory.svg)
> >



> ```2.Fallbacks节点（备选方案节点）```
>
> - 目前BehaviourTree提供了2种Fallbacks类节点类型：
>
>   - Fallback（备选方案节点）
>
>   - ReactiveFallback（响应式备选方案节点）
>
> - 它们遵循以下规则：```【一个不行，就试下一个，直到成功为止】```
>
>   - 在触发第一个子节点之前，节点状态变为 **RUNNING**。
>   - 如果一个子节点返回 **FAILURE**，将触发下一个子节点。
>   - 如果最后一个子节点也返回 **FAILURE** ，所有子节点都会停止，并且回退返回 **FAILURE** 。
>   - 如果一个子节点返回 **SUCCESS** ，它就会停止并返回 **SUCCESS** 。所有子节点都会停止。
>
> - 两种节点的差异：
>
>   | 控制节点的类型                         | 子节点返回 RUNNING |
>   | -------------------------------------- | :----------------: |
>   | Fallbacks（备选方案节点）              |      再次触发      |
>   | ReactiveFallback（响应式备选方案节点） |        重启        |
>
>   - **重启**:表示整个序列将从列表的第一个子节点重新开始。
>
>   - **再次触发**：表示下次触发序列时，将再次触发相同的子节点。已经返回 SUCCESS 的先前兄弟节点不会再次触发。
>
> > ```(1)Fallbacks（备选方案节点）```
> >
> > ![Fallbacks](assets/Fallbacks.png)
> >
> > - 这个图有4个子节点：
> >   - IsDoorOpen?（条件节点）：门是否开着？开着返回SUCCESS，不然返回FAILURE
> >   - OpenDoor（动作节点）：直接推开门（不解锁门）
> >   - UnlockDoor（动作节点）：尝试解锁再开门
> >   - SmashDoor（动作节点，兜底）：把门砸开
> > - 当其中一个子节点返回SUCCESS，后面的子节点都不需要执行
> > - 当所有的子节点都返回FAILURE，Fallback节点返回FAILURE
>
> > ```(2)ReactiveFallback（响应式备选方案节点）```
> >
> > ![ReactiveFallback](assets/ReactiveFallback.png)
> >
> > - 这个图有3个子节点：
> >   - areYouRested?（条件节点）：你是否休息好了？休息好了返回SUCCESS，不然返回FAILURE并执行 Timeout(8hrs)节点
> >   - Timeout(8hrs)（装饰节点）：给子节点设定一个时间限制。如果 Sleep子节点 执行超过了 8小时，强制停止并返回 SUCCESS。
> >     - Sleep（动作节点）：睡觉。
> > - 当其中一个子节点返回SUCCESS，后面的子节点都不需要执行
> > - 当所有的子节点都返回FAILURE，Fallback节点返回FAILURE



### 1.3.2 DecoratorNode（装饰节点）

#### 1.3.2.1 DecoratorNode概述

- 它们做什么？

  > 改变其子节点返回的结果

- 这一类节点的子节点可以有多少个：```1个```

  

#### 1.3.2.2 具体有什么节点？

> ```1.Inverter（取反器）```
>
> - **行为**：（类似于非门）
>   - 子节点返回SUCCESS时，自己返回FAILURE
>   - 子节点返回FAILURE时，自己返回SUCCESS
>   - 子节点返回RUNNING时，自己也返回RUNNING

> ```2.ForceSuccess（强制成功）```
>
> - **行为**：
>
>   - 子节点返回SUCCESS或FAILURE时，自己都返回SUCCESS
>
>   - 子节点返回RUNNING时，自己也返回RUNNING

> ```4.Repeat（重复执行）```
>
> ```xml
> <Repeat num_cycles="3">
>     <!-- 子节点 -->
> </Repeat>
> ```
>
> - **参数**：num_cycles，表示要重复执行的次数
>
> - **行为**：
>
>   - Repeat会重复执行子节点 **num_cycles** 次数
>   - 子节点必须执行**num_cycles**次并全部返回SUCCESS，自己才返回SUCCESS
>   - 子节点 **任何一次** 执行返回FAILURE时，自己返回FAILURE
>
>   - 子节点返回RUNNING时，自己也返回RUNNING

> ```5.RetryUntilSuccessful（失败重试）```
>
> ```xml
> <RetryUntilSuccessful num_retry="3">
>     <!-- 子节点 -->
> </RetryUntilSuccessful>
> ```
>
> - **参数**：num_retry，表示最多重新尝试的次数
>
> - **行为**：
>
>   - Repeat**最多**尝试 **num_retry** 次
>   - 子节点 **任何一次** 执行返回SUCCESS时，自己返回SUCCESS
>   - 如果子节点重新尝试**num_cycles**次后全部返回FAILURE，自己才返回FAILURE
>
>   - 子节点返回RUNNING时，自己也返回RUNNING

> ```6.KeepRunningUntilFailure（一直跑，直到失败）```
>
> - **行为**：
>
>   - 子节点返回FAILURE时，自己返回FAILURE
>
>   - 子节点返回SUCCESS或RUNNING时，自己也返回RUNNING
>
>   ```(也就是说，只有当子节点一直循环跑，直到子节点返回失败时，KeepRunningUntilFailure才会返回失败)```

> ```7.Delay（延迟执行）```
>
> ```xml
> <Delay delay_msec="1000">
>     <!-- 子节点 -->
> </Delay>
> ```
>
> - **参数**：delay_msec，表示延时的时间(毫秒)
>
> - **行为**：
>   - 延时时间未到，不执行子节点并返回RUNNING
>
>   - 延时时间到了，触发子节点
>   - 执行子节点时，返回 child 的状态（SUCCESS/FAILURE/RUNNING）

> ```8.RunOnce（只跑一次）```
>
> - 用于当你希望子节点只执行一次的情况
>
> - **行为**：
>   - 第一次：正常触发子节点
>   - （第一次）子节点 完成后：
>     - `then_skip = TRUE`（默认）→ **以后直接跳过这个子节点**，也就是说第二三四...次RunOnce节点直接返回SUCCESS
>     - `then_skip = FALSE` → **不再执行子节点**，但是永远返回第一次的结果

> ```9.Precondition（这是什么节点？）```
>
> ```xml
> <Precondition if="判断条件" else="要返回的状态">
>     <!-- 子节点 -->
> </Precondition>
> ```
>
> - 用于在 **Tick 子节点之前检查一个条件**，决定是否允许子节点执行。
>
> - **参数**：
>
>   - if
>
>     - 从黑板中读取的条件表达式
>     - 当条件为 `true` 时，允许 Tick 子节点
>
>   - else
>
>     - 当条件为 `false` 时，本节点直接返回的状态
>
>     - 常见值：`FAILURE`、`SUCCESS`、`RUNNING`



### 1.3.3 ConditionNode（条件节点）

```xml
<Condition ID="IsBatteryOK"/>
```

- 它们做什么？

  > 它们是行为树里的 **布尔判断节点**

- **参数**：ID，用于指定该Condition的名称

- 这一类节点的子节点可以有多少个：```0个```

- **特点**：
  
  - 只读，不写
  - 只能 读取传感器, 查询 blackboard, 查看内部状态
  - 返回2种状态之一：SUCCESS（条件满足）, FAILURE（条件不满足）
  
  > [!IMPORTANT]
  >
  > ConditionNode是根据**ID**来注册，不像其他节点是根据**标签名**来注册：
  >
  > - 在xml文件定义节点：
  >
  > ```xml
  > <Condition ID="IsBatteryOK"/>
  > ```
  >
  > - c++节点注册时：
  >
  > ```c++
  > factory.registerNodeType<IsBatteryOK>("IsBatteryOK");



### 1.3.4 ActionNode（行为节点）

#### 1.3.4.1 ActionNode概述

- 它们做什么？

  > 会直接和系统交互，也就是写驱动实体的代码（如控制机械臂的代码）

- 这一类节点的子节点可以有多少个：```0个```

- 特点：
  - 有同步节点和异步节点
  - 返回三种状态之一：SUCCESS（同步、异步都有）, FAILURE（同步、异步都有）, RUNNING（异步节点才有）

#### 1.3.4.2 具体有什么节点？

> ```1.SyncActionNode（同步动作节点）```
>
> - 一次 tick 就能完成，并且只返回```SUCCESS```或```FAILURE```
> - **典型场景：**
>   - 打印日志
>   - 赋值
>   - 读黑板
>   - 快速判断

> ```2.StatefulActionNode（有状态动作节点）【异步节点】```
>
> - **特点**：
>   - 不阻塞 tick
>   - 行为持续一段时间，返回```SUCCESS```或```FAILURE```或```RUNNING```
>   - 支持被halt()函数中断
>   - 可能会因为计算量大等阻塞树主线程
> - **典型场景：**
>   - ros2的service调用

>```3.AsyncThreadedAction（多线程异步动作节点）【异步线程】```
>
>- **特点：**
>
>  - 新开一个后台线程来跑程序
>
>  - 行为树主线程不被阻塞
>
>- **典型场景：**
>  - ros2的service调用

> ```4.CoroActionNode（协程动作节点）【异步节点】```
>
> - 想用 **同步写法** 表达异步逻辑

> ```5.Script（脚本节点）【一个特殊节点】```
>
> ```xml
> <Script code="a:= 3; b:= a + 1" />
> ```
>
> - **参数**：code，是一段在节点被Tick时立即执行的**脚本**，用于对黑板变量进行读写和简单计算。
>
> - **特点：**
>- **这个节点不需要被实现，BT树内部已经帮我们实现了**
>   - 用于修改黑板中的变量
>   
>- 立即返回 SUCCESS



## 1.4 树的ID元属性和节点的name元属性

### 规则

- **规则1**：只有 `BehaviorTree` 和 `SubTree` 才用 `ID`
  - **BehaviorTree ID="..."**：定义一棵树
  - **SubTree ID="..."**：引用一棵树
- **规则2**：任何 ```TreeNode```（控制节点 / 叶子节点）都可以有 `name`

- **规则3**：`ID` 和 `name` 完全是两个不同的东西
  - `ID`：表示你是谁**（树）**，每个ID在整棵树中都只能是唯一（包括带子树的树）
  - `name`：表示你叫啥**（这个节点实例）**，name属性可以重复，可以省略，不参与执行逻辑



### 易混淆点

| XML 字段              | 作用对象   | 语义                |
| --------------------- | ---------- | ------------------- |
| `BehaviorTree ID="X"` | 行为树定义 | 这棵树叫 X          |
| `SubTree ID="X"`      | 子树节点   | 我要调用名为 X 的树 |
| `name="xxx"`          | 节点实例   | 这个节点实例叫 xxx  |



- 对于```BehaviorTree```，只有 ID 这一元属性
  - 这里ID表示这棵行为树在 XML 文档中的**唯一标识**
  - 用于：
    - 在C++文件中注册树：BehaviorTreeFactory::createTree("ID")
    - 被 **SubTree** 节点引用
    - 区分多棵行为树定义（这ID在同一个 XML 文档**（BehaviorTreeFactory 作用域）**内是唯一标识，
       不能与任何其他 BehaviorTree 的 ID 冲突**（包括被当作子树使用的行为树）**。）
- 对于```TreeNode```，只有 name 这一元属性
  - 这里的 `name` 表示：
    - 该节点**实例**的名字
    - 用于：
      - 调试输出
      - Groot 可视化
      - 日志 / 状态监控
  - name 不参与行为逻辑
  - name 不参与 blackboard / ports
  - name 是**可选**的。当我们没有指定节点的name时，系统会自动帮我们生成name，形式是```<节点类型>::<递增编号>```
- 对于```SubTree```，有 ID 和 name 两个属性
  - SubTree 本质上是一个 **TreeNode**
    - 因此它具有 **name属性**
    - **name** 的语义与其他节点完全一致（都是节点实例名）
  - SubTree 在**语义上**代表**一棵 BehaviorTree 的调用**
    - 因此它**必须**具有一个 **ID属性**
    - 这里的 ID 表示：
      - 被引用的 BehaviorTree 的 ID
      - 即该 SubTree 节点在运行时要执行哪一棵行为树



- 为了区分这些易混淆点，举个例子

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree">
      <!-- 主树 -->
      <BehaviorTree ID="MainTree">
          <Sequence>
              <Fallback>
                  <AlwaysFailure name="failing_action"/>
                  <SubTree ID="SubTreeA" name="mysub"/>
              </Fallback>
              <AlwaysSuccess name="last_action"/>
          </Sequence>
      </BehaviorTree>
  
      <!-- 子树A -->
      <BehaviorTree ID="SubTreeA">
          <Sequence>
              <AlwaysSuccess name="action_subA"/>
              <SubTree ID="SubTreeB" name="sub_nested"/>
              <SubTree ID="SubTreeB" />
          </Sequence>
      </BehaviorTree>
  
      <!-- 子树A的子树B -->
      <BehaviorTree ID="SubTreeB">
          <AlwaysSuccess name="action_subB"/>
      </BehaviorTree>
  </root>
  ```

  <p style="text-align:center; color:red;">下面我们来尝试解读一下这些树和节点👇</p>

  - **BehaviorTree（树）**

    例如上面代码中：

    ```xml
    <!-- 主树 -->
    <BehaviorTree ID="MainTree">
        <!-- 节点 -->
    </BehaviorTree>
    
    <!-- 子树A -->
    <BehaviorTree ID="SubTreeA">
        <!-- 节点 -->
    </BehaviorTree>
    
    <!-- 子树B -->
    <BehaviorTree ID="SubTreeB">
        <!-- 节点 -->
    </BehaviorTree>
    ```

    - **含义**：`BehaviorTree` 用于**定义一棵行为树**，其 `ID` 是该行为树在 XML 文档（或同一 BehaviorTreeFactory 作用域）内的**唯一标识**，用于创建或被 `SubTree` 引用。
    - **易混淆点**：name属性可以重复
      - **误解**：子树是嵌套在主树里的，因此子树的 `ID` 只需要在各自子树内部唯一。
      - **正解**：所有 `BehaviorTree` 定义在语义上是**平级的**，无论是否作为子树使用，它们的 `ID` 都必须在整个 XML / Factory 作用域内唯一，不能相互冲突。

  - **TreeNode（普通节点）**

    例如上面代码中：

    ```xml
    <Sequence name="main_sequence">
        <!-- 子节点 -->
    </Sequence>
    
    <Fallback>
        <!-- 子节点 -->
    </Fallback>
    
    <AlwaysSuccess name="action_ok"/>
    <AlwaysFailure name="action_fail"/>
    ```

    - **含义**： `TreeNode` 表示行为树中**实际参与执行的节点实例**，`name` 是该节点实例的**人类可读标识**，主要用于调试、日志和可视化。

    - **易混淆点**：

      - **误解**：`name` 是节点的唯一标识，必须唯一，且会影响行为逻辑。

      - **正解**：`name` 只是节点实例名，可以重复、可以省略，不参与执行逻辑语义上，也不参与 blackboard 或端口计算。

  - **SubTree（子树引用节点）**

    例如上面代码中：

    ```xml
    <SubTree ID="SubTreeA" name="mysub"/>
    <SubTree ID="SubTreeB"/>
    ```

    - **含义**：`SubTree` 是一种特殊的 `TreeNode`，用于在当前行为树中**引用并执行另一棵已定义的 `BehaviorTree`**；
       其中 `ID` 指向被引用的 `BehaviorTree.ID`，`name` 是该子树节点实例的名字。

    - **易混淆点**：

      - **误解**：`SubTree` 上的 `ID` 是这个节点本身的 ID。**（节点不能有ID！！！）**

      - **正解**：

        `SubTree.ID` 不是节点身份，而是**被引用行为树的 ID**；

        子树节点本身的身份仍然只由 `name`（或系统生成名）表示。

        其中有一个没有name属性的SubTree节点，系统会自动生成name：```<节点类型>::<递增编号>```



## 1.5 节点中的数值运算

### 赋值运算符

> ```:=``` ：如果黑板中被赋值的条目**存在**则直接赋值，如果黑板中**不存在**该条目则创建一个新条目再赋值
>
> ```=``` ：如果黑板中被赋值的条目**存在**则直接赋值，如果黑板中**不存在**该条目则抛出异常

示例：

```xml
param_A := 42
param_B = 3.14
message = 'hello world'
A:= 42; B:=24语义上
```

结果：

- 第一行将数字 42 赋值给黑板条目 **param_A**
- 第二行将数字 3.14 赋值给黑板条目 **param_B**
- 第三行将字符串"hello world"赋值给黑板条目 **message**

- 第四行使用 **分号** 在单个节点中添加多个条目

用Script来显示的话就是：

```xml
<Script code=" param_A :=42 " />
<Script code=" param_B = 3.14 " />
<Script code=" message = 'hello world' " />
<Script code=" A:= 42; B:=24 " />
```



### 算术运算符和括号

> BT树支持以下操作符：
>
> | 操作符 | 赋值操作符 | 描述 |
> | ------ | ---------- | ---- |
> | +      | +=         | 加   |
> | -      | -=         | 减   |
> | *      | *=         | 乘以 |
> | /      | /=         | 除以 |
>
> > [!WARNING]
> >
> > **加法运算符** 是唯一一个也适用于字符串（用于连接两个字符串）的运算符

示例：

```xml
param_A := 7
param_B := 5
param_B *= 2
param_C := (param_A * 3) + param_B
```

结果：`param_B` 的结果是 10，`param_C` 是 31。



### 十六进制数和按位运算符

> [!WARNING]
>
> 这些操作符只有在值为整数时才有效，否则会抛出异常！

> BT数支持的运算符：
>
> | 一元运算符 | 描述 |
> | ---------- | ---- |
> | ~          | 否定 |
>
> | 二元运算符 | 描述     |
> | ---------- | -------- |
> | \|         | 按位或   |
> | &          | 按位与   |
> | ^          | 按位异或 |

示例：

```xml
value:= 0x7F			<!--即二进制 0111 1111-->
val_A:= value & 0x0F	<!--即二进制 0111 1111 & 0000 1111 = 0000 1111，转换为16进制为0x0F-->
val_B:= value | 0xF0	<!--即二进制 0111 1111 | 1111 0000 = 1111 1111，转换为16进制为0xFF-->
```

结果：`val_A` 的值是 0x0F（或 15）；`val_B` 是 0xFF（或 255）。



### 逻辑运算符和比较运算符

> 这是返回**bool值**的操作符
>
> | 操作符                                              | 描述                     |
> | --------------------------------------------------- | ------------------------ |
> | true/false                                          | 布尔值。可分别转换为1和0 |
> | `&&`                                                | 逻辑和                   |
> | `||`                                                | 逻辑或                   |
> | `!`                                                 | 否定                     |
> | `==`                                                | 相等                     |
> | `!=`                                                | 不等式                   |
> | `<`                                                 | 更少                     |
> | `<=`                                                | 小于等于                 |
> | `>`                                                 | 更大                     |
> | `>=`                                                | 大于等于                 |
> | ```(条件) ? 条件为true的结果 : 条件为false的结果``` | 三元运算符               |

示例：

```xml
val_A := true
val_B := 5 > 3
val_C := (val_A == val_B)
val_D := (val_A && val_B) || !val_C
val_B = (val_A > 1) ? 42 : 24 <!--三元运算符-->
```

结果（按顺序执行）:

- val_A返回true
- val_B返回true
- val_C返回true
- val_D返回true
- val_B返回24（因为val_A为true，即1。因为1>1是错的，所以条件为**假**，所以结果为24）



### 布尔值

> [!TIP]
>
> BT树的bool型只能用**全小写**：```true```、```false```
>
> 其他的如```True```, ```False```, ```TRUE```, ```FALSE``` 都**不可以**

- 布尔值可以是 `true` 或 `false` 它们分别保存到黑板中为 `1` 和 `0`

- 逻辑 `!` 运算符适用于布尔字面量。 `!false` 等同于 `true`。

- 当我们使用布尔值时，我们可以：

  - 直接使用变量，如

    ```xml
    <Precondition if="val_A" else="FAILURE">
    ```

  - 与bool值相比较，如

    ```xml
    <Precondition if="val_A == true" else="FAILURE">
    ```

  - 与 **int型** 的 `1` 和 `0` 相比，如

    ```xml
    <Precondition if="val_A == 1" else="FAILURE">
    ```

    

# 2 基础教程

## 2.1 创建第一个行为树

### 2.1.1 创建自己的ActionNodes（无端口）

#### 方式一：继承 SyncActionNode（同步ActionNode）

```c++	
#include <behaviortree_cpp/bt_factory.h>

// 自定义SyncActionNode的示例（同步ActionNode）
class ApproachObject : public BT::SyncActionNode
{
public:
    // 任何 TreeNode 实例都有一个name，用来给人阅读的
    ApproachObject(const std::string& name) : SyncActionNode(name,{})
    {
    }

    // 必须要重写tick()函数，这是真正干活的代码
    // tick()函数必须要返回一个 NodeStatus ，即 RUNNING、SUCCESS 或 FAILURE
    BT::NodeStatus tick() override
    {
        std::cout << "ApproachObject: " << this->name() << std::endl;
        return BT::NodeStatus::SUCCESS;
    }
};
```



#### 方式二：依赖注入

##### (1)什么是依赖注入？

>[!TIP]
>
>理解依赖注入：https://zhuanlan.zhihu.com/p/67032669

1. 不使用依赖注入的写法：

   - 假设我写了一个类：

     ```c++
     class DoorController
     {
     public:
       void tick()
       {
         motor.open();   // ❌ 里面写死了用哪个 motor
       }
     
     private:
       Motor motor;	// 这里如果要换成 FakeMotor / SimMotor / RemoteMotor，就要更改代码
     };❌
     ```

   - **问题**：
     - `DoorController` **强依赖** `Motor`**【强耦合】**
     - 逻辑和“具体实现”绑死了


<p align="center">那么怎么解决这个耦合太强的问题呢？👇</p>



2. 使用依赖注入的写法：

   - **核心思想**：不要在类内部创建依赖，而是从外部“注入”  ```对于上面来说，我们要改写就应该注入电机，而不是在类里面写死电机```


   - 假设我改写上面的类：

     - 第一步：定义抽象接口

       ```c++
       // 定义一个接口（抽象类），在C++中这个类不关心具体实现，只是一个模板
       class MotorInterface
       {
       public:
         virtual ~MotorInterface() = default;
         virtual void open() = 0;
       };
       ```

     - 第二步：根据抽象接口来具体实现

       ```c++
       // 具体实现1：真实电机
       class Motor : public MotorInterface
       {
       public:
         void open() override { 
             std::cout << "Real motor"<<std::endl; 
         }
       };
       
       // 具体实现2：假电机
       class FakeMotor : public MotorInterface
       {
       public:
         void open() override {
             std::cout << "Fake motor"<<std::endl; 
         }
       };
       
       // 具体实现3：模拟电机
       class SimMotor : public MotorInterface
       {
       public:
         void open() override { 
             std::cout << "Sim motor"<<std::endl; 
         }
       };
       ```
     
     - 第三步：依赖注入**（在构造函数注入）**
     
       > `关键`：父类指针指向子类对象
     
       ```c++
       class DoorController
       {
       public:
         DoorController(MotorInterface* motor): motor_(motor) {}
       
         void tick()
         {
         	//只依赖MotorInterface这个接口，里面有open()函数就行，不管这个具体实现到底是什么
           motor_->open();	
         }
       
       private:
         MotorInterface* motor_;	// MotorInterface是Motor的接口，也就是Motor的抽象类
       };
       ```
     
     - 第四步：在 main函数 创建 DoorController 的具体实例并完成注入
     
       ```c++
       int main(){
           SimMotor sim;				// 一个具体的 Motor
       	DoorController ctrl(sim);   // 注入 SimMotor
       
           FakeMotor fake;
       	DoorController ctrl(fake);  // 注入 FakeMotor
       }
       ```
     
       
     




##### (2)更极端、更灵活的依赖注入：函数指针

>[!TIP]
>
>这里涉及到lambda表达式，最好先补一下：https://blog.csdn.net/m0_60134435/article/details/136151698

现在再往前走一步：**如果我连“类”都不想依赖，只想依赖一个“行为”？**

换句话说：“**给我一个函数，我调用它就行了**”

- **BT节点需要什么样的函数？**

  >[!NOTE]
  >
  >对于BT树来说，BT树的每一个节点本质上就是：一个 tick() 返回 NodeStatus 的东西

  那么，BT树需要一个什么样的函数呢？

  ```c++
  // 传入参数：self 引用当前执行该函数的 TreeNode 实例，用于访问 Blackboard 或配置参数。
  // 返回：BT::NodeStatus 类型
  BT::NodeStatus myFunction(BT::TreeNode& self)
  {
      std::cout << "Hello BehaviorTree!" << std::endl;
      return BT::NodeStatus::SUCCESS;
  }
  ```


- **如何把函数变成 BT 节点？**

  



### 2.1.2 使用 XML 动态创建树

- 我们来用XML语言描述这么一个行为树：

![01tree](assets/01tree.svg)

- 变为XML语言`conifg/my_first_tree.xml`：

  ```xml
  <root BTCPP_format="4" >
      <BehaviorTree ID="MainTree">
          <Sequence name="root_sequence">             <!--父节点-->
              <CheckBattery   name="check_battery"/>  <!--子节点1，name属性可以是任意值，用来给人看的，但是不能重名-->
              <OpenGripper    name="open_gripper"/>   <!--子节点2-->
              <ApproachObject name="approach_object"/> <!--子节点3-->
              <CloseGripper   name="close_gripper"/>  <!--子节点4-->
          </Sequence>
      </BehaviorTree>
  </root>
  ```
  
    - `<root>`标签 ：整个 XML 行为树文件的“容器”，相当于 `main()`，只能有一个。
      - BTCPP_format 属性：表示**XML文件使用的BehaviorTree.CPP格式版本**，用于向前/向后兼容
  
    - `<BehaviorTree>`标签：一棵“可执行的行为树定义”，一个XML文件里可以定义多棵BehaviorTree
      - ID属性 ：该行为树的**标识符**，```同一个XML文件里不能重复```
  
    - `<Sequence>`标签：BT树里面定义的节点
      - name属性: 该 Sequence 节点的“实例名”，``` 同一棵树中必须唯一```
  
    - `<CheckBattery> <OpenGripper> <ApproachObject> <CloseGripper>`标签：程序员自定义的节点
      - name属性：这些自定义节点的“实例名”，```同一棵树中必须唯一```
  
- 然后使用C++代码来描述，这里要定义几个文件：

  - include/dummy_nodes.hpp

    ```c++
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
    
    ```

  - src/main.cpp

    ```c++
    #include "behaviortree_cpp/bt_factory.h"
    #include "MyFirstTree/dummy_nodes.hpp"
    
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
    ```
  
    
  




> [!IMPOrTANT] 
>
> **XML中的行为树的节点怎么跟C++文件对应起来呢？**
>
> - cpp文件中的注册节点函数里，有一个ID参数，这个ID参数就对应xml文件里面节点标签，如下图所示👇
> - cpp文件中注册的一个节点（每个节点只需注册一次）对应xml里面多个相同名称的节点
>
> ![节点对应](assets/节点对应.jpg)



## 2.2 黑板和端口
> [!NOTE]
>
> 因为 **节点** 就跟 **函数** 一样。我们知道，函数可以输入输出东西，那么对于节点也一样，很多时候节点都是需要输入和输出的。而黑板和端口就是用来实现节点输入输出的功能的

<p align="center">我们不妨用以下这个带 <b>黑板</b> 的树举例👇</p>

![Tutorial2](assets/tutorial_blackboard-c21790e0c974974f0f3eca9efeb4b765-1767256175471-3.svg)

### 2.2.1 什么是黑板？

```黑板```：即图中紫色的东西，每个 **黑板条目** 记录了一个**键/值对**（KEY为键，VALUE为值，TYPE表示VALUE的类型）



### 2.2.2 什么是端口？

- ```端口```：分为 **输入端口** 和 **输出端口**，这里的输入输出是相对于**节点**而言的，也就是说：
  
  - **输入端口**：**黑板->节点**，节点可以读取黑板中的条目
  - **输出端口**：**节点->黑板**，节点可以向黑板写入一个条目
  
- ```端口```在xml文件里面**声明**，在cpp文件里面**定义**。什么意思呢？

  - xml文件里面只声明端口，而不区分这个端口是输入端口还是输出端口：

    ```xml
    <DoSomething ID="{id}" count="5" threshold="0.8" text="{whatCanISay}"/>
    <!-- 这里面的 ID,count,threshold,text 就是端口，其实就是自定义的变量 -->
    ```

    - xml文件里面是不区分```输入端口```和```输出端口```的，当然如果是像count,threshold这样已经写死了数据的端口就肯定是输入端口
    - 区分```输入端口```和```输出端口```是在cpp文件里面

  - cpp文件里面区分```输入端口```和```输出端口```：

    ```c++
    // 注意：前提是 text 端口已经在xml文件声明
    // 把text定义为输出端口
    auto messagePort = BT::OutputPort<std::string>("text");
    
    // 把text定义为输入端口
    auto messagePort = BT::InputPort<std::string>("text");
    ```

    

#### 输入端口

> [!Note]
>
> 对于输入端口来说，有效的输入可以是：
>
> - 一个**静态字符串**，就是传一个写死的字符串
> - 一个指向**黑板**中某个条目的键的**指针**，相当于向函数传入一个**变量的指针**

可能会有点抽象，那么我们以**上面的图**为例：

- 现在在我要创建图中的```SaySomething```节点，这是一个**ActionNode**。我们要求这个节点接收给定的字符串，并用```std::cout```来打印出来

- XML要怎么写：

  - 假设我传入一个**静态字符串**："Hello World!"，那么xml文件里就应该这样写：

    ```xml
    <SaySomething name="SaySomething" message="Hello World!" />
    ```

  - 假设我要这个节点读取黑板中的**the_answer**条目，那么xml文件里就应该这样写：

    ```xml
    <SaySomething name="SaySomething" message="{the_answer}" />
    ```

    > [!TIP]
    >
    > 在上面这两行代码中
    >
    > - ```name```和```message```其实就是 **端口（可以输入也可以输出）**,而```{the_answer}```是黑板中的一个条目
    >
    > - 当然这个端口不是写死的，你可以写 **ID**,**text**等等变量名，如：
    >
    > ```xml
    > <DoSomething ID="{id}" count="5" threshold="0.8" text="{whatCanISay}"/>
    > ```

- 回到这个例子，C++文件需要定义这个```SaySomething```节点：

  > [!NOTE]
  >
  > 定义带端口的节点时需要注意：
  >
  > - 构造函数要传入```const BT::NodeConfig& config```
  > - 必须定义 `static BT::PortsList providedPorts()` 来声明端口
  > - 在 `tick()`中，通过 `getInput / setOutput` 访问这些端口
  >   - getInput对应读取输入端口
  >   - setOutput对应往输出端口中塞入数据

  ```c++
  // 带有输入端口的 SyncActionNode
  class SaySomething : public BT::SyncActionNode
  {
  public:
      // 注意点1：构造函数要传入 const BT::NodeConfig& config
      SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
      { }
  
      // 注意点2：定义一个静态函数，来声明端口
      static BT::PortsList providedPorts()
      {
          // 定义 端口（可以输入也可以输出）
          auto messagePort = BT::InputPort<std::string>("message");
  
          // 还可以定义其他的端口
          // auto IDPort = BT::InputPort(std::string)("ID");
          // auto textPort = BT::InputPort(std::string)("text");
  
          return { messagePort };
      }
  
      BT::NodeStatus tick() override
      {
          // 注意点3：通过 getInput 访问 providedPorts()中定义的端口
          BT::Expected<std::string> msg = getInput<std::string>("message");
          if (!msg)
          {
              throw BT::RuntimeError("读取黑板中端口[the_answer]出错: ",msg.error() );
          }
          std::cout << "Robot says: " << msg.value() << std::endl;
          return BT::NodeStatus::SUCCESS;
      }
  };
  ```



#### 输出端口

> [!NOTE]
>
> 一个指向黑板入口的输入端口只有在另一个节点已经向该端口写入"某些内容"时才有效。

我们依旧以上面的图为例子：现在我们来定义```ThinkWhatToSay```节点：

- xml文件：

  ```xml
  <ThinkWhatToSay name="ThinkWhatToSay" message="{the_answer}" />
  ```

- c++文件：

  ```c++
  class ThinkWhatToSay : public BT::SyncActionNode
  {
  public:
      ThinkWhatToSay(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
      { }
  
      static BT::PortsList providedPorts()
      {
          // 定义 输出端口(OutputPort)
          auto messagePort = BT::OutputPort<std::string>("message");
          return { messagePort };
      }
  
      BT::NodeStatus tick() override
      {
          // 往端口写入数据
          setOutput("message", "The answer is 42" );
          return BT::NodeStatus::SUCCESS;
      }
  };
  ```



### 2.2.3 完整示例

<p align="center">我们来完整实现这个实例👇</p>



![Tutorial2](assets/tutorial_blackboard-c21790e0c974974f0f3eca9efeb4b765-1767256175471-3.svg)

- 文件结构：

  ```bash
  02BlackboardAndPorts
  ├── CMakeLists.txt
  ├── config
  │   └── my_tree.xml					# xml定义的BT树
  ├── include
  │   └── 02BlackboardAndPorts
  │       └── dummy_nodes.hpp			# 节点定义
  └── src
      └── main.cpp					# 注册节点
  ```

  

- my_tree.xml

  ```xml
  <root BTCPP_format="4" >
      <BehaviorTree ID="MainTree">
          <Sequence name="root_sequence">
              <SaySomething     message="hello" />
              <ThinkWhatToSay   text="{the_answer}"/>
              <SaySomething     message="{the_answer}" />
          </Sequence>
      </BehaviorTree>
  </root>
  ```

  

- dummy_nodes.hpp

  ```c++
  #pragma once
  
  #include "behaviortree_cpp/behavior_tree.h"
  #include "behaviortree_cpp/bt_factory.h"
  
  namespace DummyNodes
  {
  
      // 带有输入端口的 SyncActionNode
      class SaySomething : public BT::SyncActionNode
      {
      public:
          // 注意点1：构造函数要传入 const BT::NodeConfig& config
          SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          // 注意点2：定义一个静态函数，来声明端口
          static BT::PortsList providedPorts()
          {
              // 定义 输入端口（InputPort）
              auto messagePort = BT::InputPort<std::string>("message");
  
              // 还可以定义其他的端口
              // auto IDPort = BT::InputPort(std::string)("ID");
              // auto textPort = BT::InputPort(std::string)("text");
  
              return { messagePort };
          }
  
          BT::NodeStatus tick() override
          {
              // 注意点3：通过 getInput 访问 providedPorts()中定义的端口
              BT::Expected<std::string> msg = getInput<std::string>("message");
              if (!msg)
              {
                  throw BT::RuntimeError("读取黑板中端口[message]出错: ",msg.error() );
              }
              std::cout << "机器人说: " << msg.value() << std::endl;
              return BT::NodeStatus::SUCCESS;
          }
      };
  
      class ThinkWhatToSay : public BT::SyncActionNode
      {
      public:
          ThinkWhatToSay(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              // 定义 输出端口(OutputPort)
              auto messagePort = BT::OutputPort<std::string>("text");
              return { messagePort };
          }
  
          BT::NodeStatus tick() override
          {
              // 往端口写入数据
              setOutput("text", "The answer is 42" );
              return BT::NodeStatus::SUCCESS;
          }
      };
  
  }  // namespace DummyNodes
  ```

- main.cpp

  ```c++
  #include "behaviortree_cpp/bt_factory.h"
  #include "02BlackboardAndPorts/dummy_nodes.hpp"
  
  int main()
  {
      BT::BehaviorTreeFactory factory;
  
      // 注册节点只用注册一次
      factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");
      factory.registerNodeType<DummyNodes::ThinkWhatToSay>("ThinkWhatToSay");
  
      auto tree = factory.createTreeFromFile("../config/my_tree.xml");
      tree.tickWhileRunning();
      return 0;
  }
  ```

- 输出

  ```
  机器人说: hello
  机器人说: The answer is 42
  
  进程已结束，退出代码为 0
  ```



## 2.3 带有泛型类型的端口

> [!TIP]
>
> - **BehaviorTree.CPP** 支持将字符串自动解析为多种**内建类型**，如 `int`、`long`、`double`、`bool`、`NodeStatus` 等
> - BT 的 **Blackboard** 本身可以直接存储任意 **C++ 自定义类型**（如结构体、类），节点之间也可以以**强类型**方式进行数据传递
> - 但在 **行为树构建与端口绑定阶段**，如果某个端口的值来自**XML 配置、Script 节点或字符串形式的黑板变量**，BehaviorTree.CPP 必须先从 **字符串** 构造该端口对应的类型。因此，当端口类型是 **自定义类型** 且 **可能从字符串初始化** 时，就需要为该类型提供 **字符串 -> 自定义类型** 的泛型解析能力
> - 该解析机制通过 **C++ 函数模板特化（`convertFromString<T>`）** 实现，不熟悉模板相关概念可参考：
>   https://blog.csdn.net/m0_53636439/article/details/119777817

### 2.3.1 解析字符串

- 假设我现在定义了一个结构体：

  ```c++
  // 定义数据结构
  struct Position2D
  {
      double x;
      double y;
  };
  ```

- 我需要让节点之间通过 **黑板和端口** 传递 `Position2D` 这个结构体。

  -  **Blackboard 本身是可以直接存储自定义类型（如结构体）的**，
     所以 **节点之间** 的数据传递可以保持为 **强类型 `Position2D`**，无需进行字符串转换。

     如图所示👇
     
     ![2.3.1-1](assets/2.3.1-1.svg)
     
  - 但是，当端口的数据 **可能来自字符串**（例如 XML 中的端口配置，或 Script 节点写入的黑板变量）时，
     BehaviorTree.CPP 在构建行为树和绑定端口阶段，必须先从 **字符串构造对应的端口类型**。
  
     如图所示👇
     
     ![2.3.1-2](assets/2.3.1-2.svg)
     
     
     
  - 因此，对于 **可能从字符串初始化的自定义类型 `Position2D`**，
     我们需要为其提供 **字符串 -> `Position2D` 的解析能力**，即定义```convertFromString```函数。
     
     

- 所以我们应该定义一个Position2D->T的函数模板```（必须，函数名必须是convertFromString，这是BT树规定的）```、T->Position2D的函数模板```（可选，这是给自己用的，这里我都写出来作为示例）```

  因为BT树可以根据**convertFromString**自动执行Position2D->T，但是不会自动执行T->Position2D（至于为什么我也不清楚）

  - Position2D->T的函数模板 及 Position2D->String的模板特化（必须）

    （应对发送方为string，但是接收方为Position2D的情况）

    ```c++
    // 定义主模板
    template <typename T>
    T convertFromString(std::string str);
    
    // 这是主模板的一个特化
    // Position2D 序列化为 字符串
    template <>
    Position2D convertFromString<Position2D>(std::string str)
    {
        auto parts = splitString(StringView(str), ';');
        if (parts.size() != 2)
        {
            throw RuntimeError("非法输入");
        }
        else
        {
            Position2D output;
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
    ```

    

  - T->Position2D的函数模板 及 String->Position2D的模板特化（可选）

    （应对发送方为Position2D，但是接收方为string的情况，如图所示👇）

    ![2.3.1-3](assets/2.3.1-3.svg)
    
    ```c++
    // 定义主模板
    template <typename T>
    T convertFromPosition2D(Position2D position_2d);
    
    // 这是主模板的一个特化
    // 字符串 反序列化为 Position2D
    template<>根据**convertFromString**自动执行Position2D->T，但是不会自动执行T->Pos
    std::string convertFromPosition2D<std::string>(Position2D position_2d)
    {
        return  std::to_string(position_2d.x)+";"+std::to_string(position_2d.y);
    }
    // std::pair<double,double> convertFromPosition2D<std::pair<double,double>>(Position2D position_2d)
    // std::pair<std::vector<double>> convertFromPosition2D<std::vector<double>>(Position2D position_2d)
    ```

- 这样我们就解决了怎么用在BT树里面传输自定义数据的问题，然后我们来看完整示例👇

### 2.3.2 完整示例

- 文件结构：

  ```bash
  03PortsWithGenericTypes
  ├── CMakeLists.txt
  ├── config
  │   └── my_tree.xml
  ├── include
  │   └── 03PortsWithGenericTypes
  │       ├── dummy_nodes.hpp
  │       └── position_2d.hpp			# 自定义消息，包括函数模板及实现
  └── src
      └── main.cpp
  ```

- my_tree.xml

  ```xml
  <root BTCPP_format="4" >
      <BehaviorTree ID="MainTree">
          <Sequence name="root">
              <!--这里 CalculateGoal节点 与 PrintTarget节点 通讯是通过强类型-->
              <CalculateGoal goal="{GoalPosition}" />     
              <PrintTarget   target="{GoalPosition}" />
              
              <!--这里 Script 与 PrintTarget节点 通讯要通过string->Position2D，即convertFromString函数-->
              <Script        code=" OtherGoal:='-1;3' " />
              <PrintTarget   target="{OtherGoal}" />
          </Sequence>
      </BehaviorTree>
  </root>
  ```

- dummy_nodes.hpp

  ```c++
  #pragma once
  
  #include "position_2d.hpp"
  #include "behaviortree_cpp/behavior_tree.h"
  #include "behaviortree_cpp/bt_factory.h"
  
  namespace DummyNodes
  {
      // 节点1
      class CalculateGoal: public BT::SyncActionNode
      {
      public:
          CalculateGoal(const std::string& name, const BT::NodeConfig& config):
            SyncActionNode(name,config)
          {}
  
          static BT::PortsList providedPorts()
          {
              auto goalPort = BT::OutputPort<BT::Position2D>("goal");
              return { goalPort };
          }
  
          BT::NodeStatus tick() override
          {
              BT::Position2D mygoal = {1.1, 2.3};
              setOutput<BT::Position2D>("goal", mygoal);
              return BT::NodeStatus::SUCCESS;
          }
      };
  
      // 节点2
      class PrintTarget: public BT::SyncActionNode
      {
      public:
          PrintTarget(const std::string& name, const BT::NodeConfig& config):
              SyncActionNode(name,config)
          {}
  
          static BT::PortsList providedPorts()
          {
              auto targetPort = BT::InputPort<BT::Position2D>("target", "把目标点打印在终端中");
              return { targetPort };
          }
  
          BT::NodeStatus tick() override
          {
              auto res = getInput<BT::Position2D>("target");
              if( !res )
              {
                  throw BT::RuntimeError("读取端口[target]出错:", res.error());
              }
              BT::Position2D target = res.value();
              printf("目标点位: [ %.1f, %.1f ]\n", target.x, target.y );
              return BT::NodeStatus::SUCCESS;
          }
      };
  }  // namespace DummyNodes
  ```

- position_2d.hpp

  ```c++
  #pragma once
  
  namespace BT
  {
      // 定义数据结构
      struct Position2D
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
      inline Position2D convertFromString<Position2D>(StringView str) // 这是BT树推荐的写法
      {
          auto parts = splitString(StringView(str), ';');
          if (parts.size() != 2)
          {
              throw RuntimeError("非法输入");
          }
          else
          {
              Position2D output;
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
      T convertFromPosition2D(Position2D position_2d);
  
      // 这是主模板的一个特化
      // 字符串 反序列化为 Position2D
      template<>
      inline std::string convertFromPosition2D<std::string>(Position2D position_2d)
      {
          return  std::to_string(position_2d.x)+";"+std::to_string(position_2d.y);
      }
      // std::pair<double,double> convertFromPosition2D<std::pair<double,double>>(Position2D position_2d)
      // std::pair<std::vector<double>> convertFromPosition2D<std::vector<double>>(Position2D position_2d)
  
  } // namespace BT
  ```

- main.cpp

  ```c++
  #include "behaviortree_cpp/bt_factory.h"
  #include "03PortsWithGenericTypes/dummy_nodes.hpp"
  
  
  int main()
  {
      BT::BehaviorTreeFactory factory;
      factory.registerNodeType<DummyNodes::CalculateGoal>("CalculateGoal");
      factory.registerNodeType<DummyNodes::PrintTarget>("PrintTarget");
  
      auto tree = factory.createTreeFromFile("../config/my_tree.xml");
      tree.tickWhileRunning();
  
      return 0;
  }
  ```






## 2.4 ```响应式行为(Reactive)```和```异步行为(Asynchronous)```的对比

### 2.4.1 异步节点StatefulActionNode 与 异步线程AsyncThreadedAction

> [!NOTE]
>
> - **StatefulActionNode（带状态的动作节点）**，适用于request–reply模式（如发请求、等导航结果），是实现异步动作的首选方法。
> - 不过如果你的节点的**tick()函数**会阻塞较长时间（例如长时间的计算），会导致行为树卡死，所以应该使用 **AsyncThreadedAction**

#### 异步节点StatefulActionNode

- 对于任务需要```<强>请求-回复模式```时，官方最推荐用StatefulActionNode

- 从 **StatefulActionNode** 派生的类必须重写以下虚拟方法，并且不用重写`tick()`函数：

  - `NodeStatus onStart()`：当节点处于 IDLE 状态时被调用。
    - 可以立即 SUCCESS 或 FAILURE
    - 也可能返回 RUNNING，在这种情况下，下一次收到 tick 时，将执行 `onRunning` 方法。
  - `NodeStatus onRunning()`：当节点处于 RUNNING 状态时被调用。
  - `void onHalted()`: 当此节点在树中被其他节点中止时调用。

- 举例：

  ```c++
  class MoveBaseAction : public BT::StatefulActionNode
  {
  public:
      // 任何带有端口的节点的构造函数都必须这样写
      MoveBaseAction(const std::string& name, const BT::NodeConfig& config)
        : StatefulActionNode(name, config)
      {}
  
      // 定义端口函数
      static BT::PortsList providedPorts()
      {
          auto goalPort  = BT::InputPort<BT::Pose2D>("goal");
          return{ goalPort };
      }
  
      // onStart()函数在节点开始时会被调用一次
      BT::NodeStatus onStart() override
      {
          if ( !getInput<BT::Pose2D>("goal", _goal))
          {todo
              throw BT::RuntimeError("黑板中没有输入端口[goal]");
          }
          printf("[ MoveBase: 发送任务请求 ]. goal: x=%f y=%f theta=%f\n",_goal.x, _goal.y, _goal.theta);
  
          // 我们假设这个任务需要2秒的时间来完成
          _completion_time = chr::system_clock::now() + chr::milliseconds(220);
          return BT::NodeStatus::RUNNING;
      }
  
      // 如果 onStart() 返回 RUNNING，将持续调用此方法，直到返回 SUCCESS 或 FAILURE为止
      BT::NodeStatus onRunning() override
      {
          // 【IMPORTANT】这个延时是一个很重要的点，
          // 它其实没有任何的业务逻辑作用，
          // 它是用来限制onRunning()函数的调用频率，以防止onRunning()函数被高频调用从而把CPU吃满
          std::this_thread::sleep_for(chr::milliseconds(10));
  
          if(chr::system_clock::now() >= _completion_time)
          {
              std::cout << "[ MoveBase: 完成任务 ]" << std::endl;
              return BT::NodeStatus::SUCCESS;
          }
          return BT::NodeStatus::RUNNING;
      }
  
      // 当节点被中断时执行这个函数
      void onHalted() override
      {
          printf("[ MoveBase: 被中断 ]");
      }
  
  private:
      BT::Pose2D _goal;
      chr::system_clock::time_point _completion_time; // 模拟这个任务完成所要完成的时间
  };
  ```



#### 异步线程AsyncThreadedAction

> [!TIP]
>
> BT树官方并不推荐使用 **异步线程**
>
> 但是在某些 I/O 阻塞或第三方接口**无法改造为非阻塞**的情况下，可以作为权宜之计。

- ```注意```

  - 因为主逻辑是 **会阻塞主线程** 的，所以其实在AsyncThreadedAction中`halt()` 不再表示**“立刻中断执行”**，而只是表示：**“行为树已经不再关心这个 Action 的结果了，也就是取消执行这个节点逻辑”**。

  - **这意味着什么呢？🤔**如果我们执行了一个动作序列，然后我们在某一时刻执行了```halt()```，此时我们放弃了对这个动作序列的控制，但是该动作序列还在执行，这就会有危险的情况！

  - 所以合理使用AsyncThreadedAction的情况：

    | 用法         | 是否合理 |
    | ------------ | -------- |
    | 初始化设备   | ✅        |
    | 登录服务器   | ✅        |
    | 读取配置     | ✅        |
    | 运动控制     | ❌        |
    | 安全相关动作 | ❌        |
    | 可中断行为   | ❌        |




- 一个正确使用AsyncThreadedAction的示例：（这里我们用sleep函数来表示对**阻塞式行为**）

  ```c++
  class SleepAction : public BT::ThreadedAction
  {
  public:
      SleepAction(const std::string& name, const BT::NodeConfig& config)
        : BT::ThreadedAction(name, config)
      {}
  
      static BT::PortsList providedPorts()
      {
          auto msecPort = BT::InputPort<int>("msec");
          return { msecPort };
      }
  
  private:
      BT::NodeStatus tick() override
      {
          // 从黑板中读取值
          int msec = 0;
          getInput("msec", msec);
  
          // 不可中断的阻塞调用（这里用sleep来假设）
          std::this_thread::sleep_for(std::chrono::milliseconds(msec));
  
          // 事后检查是否已被 halt
          if (isHaltRequested())
          {
              std::cout << "[SleepAction] 忽略结果 (被中断)\n";
              return BT::NodeStatus::FAILURE;
          }
          else
          {
              std::cout << "[SleepAction] 阻塞任务完成\n";
              return BT::NodeStatus::SUCCESS;
          }
      }
  };
  ```






### 2.4.2 序列(Sequence) 对比 响应式序列(ReactiveSequence)

#### 用序列写的一个示例

> [!TIP]
>
> 当序列中的子节点返回RUNNING时，下一次tick会从返回RUNNING的节点开始执行

- 项目结构：

  ```bash
  04ReactiveAndAsynchronousBehaviors
  ├── CMakeLists.txt
  ├── config
  │   └── my_tree.xml
  ├── include
  │   └── 04ReactiveAndAsynchronousBehaviors
  │       ├── dummy_nodes.hpp
  │       └── pose_2d.hpp
  └── src
      └── main.cpp
  ```

- my_tree.xml：

  ```xml
  <root BTCPP_format="4">
      <BehaviorTree>
          <Sequence>
              <BatteryOK/>
              <SaySomething   message="任务开始..." />
              <MoveBase           goal="1;2;3"/>
              <SaySomething   message="任务完成!" />
          </Sequence>
      </BehaviorTree>
  </root>
  ```

- dummy_nodes.hpp：

  ```c++
  #pragma once
  
  #include "pose_2d.hpp"
  #include "behaviortree_cpp/behavior_tree.h"
  #include "behaviortree_cpp/bt_factory.h"
  
  namespace chr = std::chrono;
  
  namespace DummyNodes
  {
      // 节点1
      BT::NodeStatus CheckBattery()
      {
          std::cout << "[ Battery: OK ]" << std::endl;
          return BT::NodeStatus::SUCCESS;
      }
  
      // 节点2
      class SaySomething : public BT::SyncActionNode
      {
      public:
          SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              // 定义 输入端口（InputPort）
              auto messagePort = BT::InputPort<std::string>("message");
              return { messagePort };
          }
  
          BT::NodeStatus tick() override
          {
              BT::Expected<std::string> msg = getInput<std::string>("message");
              if (!msg)
              {
                  throw BT::RuntimeError("读取黑板中端口[message]出错: ",msg.error() );
              }
              std::cout << "机器人说: " << msg.value() << std::endl;
              return BT::NodeStatus::SUCCESS;
          }
      };
  
  	// 节点3
      class MoveBaseAction : public BT::StatefulActionNode
      {
      public:
          // 任何带有端口的节点的构造函数都必须这样写
          MoveBaseAction(const std::string& name, const BT::NodeConfig& config)
            : StatefulActionNode(name, config)
          {}
  
          // 定义端口函数
          static BT::PortsList providedPorts()
          {
              auto goalPort  = BT::InputPort<BT::Pose2D>("goal");
              return{ goalPort };
          }
  
          // onStart()函数在节点开始时会被调用一次
          BT::NodeStatus onStart() override
          {
              if ( !getInput<BT::Pose2D>("goal", _goal))
              {
                  throw BT::RuntimeError("黑板中没有输入端口[goal]");
              }
              printf("[ MoveBase: 发送任务请求 ]. goal: x=%f y=%f theta=%f\n",_goal.x, _goal.y, _goal.theta);
  
              // 我们假设这个任务需要2秒的时间来完成
              _completion_time = chr::system_clock::now() + chr::milliseconds(220);
              return BT::NodeStatus::RUNNING;
          }
  
          // 如果 onStart() 返回 RUNNING，将持续调用此方法，直到返回 SUCCESS 或 FAILURE为止
          BT::NodeStatus onRunning() override
          {
              // 【IMPORTANT】这个延时是一个很重要的点，
              // 它其实没有任何的业务逻辑作用，
              // 它是用来限制onRunning()函数的调用频率，以防止onRunning()函数被高频调用从而把CPU吃满
              std::this_thread::sleep_for(chr::milliseconds(10));
  
              if(chr::system_clock::now() >= _completion_time)
              {
                  std::cout << "[ MoveBase: 完成任务 ]" << std::endl;
                  return BT::NodeStatus::SUCCESS;
              }
              else
              {
                  std::cout << "[ MoveBase: 正在执行导航任务 ]" << std::endl;
                  return BT::NodeStatus::RUNNING;
              }
          }
  
          // 当节点被中断时执行这个函数
          void onHalted() override
          {
              printf("[ MoveBase: 被中断 ]");
          }
  
      private:
          BT::Pose2D _goal;
          chr::system_clock::time_point _completion_time; // 模拟这个任务完成所要完成的时间
      };
  
  }  // namespace DummyNodes
  ```

- pose_2d.hpp：

  ```c++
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
  ```

- main.cpp：

  ```c++
  #include "behaviortree_cpp/bt_factory.h"
  #include "04ReactiveAndAsynchronousBehaviors/dummy_nodes.hpp"
  
  int main()
  {
      BT::BehaviorTreeFactory factory;
      factory.registerSimpleCondition("BatteryOK", std::bind(DummyNodes::CheckBattery));
      factory.registerNodeType<DummyNodes::MoveBaseAction>("MoveBase");
      factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");
      auto tree = factory.createTreeFromFile("../config/my_tree.xml");
  
  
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
  ```

- 输出：

  ```
  --- 执行一次
  [ Battery: OK ]
  机器人说: 任务开始...
  [ MoveBase: 发送任务请求 ]. goal: x=1.000000 y=2.000000 theta=3.000000
  --- 当前状态: RUNNING
  
  --- 执行一次
  [ MoveBase: 正在执行导航任务 ]
  --- 当前状态: RUNNING
  
  --- 执行一次
  [ MoveBase: 完成任务 ]
  机器人说: 任务完成!
  --- 当前状态: SUCCESS
  ```

  - 其实我们可以看到，这棵树一共tick了3次
  - 第一次：因为```BatteryOK节点```只是一个简单的代码，而且不返回RUNNING，所以直接执行成功。而```SaySomething节点```是一个**同步Action节点**，只会返回SUCCESS或FAILURE。这里能运行下去，说明返回了SUCCESS。而```MoveBaseAction节点```是一个**异步Action节点**，第一次执行的时候任务没有完成，返回了RUNNING
  - 第二次：因为这棵树的根是```序列```，所以在```MoveBaseAction节点```返回RUNNING时，下一次tick只会从```MoveBaseAction节点```开始
  - 第三次：整棵树执行成功



#### 用响应式序列写的一个示例

> [!TIP]
>
> 当响应式序列中子节点返回RUNNING时，响应式序列会重新执行整个子树（即每次 tick 都从第 1 个子节点开始）

- 我们引用上面的示例👆，只修改my_tree.xml：

  ```xml
  Sequence<root>
      <BehaviorTree>
          <ReactiveSequence>
              <BatteryOK/>
              <Sequence>
                  <SaySomething   message="任务开始..." />
                  <MoveBase           goal="1;2;3"/>
                  <SaySomething   message="任务完成!" />
              </Sequence>
          </ReactiveSequence>
      </BehaviorTree>
  </root>
  ```

  > [!WARNING]
  >
  > 这个树是一个 **响应式序列** 里面套了一个 **普通序列**，一定要注意！
  >
  > - 当**响应式序列**里面有一个节点返回RUNNING时，会重新执行BatteryOK和Sequence。但是因为Sequence只会从上一次RUNNING的节点开始执行，而SaySomething是同步节点（肯定在第一次运行时已经执行完而且返回SUCCESS），所以Sequence只有MoveBase在跑

- 输出：

  ```
  --- 执行一次
  [ Battery: OK ]
  机器人说: 任务开始...
  [ MoveBase: 发送任务请求 ]. goal: x=1.000000 y=2.000000 theta=3.000000
  --- 当前状态: RUNNING
  
  --- 执行一次
  [ Battery: OK ]
  [ MoveBase: 正在执行导航任务 ]
  --- 当前状态: RUNNING
  
  --- 执行一次
  [ Battery: OK ]
  [ MoveBase: 完成任务 ]
  机器人说: 任务完成!
  --- 当前状态: SUCCESS
  ```

  - 其实我们可以看到，这棵树一共tick了3次
  - 第一次：因为```BatteryOK节点```只是一个简单的代码，而且不返回RUNNING，所以直接执行成功。然后进入```普通序列```，而```SaySomething节点```是一个**同步Action节点**，只会返回SUCCESS或FAILURE。这里能运行下去，说明返回了SUCCESS。而```MoveBaseAction节点```是一个**异步Action节点**，第一次执行的时候任务没有完成，返回了RUNNING
  - 第二次：因为这棵树的根是```响应式序列```，所以在```MoveBaseAction节点```返回RUNNING时，下一次tick会从```BatteryOK节点```开始，然后执行```普通序列```，但是因为```普通序列```是会记录状态的，所以```普通序列```里面的```SaySomething节点```在第一次执行成功后第二次不会执行。所以我们可以看到第二个输出中```普通序列```只有```MoveBaseAction节点```在执行
  - 第三次：整棵树执行成功





## 2.5 使用子树

代码应该是模块化的，对于BT树也是一样。BT树的每一个子树就是一个模块：

- 我们可以把常用的动作（如导航到某个点、机械臂抓取、抓取物体的检测）做成独立模块
- 然后我们就可以在多个地方反复使用这些模块

BT.CPP官方希望的行为树具有两个特点：

- **分层的（hierarchical）**：行为树里面还能包含子行为树
- **可组合的（composable）**：像搭积木一样，把多个小树组合成一个大树



xml文件中子树写法：

```xml
<SubTree ID="子树的ID"/>
```



我们直接举个例子：

- 主树```MainTree```嵌套了一个子树```DoorCLosed```
- 我们希望的行为是：
  - 如果门是打开的，执行`PassThroughDoor`节点。
  - 如果门是关闭的，尝试 `OpenDoor(意思是直接开门)`，或者尝试最多 5 次 `PickLock(意思是撬锁)`，最后 `SmashDoor(意思是关门)`。
  - 如果 `DoorClosed` 子树中的至少一个动作成功，则执行 `PassThroughDoor`。

![crossdoor_subtree.svg](assets/crossdoor_subtree-4f2304772a896359d3fc67c9802e0bef-1767602707237-3.svg)

> [!TIP]
>
> <p align="center"><b>猜你想找</b>🤓👆</p>
>
> - ```Inverter（取反器）```
>   - **行为**：（类似于非门）
>     - 子节点返回SUCCESS时，自己返回FAILURE
>     - 子节点返回FAILURE时，自己返回SUCCESS
>     - 子节点返回RUNNING时，自己也返回RUNNING
>
> - ```Fallbacks节点（备选方案节点）```
>   - 它们遵循以下规则：```【一个不行，就试下一个，直到成功为止】```
>
>     - 在触发第一个子节点之前，节点状态变为 **RUNNING**。
>     - 如果一个子节点返回 **FAILURE**，将触发下一个子节点。
>     - 如果最后一个子节点也返回 **FAILURE** ，所有子节点都会停止，并且回退返回 **FAILURE** 。
>     - 如果一个子节点返回 **SUCCESS** ，它就会停止并返回 **SUCCESS** 。所有子节点都会停止
>
> - ```RetryUntilSuccessful（失败重试）```
>
>   ```xml
>   <RetryUntilSuccessful num_retry="3">
>    <!-- 子节点 -->
>   </RetryUntilSuccessful>
>   ```
>
>   - **参数**：num_retry，表示最多重新尝试的次数
>   - **行为**：
>     - Repeat**最多**尝试 **num_retry** 次
>     - 子节点 **任何一次** 执行返回SUCCESS时，自己返回SUCCESS
>     - 如果子节点重新尝试**num_cycles**次后全部返回FAILURE，自己才返回FAILURE
>
>     - 子节点返回RUNNING时，自己也返回RUNNING



- 项目结构：

  ```
  05ComposeBehaviorsUsingSubtrees
  ├── CMakeLists.txt
  ├── config
  │   └── my_tree.xml
  ├── include
  │   └── 05ComposeBehaviorsUsingSubtrees
  │       └── dummy_nodes.hpp
  └── src
      └── main.cpp
  ```

- my_tree.xml

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree">
      <!--定义主树-->
      <BehaviorTree ID="MainTree">
          <Sequence>
              <Script code="DoorLocked:= false" />    <!--初始化黑板条目DoorLocked-->
              <Fallback>
                  <Inverter>
                      <IsDoorClosed door_locked="{DoorLocked}"/>
                  </Inverter>
                  <SubTree ID="DoorClosed"/>  <!--引用子树-->
              </Fallback>
              <PassThroughDoor/>
          </Sequence>
      </BehaviorTree>
  
      <!--定义子树-->
      <BehaviorTree ID="DoorClosed">
          <Fallback>
              <OpenDoor door_locked="{DoorLocked}"/>
              <RetryUntilSuccessful num_attempts="5">
                  <PickLock door_locked="{DoorLocked}"/>
              </RetryUntilSuccessful>
              <SmashDoor door_locked="{DoorLocked}"/>
          </Fallback>
      </BehaviorTree>
  
  </root>
  ```

- dummy_nodes.hpp

  - ```注意```：在这个节点逻辑中，我都假设门是关闭的，而且开门操作都是 FAILURE

  ```c++
  #pragma once
  
  #include "behaviortree_cpp/behavior_tree.h"
  #include "behaviortree_cpp/bt_factory.h"
  
  namespace chr = std::chrono;
  
  namespace DummyNodes
  {
      // 节点1
      class IsDoorClosed : public BT::ConditionNode
      {
      public:
          IsDoorClosed(const std::string& name,const BT::NodeConfiguration& config)
            : BT::ConditionNode(name, config)
          {}
  
          static BT::PortsList providedPorts()
          {
              auto door_lockedPort =  BT::InputPort<bool>("door_locked");
              return { door_lockedPort };
          }
  
          BT::NodeStatus tick() override
          {
              std::cout << "执行IsDoorClosed节点"<<std::endl;
              auto msg = getInput<bool>("door_locked");
              if (!msg)
                  throw BT::RuntimeError("[IsDoorClosed] 缺少端口[door_locked]");
              return msg.value() ? BT::NodeStatus::FAILURE: BT::NodeStatus::SUCCESS;
          }
      };
  
      // 节点2
      BT::NodeStatus PassThroughDoor()
      {
          std::cout << "执行PassThroughDoor节点"<<std::endl;
          return BT::NodeStatus::SUCCESS;
      }
  
      // 节点3
      class OpenDoor : public BT::SyncActionNode
      {
      public:
          OpenDoor(const std::string& name, const BT::NodeConfiguration& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              auto door_lockedPort =  BT::OutputPort<bool>("door_locked");
              return { door_lockedPort };
          }
  
          BT::NodeStatus tick() override
          {
              std::cout << "执行OpenDoor节点"<<std::endl;
  
              // 业务代码,这里假设这个节点没有成功开门
              bool door_locked = false;
              setOutput("door_locked",door_locked);
  
              return door_locked ?  BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
          }
      };
  
      // 节点4
      class PickLock : public BT::SyncActionNode
      {
      public:
          PickLock(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              auto door_lockedPort =  BT::InputPort<bool>("door_locked");
              return { door_lockedPort };
          }
  
          BT::NodeStatus tick() override
          {
              std::cout << "执行PickLock节点"<<std::endl;
              // 业务代码,这里假设这个节点没有成功开门
              bool door_locked = false;
              setOutput("door_locked",door_locked);
  
              return door_locked ?  BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
          }
      };
  
      // 节点5
      class SmashDoor : public BT::SyncActionNode
      {
      public:
          SmashDoor(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              auto door_lockedPort =  BT::OutputPort<bool>("door_locked");
              return { door_lockedPort };
          }
  
          BT::NodeStatus tick() override
          {
              std::cout << "执行SmashDoor节点"<<std::endl;
  
              // 业务代码,这里把门关上了
              setOutput("door_locked",false);
  
              return BT::NodeStatus::SUCCESS;
          }
      };
  
  }  // namespace DummyNodes
  ```

- main.cpp

  ```c++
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
  ```

- 预期输出：

  - 可以看到：PickLock节点被执行了5次，这正是我们想要的逻辑：尝试最多5次PickLock

  ```
  执行IsDoorClosed节点
  执行OpenDoor节点
  执行PickLock节点
  执行PickLock节点
  执行PickLock节点
  执行PickLock节点
  执行PickLock节点
  执行SmashDoor节点
  执行PassThroughDoor节点
  ```

  

## 2.6 端口重映射

- 在2.5的树示例中，我们可以看到：在父行为树看来，```SubTree``` 就像一个**普通的叶子节点（Action / Condition）**。

  ```xml
  <!--2.5的示例中的主树-->
  <BehaviorTree ID="MainTree">
      <Sequence>
          <Script code="DoorLocked:= false" /> 
          <Fallback>
              <Inverter>
                  <IsDoorClosed door_locked="{DoorLocked}"/>
              </Inverter>
              <SubTree ID="DoorClosed"/>  <!--引用子树-->
          </Fallback>
          <PassThroughDoor/>
      </Sequence>
  </BehaviorTree>
  ```

- 为了避免在大型行为树中每棵树之间存在 **黑板（Blackboard）变量名冲突**：

  - **每一棵树和子树都有自己独立的 Blackboard 实例**
  - 子树默认 **不能直接访问父树的黑板变量**

- 采用这种设计就意味着父树和子树的 Blackboard 是隔离的。但是，有时候我们需要 **父树传输数据给子树**，**子树要传输数据给父树**，这该怎么实现？

  ➡️ **必须显式地把父树的端口（ports）连接到子树的端口**

  也就是：

  - 父树通过 **Input / Output ports**
  - 把数据 **传参** 给子树
  - 子树再通过自己的端口接收或输出

  <p align="center">(这就是端口重映射)</p>



- 举一个例子：
  - 在这棵树中，**父树的黑板**中的```move_goal```和```move_result```条目 分别被映射为 **子树的黑板**的```target```和```result```条目
  - 映射是双向的。
    - 当我修改父树的黑板中的```move_goal```的值时，子树的黑板的```target```的值也会同步变换。
    - 同理，当我修改子树的黑板的```result```的值时，父树的黑板中的```move_result```的值也会同步变换。
  - 这棵树的逻辑是：
    - 父树发送目标```move_goal```给子树(```move_goal```->```target```)，子树根据父树发过来的目标(```target```)进行导航。
    - 子树执行完毕后，返回结果```result```给父树(```result```->```move_result```)，父树再根据子树发过来的结果(```move_result```)做后续处理...

![port_remapping.svg](assets/port_remapping-e025094ce2207aef9dfda609fa10bae7-1767629294336-3.svg)

- 那么xml代码怎么写呢？```（事实上，端口重映射只需要修改xml文件）```

  - **重映射的写法**：

    ```xml
    子树的黑板的条目="{父树的黑板的条目}"	<!--表示为父树的黑板的条目 映射为 子树的黑板的条目-->
    ```

  - 示例：

  ```xml
  <root BTCPP_format="4">
  	
      <!--父树-->
      <BehaviorTree ID="MainTree">
          <Sequence>
              <Script code=" move_goal='1;2;3' " />
              <!--在子树中做端口重映射-->
              <!--父树的黑板的move_goal条目 映射为 子树的黑板的target条目-->
              <!--父树的黑板的move_result条目 映射为 子树的黑板的result条目-->
              <SubTree ID="MoveRobot" target="{move_goal}" 
                                      result="{move_result}" />
              
              <SaySomething message="{move_result}"/>
          </Sequence>
      </BehaviorTree>
  
      <!--子树-->
      <BehaviorTree ID="MoveRobot">
          <Fallback>
              <Sequence>
                  <MoveBase  goal="{target}"/>
                  <Script code=" result:='goal reached' " />
              </Sequence>
              <ForceFailure>
                  <Script code=" result:='error' " />
              </ForceFailure>
          </Fallback>
      </BehaviorTree>
  
  </root>
  ```

  

## 2.7 如何使用多个XML文件构建多个树

- 在模块化编程中，每个xml文件只对应一个树，也就只是对应一个模块，是最好的

- 项目结构：

  ```
  07_1MultipleXMLfiles
  ├── CMakeLists.txt
  ├── config
  │   ├── my_tree.xml
  │   ├── subtree_A.xml
  │   └── subtree_B.xml
  ├── include
  │   └── 07_1MultipleXMLfiles
  │       └── dummy_nodes.hpp
  └── src
      └── main.cpp
  ```

  

- 我们的子树：

  - subtree_A.xml：

    ```xml
    <root BTCPP_format="4">
        <BehaviorTree ID="SubTreeA">
            <SaySomething message="执行 子树A" />
        </BehaviorTree>
    </root>
    ```

  - subtree_B.xml：

    ```xml
    <root BTCPP_format="4">
        <BehaviorTree ID="SubTreeB">
            <SaySomething message="执行 子树B" />
        </BehaviorTree>
    </root>
    ```



- 节点定义（dummy_nodes.hpp）:

  ```c++
  #pragma once
  
  #include "behaviortree_cpp/behavior_tree.h"
  #include "behaviortree_cpp/bt_factory.h"
  
  namespace DummyNodes
  {
  
      class SaySomething : public BT::SyncActionNode
      {
      public:
          SaySomething(const std::string& name, const BT::NodeConfig& config): SyncActionNode(name, config)
          { }
  
          static BT::PortsList providedPorts()
          {
              auto messagePort = BT::InputPort<std::string>("message");
  
              return { messagePort };
          }
  
          BT::NodeStatus tick() override
          {
              BT::Expected<std::string> msg = getInput<std::string>("message");
              if (!msg)
              {
                  throw BT::RuntimeError("读取黑板中端口[message]出错: ",msg.error() );
              }
              std::cout << "机器人说: " << msg.value() << std::endl;
              return BT::NodeStatus::SUCCESS;
          }
      };
  
  }  // namespace DummyNodes
  ```

  

### 写法1：在cpp文件中手动加载多个xml文件```（推荐）```

- 主树（main_tree.xml）：

  ```xml
  <root BTCPP_format="4">
      <BehaviorTree ID="MainTree">
          <Sequence>
              <SaySomething message="执行 主树" />
              <SubTree ID="SubTreeA" />   <!--正常地引用子树-->
              <SubTree ID="SubTreeB" />   <!--正常地引用子树-->
          </Sequence>
      </BehaviorTree>
  </root>
  ```

- main.cpp（手动加载xml的地方）：

  ```c++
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
  ```

  


### 写法2：在xml文件中使用```include```来添加多个树

- 主树（main_tree.xml）：

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree"> <!--注意：这里必须要显式说明谁是 主树-->
      <!--在xml文件中include其他树-->
      <include path="./subtree_A.xml" />
      <include path="./subtree_B.xml" />
  
      <BehaviorTree ID="MainTree">
          <Sequence>
              <SaySomething message="执行 主树" />
              <SubTree ID="SubTreeA" />
              <SubTree ID="SubTreeB" />
          </Sequence>
      </BehaviorTree>
  </root>
  ```

- main.cpp：

  ```c++
  #include "behaviortree_cpp/bt_factory.h"
  #include "07_2MultipleXMLfiles/dummy_nodes.hpp"
  
  int main()
  {
      BT::BehaviorTreeFactory factory;
  
      // 注册节点
      factory.registerNodeType<DummyNodes::SaySomething>("SaySomething");
  
      // 创建主树
      auto tree = factory.createTreeFromFile("../config/main_tree.xml");
      tree.tickWhileRunning();
  
      return 0;
  }
  ```




## 2.8 如何给自定义节点传递额外的构造参数

平时我们写 BT 节点类的时候，只能用固定两个参数的构造函数：

```c++
MyNode(const std::string& name, const NodeConfig& config);
```

但是有些时候我们希望往节点传入更多的参数，如：

- 一个整数参数（比如串口的波特率```115200```）
- 一个字符串配置（比如串口设备名`"/dev/ttyACM0"`）
- 一个指针/引用（比如串口对象`SerialPort*`）
- 一个复杂对象（比如串口配置结构体`SerialConfig`）

> [!WARNING]
>
> 对于上面的 **串口** 的例子，这些参数**可以**通过输入端口传递，但是因为这些参数具有以下特点：
>
> - 参数在**部署时**（构建树时）已知。
> - 参数在**运行时**不会改变。
> - 参数无需从**XML**中设置。
>
> <p align="center">满足这些特点的参数，官方强烈不建议使用端口或黑板。</p>

那么，我们应该如何给自定义节点传递额外的构造参数？

### 方式一：使用`registerNodeType`向构造函数传参

> [!NOTE]
>
> 这种方式是“类型级别”的参数注入
>
> 同一节点类型的所有实例都会使用相同的参数，
>
> 而不能为单独某个节点实例分别设置参数。

- 如果BT节点在“创建时”就需要一些固定参数，把这些参数直接加到构造函数里，并在 `registerNodeType` 时传进去。

- 例如，定义一个节点：Action_A

  ```C++
      class Action_B: public BT::SyncActionNode
      {
  
      public:
          // 给构造函数传输额外的参数
          Action_B(const std::string& name, const BT::NodeConfig& config, int arg_int, std::string arg_str):
              SyncActionNode(name, config),   // 初始化父节点
              _arg1(arg_int),                 // 自定义参数1
              _arg2(arg_str)               // 自定义参数2
          {
  
          }
  
          // 这个例子不需要任何端口，但是上面使用了带config参数的构造函数，所以这里必须要有
          static BT::PortsList providedPorts()
          {
              return {};
          }
  
  
          BT::NodeStatus tick() override
          {
              std::cout<<"[Action_B] 接收到参数1: "<<_arg1<<std::endl;
              std::cout<<"[Action_B] 接收到参数2: "<<_arg2<<std::endl;
              return BT::NodeStatus::SUCCESS;
          }
  
      private:
          int _arg1;
          std::string _arg2;
      };
  ```

- 然后在factory.```registerNodeType```时传入 **构造参数**

  ```c++
  BT::BehaviorTreeFactory factory;
  factory.registerNodeType<Action_A>("Action_A", 42, "hello world");
  ```



### 方式二：创建一个初始化方法```initialize```来传参

> [!NOTE]
>
> 同一节点类型的所有实例可以使用相同的参数，
>
> 也可以为单独某个节点实例分别设置参数。

如果同一个 **Node类型** 在一棵树里可能出现多次，而且**每个实例需要不同的参数**，那就不能在`registerNodeType`时传参，而应该：

👉 先创建节点，再用`initialize()`单独初始化每个实例

```（原因：registerNodeType是注册节点类型，而不是注册节点的实例）```



示例：

- 现在我们在xml文件定义一棵树：

  - 这里我们给每个Action_B加一个name属性来标识这个节点，不然我们在C++文件没有其他特征来区分这两个Action_B节点

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree">
      <BehaviorTree ID="MainTree">
          <Sequence>
              <!-- 我们必须对每个具有相同节点类型的节点加以标识，不然我们在C++文件中还是区分不出两个具有相同节点类型的节点 -->
              <Action_B name="action1"/>   <!-- 传入的参数是 69, "action1_param" -->
              <Action_B name="action2"/>   <!-- 传入的参数是 100, "action2_param" -->
  
          </Sequence>
      </BehaviorTree>
  </root>
  ```

- Action_B的定义是这样的：

  ```c++
  class Action_B: public BT::SyncActionNode
  {
  public:
      // 正常的构造函数
      Action_B(const std::string& name, const BT::NodeConfig& config):
          SyncActionNode(name, config)
      {
  
      }
  
      // 获取自定义参数
      // 我们希望这个方法只在第一个 tick() 之前调用，而且仅调用一次。
      void initialize(int arg_int, const std::string& arg_str)
      {
          _arg1 = arg_int;
          _arg2 = arg_str;
      }
  
      // 这个例子不需要任何端口
      static BT::PortsList providedPorts()
      {
          return {};
      }
  
      BT::NodeStatus tick() override
      {
          std::cout << "[Action_B] 自定义参数一："<<_arg1<<",自定义参数二："<<_arg2<<std::endl;
          return BT::NodeStatus::SUCCESS;
      }
  
  private:
      int _arg1;
      std::string _arg2;
  };
  ```

  - 我们可以看到```initialize```函数的定义:

    ```c++
    // 获取自定义参数
    // 我们希望这个方法只在第一次 tick() 之前调用，而且仅调用一次。
    void initialize(int arg_int, const std::string& arg_str)
    {
        _arg1 = arg_int;
        _arg2 = arg_str;
    }
    ```

    

- 注册节点的方式也不一样：

  > [!TIP]
  >
  > **知识点：`dynamic_cast`**
  >
  > - **简要解释**：`dynamic_cast` 解决的问题是：“我现在只有一个基类指针，但我想知道它到底指向的是不是某个具体子类？”
  >
  > - **要点：**
  >
  >   - **要求基类至少有一个虚函数**
  >   - 在运行时检查对象的真实类型，如果是目标子类就转换成功，否则返回转换失败。
  >   - **成功结果：**
  >     - 指针形式：返回 **目标子类类型的指针**
  >     - 引用形式：返回 **目标子类类型的引用**
  >
  >   - **失败结果**：
  >     - 指针形式：返回 `nullptr`
  >     - 引用形式：抛出 `std::bad_cast`
  >
  > - **典型用法：**
  >
  >   ```c++
  >   //假设有一个基类Base，一个基类对象指针base_ptr，一个继承了Base类的Derived类
  >   //如果 base_ptr（父类对象指针）在运行时实际指向一个 Derived对象（子类对象），那就把 base_ptr（父类对象指针） 变为 Derived*（子类对象指针）。”
  >   //即尝试把 父类对象指针 变为 子类对象指针
  >   auto p = dynamic_cast<Derived*>(base_ptr)
  >   if (p)
  >   {
  >       // base_ptr 实际指向 Derived
  >   }
  >   ```

  - 我们新增了一个```visitor```变量,这个变量将会帮我们初始化那些自定义变量

    ```c++
    auto visitor = [](BT::TreeNode* node)->void{
        // 检查 父类TreeNode的指针node 是否指向了 子类Action_B的对象
        auto action_B_node = dynamic_cast<DummyNodes::Action_B*>(node); 
        
        if (action_B_node)
        {
            action_B_node->initialize(69, "interesting_value");
        }
    };
    ```

  - 完整的注册示例：

    ```c++
    #include "behaviortree_cpp/bt_factory.h"
    #include "08_2AddArgumentsToYourConstructor/dummy_nodes.hpp"
    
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
    ```

  - 输出：

    ```
    [Action_B] 自定义参数一：69,自定义参数二：action1_param
    [Action_B] 自定义参数一：100,自定义参数二：action2_param
    ```




## 2.10 日志记录器和观察者

### 2.10.1 背景知识：Observer（观察者）

- 在 BehaviorTree.CPP 里，有一种机制叫 **观察者模式（Observer Pattern）**，用于收集节点运行过程中的状态变化，比如：

  - 节点何时从 `Running` → `Success`

  - 节点成功／失败的次数

  - 什么时候被跳过（Skipped）等

- 这个所谓的观察者模式就是一个日志回调函数，会在**每个节点状态改变时被触发**

- **那么这个观察者模式能做什么呢？**

  比如：我们可以**调试行为树**，查看 “到底是树的哪一部分在卡住？”

  现在我们来举一个场景：我们有一个抓取机器人：

  ```xml
  <Sequence name="PickPipeline">
    <Action ID="DetectObject"/>
    <RetryUntilSuccessful num_attempts="3">
      <Action ID="PlanGrasp"/>
    </RetryUntilSuccessful>
    <Action ID="ExecuteGrasp"/>
  </Sequence>
  ```

  在这个树运行的时候，问题出现了：

  - 机器人一直卡住，看起来像是 “PlanGrasp 一直在 Running”

  如果我们不用这个观察者模式，那么日志只能是这样的：

  ```
  [RUNNING] Action: PlanGrasp
  [RUNNING] Action: PlanGrasp
  [RUNNING] Action: PlanGrasp
  ```

  但是，如果我们使用观察者模式来监听节点情况，我们可以得到更丰富的日志信息，如：

  ```
  12 | PickPipeline/RetryUntilSuccessful/PlanGrasp : IDLE -> RUNNING
  12 | PickPipeline/RetryUntilSuccessful/PlanGrasp : RUNNING -> RUNNING
  12 | PickPipeline/RetryUntilSuccessful/PlanGrasp : RUNNING -> FAILURE
  12 | PickPipeline/RetryUntilSuccessful/PlanGrasp : FAILURE -> RUNNING
  ```

- 那么，既然我们需要记录每个节点的具体细节，前提是我们能 **“区分各个节点”**，怎么去标识各个节点呢？



### 2.10.2 如何标识每个唯一节点

#### 方式一：使用```TreeNode::UID()```

- ```UID```：每个节点在生成树时都会生成一个内部数字ID，作为该节点的唯一标识

- 这个数字对同一棵行为树来说是**唯一**的，可以直接作为该节点的标识

- **```缺点```**：UID就是一个数字，对于人来说不直观，我们还是很难看到具体节点是什么。而且当我们在多个节点使用了相同的节点名，那么我们很难区分这两个节点。

---

举个例子：

- 我有一棵行为树：

  ```xml
  <root BTCPP_format="4">
    <BehaviorTree ID="MainTree">
      <Sequence name="MainSeq">
        <Action ID="A"/>
        <Action ID="B"/>
      </Sequence>
    </BehaviorTree>
  </root>
  ```

- 当我们使用

  ```c++
  auto tree = factory.createTreeFromFile("tree.xml");
  ```

  来创建这棵树时，**BehaviorTree.CPP 会遍历整棵树**，并在遍历过程中给**每一个节点实例**分配一个**递增的整数ID**。

  上面的树中的UID可能是：

  | 节点    | node.UID() |
  | ------- | ---------- |
  | MainSeq | 1          |
  | A       | 2          |
  | B       | 3          |

- 日志输出：

  ```
  UID=1 | name=MainSeq | IDLE -> RUNNING
  UID=2 | name=A       | IDLE -> RUNNING
  UID=2 | name=A       | RUNNING -> SUCCESS
  UID=3 | name=B       | IDLE -> RUNNING
  UID=3 | name=B       | RUNNING -> SUCCESS
  UID=1 | name=MainSeq | RUNNING -> SUCCESS
  ```

---

然后我们来看看UID方式的**缺点**是什么意思？

- 我修改了一下上面的行为树：

  ```xml
  <root BTCPP_format="4">
    <BehaviorTree ID="MainTree">
      <Sequence name="MainSeq">
          <Action ID="Check"/>
          <Action ID="Check"/>
      </Sequence>
    </BehaviorTree>
  </root>
  ```

- 那么我们的日志输出可能是：

  ```
  UID=2 | name=Check
  UID=3 | name=Check
  ```

- 假如说我们的树很大，这样的输出就极容易造成混乱



#### 方式二：使用```TreeNode::fullPath()```

- fullPath：这是一个节点的**字符串形式的唯一标识**，包含节点在树中的层级信息

- fullPath的形式是从 ```当前子树根节点``` 一路到该节点的**路径字符串**

  ```
  first_subtree/nested_subtree/node_name
  ```

- fullpath的形式跟路径一样，而且这个路径清楚地描述了节点在树中的位置，便于人工阅读或日志输出。

---

**fullPath的生成规则**：

- 如果节点有`name` 属性，则fullPath用`name`
- 如果节点没有`name` 属性，则fullPath用`节点类型 + ::UID`

---

举个例子：

- 我有一棵行为树：

  ```xml
  <root BTCPP_format="4">
    <!-- 主树 -->
    <BehaviorTree ID="MainTree">
      <Sequence name="MainSeq">
        <Action ID="DetectObject"/>
        <SubTree ID="GraspSubTree" name="grasp"></SubTree>
      </Sequence>
    </BehaviorTree>
  
    <!-- 子树 -->
    <BehaviorTree ID="GraspSubTree">
      <Sequence name="GraspSeq">
        <Action ID="PlanGrasp"/>
        <Action ID="ExecuteGrasp"/>
      </Sequence>
    </BehaviorTree>
  </root>
  ```

- 那么这些节点的```fullPath```分别是：

  | 节点          | fullPath()                                   |
  | ------------- | -------------------------------------------- |
  | MainSeq       | MainTree/MainSeq                             |
  | DetectObject  | MainTree/MainSeq/DetectObject                |
  | grasp（子树） | MainTree/MainSeq/grasp                       |
  | GraspSeq      | MainTree/MainSeq/grasp/GraspSeq              |
  | PlanGrasp     | MainTree/MainSeq/grasp/GraspSeq/PlanGrasp    |
  | ExecuteGrasp  | MainTree/MainSeq/grasp/GraspSeq/ExecuteGrasp |



### 2.10.3 示例

- BT树的xml格式：

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree">
      <!-- 主树 -->
      <BehaviorTree ID="MainTree">
          <Sequence>
              <Fallback>
                  <AlwaysFailure name="failing_action"/>
                  <SubTree ID="SubTreeA" name="mysub"/>
              </Fallback>
              <AlwaysSuccess name="last_action"/>
          </Sequence>
      </BehaviorTree>
  
      <!-- 子树A -->
      <BehaviorTree ID="SubTreeA">
          <Sequence>
              <AlwaysSuccess name="action_subA"/>
              <SubTree ID="SubTreeB" name="sub_nested"/>
              <SubTree ID="SubTreeB" />
          </Sequence>
      </BehaviorTree>
  
      <!-- 子树A的子树B -->
      <BehaviorTree ID="SubTreeB">
          <AlwaysSuccess name="action_subB"/>
      </BehaviorTree>
  </root>
  ```

- 其**UID表**和**fullPath表**分别是：

  - **UID表**：

    | UID  | 对应节点（语义说明）                                  |
    | ---- | ----------------------------------------------------- |
    | 1    | MainTree 中的 `Sequence`（无 name）                   |
    | 2    | MainTree 中的 `Fallback`（无 name）                   |
    | 3    | `AlwaysFailure`（name = `failing_action`）            |
    | 4    | `SubTreeA` 的实例（name = `mysub`）                   |
    | 5    | SubTreeA 内的 `Sequence`（无 name）                   |
    | 6    | `AlwaysSuccess`（name = `action_subA`）               |
    | 7    | `SubTreeB` 的实例（name = `sub_nested`）              |
    | 8    | SubTreeB 内的 `AlwaysSuccess`（name = `action_subB`） |
    | 9    | `SubTreeB` 的实例（无 name）                          |
    | 10   | UID=9 对应的 SubTreeB 内的 `AlwaysSuccess`            |
    | 11   | `AlwaysSuccess`（name = `last_action`）               |

  - **fullPath表**：

    | UID  | fullPath                        |
    | ---- | ------------------------------- |
    | 1    | `Sequence::1`                   |
    | 2    | `Fallback::2`                   |
    | 3    | `failing_action`                |
    | 4    | `mysub`                         |
    | 5    | `mysub/Sequence::5`             |
    | 6    | `mysub/action_subA`             |
    | 7    | `mysub/sub_nested`              |
    | 8    | `mysub/sub_nested/action_subB`  |
    | 9    | `mysub/SubTreeB::9`             |
    | 10   | `mysub/SubTreeB::9/action_subB` |
    | 11   | `last_action`                   |

---

- C++代码：

  ```c++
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
  ```

  

# 3 高级教程

## 3.1 默认端口值

> [!NOTE]
>
> 默认端口值只会**XML中没有为该端口指定任何值**时才会被使用。
>
> 一旦XML中为端口指定了值（无论是字面量还是 Blackboard 绑定），**默认值就不会再生效**。

在C++文件中，当我们定义端口时，我们可以顺便添加端口的默认值，

**语法**：

- **输入端口**

  ```c++
  BT::InputPort<消息类型>("端口名", 具体的值, "描述")
  ```

- **输出端口**

  ```c++
  BT::OutputPort<消息类型>("端口名", 黑板条目, "描述")
  ```



### 3.1.1 默认输入端口

> [!TIP]
>
> 端口的消息类型可以使用`int`、`double`或`std::string`等**基础类型**
>
> 也可以使用**自定义类型**，如一个名为```Point2D```的结构体

- 在本例中我们使用一个名为```Point2D```的结构体，Point2D的定义：

  ```c++
  struct Point2D
  {
      double x;
      double y;
  };
  ```

  

#### 默认值

- 我们来看这样一个例子：

  ```c++
  BT::InputPort<Point2D>("input")
  ```

  - 这里 input端口 并没有默认值
  - 那么我们必须要在XML文件中定义该端口的默认值 或 有相应的黑板条目，否则代码会报错

- 再来一个例子：

  ```c++
  BT::InputPort<Point2D>("pointA", Point2D{1, 2}, "这是一个平面中的点");
  ```

  - 这里我们给 pointA端口 赋予了默认值 Point2D{1, 2}，这在C++语法中并无问题

  - 但是，如果我们实现了模板特化，即实现了```convertFromString<Point2D>()```，我们也可以这么写：

    ```c++
    BT::InputPort<Point2D>("pointA", "3,4", "这是一个平面中的点");
    ```

    

#### 默认黑板条目

我们也可以定义**端口的默认值** 指向一个 **黑板条目**。

- 举一个例子：

  - 这里我把 端口pointC的默认值 指向 黑板条目point的值

  ```c++
  BT::InputPort<Point2D>("pointC", "{point}", "端口的默认值指向一个黑板条目");
  ```

- 如果**端口名称**和**黑板条目**是**相同**的，我们还可以使用 `"{=}"`

  - 这里的 **{=}** 就指代了 **黑板条目pointD**

  ```c++
  // 下面两行代码是等价的
  BT::InputPort<Point2D>("pointD", "{=}", "...");
  
  BT::InputPort<Point2D>("pointD", "{pointD}", "...");
  ```



### 3.1.2 默认输出端口

>[!WARNING]
>
>`BT::OutputPort` 的 **默认端口值** 只能用于指定要写入的 **黑板条目**，而不能是字面量值。
>
>表示当 XML 中没有为该输出端口指定绑定关系时，节点默认将输出写入 黑板 中名为 **“黑板条目”** 的 key

当**端口名称**和**黑板条目**是**相同**的，我们也可以使用 `"{=}"`

```c++
BT::OutputPort<Point2D>("result", "{target}", "设置默认端口值为黑板条目{target}");
```



## 3.2 通过引用访问端口【实现零拷贝】

- **值语义**：

  在基础教程中，我们学习了用方法`getInput`从黑板复制值 和使用方法`setOutput`复制值到黑板

- **引用语义**：

  但是，当我们黑板中存储的对象的**复制代价成本很高**时，如：

  - 一个复杂的数据结构

  - 复制成本很高

  - 不可拷贝（例如 `std::mutex`、`std::unique_ptr` 等）

  那么这些值并不适合使用 **值拷贝**。而是应该 **直接引用 Blackboard 里的对象**。

- 那么怎么实现**直接引用 Blackboard 里的对象**呢？



### 方法1：黑板条目使用```share_ptr```传输数据

- 该方法就是通过指针来传输数据，在C++文件的```providedPorts```函数中的端口的数据类型都写为指针

  ```c++
  InputPort<std::shared_ptr<Pointcloud>>("cloud")
  ```

- 举个例子

  - 有一个复制成本很高的类对象，称为**pointcloud**

  ```xml
   <root BTCPP_format="4" >
      <BehaviorTree ID="SegmentCup">
         <Sequence>
             <AcquirePointCloud  cloud="{pointcloud}"/>
             <SegmentObject cloud="{pointcloud}"/>
         </Sequence>
      </BehaviorTree>
  </root>
  ```

  -  **AcquirePointCloud** 将写入黑板条目 `pointcloud`。

  - **SegmentObject** 将从`pointcloud`条目读取值。

  - 在这种情况下，我们的C++文件应该这样写：

    ```c++
    PortsList AcquirePointCloud::providedPorts()
    {
        return { OutputPort<std::shared_ptr<Pointcloud>>("cloud") };
    }
    
    PortsList SegmentObject::providedPorts()
    {
        return { InputPort<std::shared_ptr<Pointcloud>>("cloud") };
    }
    ```

- 方法 `getInput` 和 `setOutput` 可以像平常一样使用，并且仍然具有**值语义**，**值语义**就是对象在传递、读取或赋值时，是通过**“拷贝值”**来完成的，而不是共享同一个对象实例。

  但由于被复制的对象是一个 `shared_ptr`，我们实际上是通过引用访问点云实例，即我们其实是共享了同一个对象实例。



### 方法2：使用线程安全的```castPtr```

> [!IMPORTANT]
>
> 使用`shared_ptr`时，最显著的问题是：它**不是线程安全的**

使用castPtr的方法：

- 我们依旧使用上面那棵树，pointcloud是一个复制成本很高的对象

  ```xml
   <root BTCPP_format="4" >
      <BehaviorTree ID="SegmentCup">
         <Sequence>
             <AcquirePointCloud  cloud="{pointcloud}"/>
             <SegmentObject cloud="{pointcloud}"/>
         </Sequence>
      </BehaviorTree>
  </root>
  ```

- 在C++文件定义端口```providedPorts```时，我们直接使用一个普通的 `Pointcloud`，无需将其包装在 `std::shared_ptr` 里面，这样数据对象本身存储 ```Blackboard``` 中，而我们使用 ```指针``` 指向Blackboard的数据对象

  ```c++
  PortsList AcquirePointCloud::providedPorts()
  {
      return { OutputPort<Pointcloud>("cloud") };
  }
  
  PortsList SegmentObject::providedPorts()
  {
      return {InputPort<Pointcloud>("cloud") };
  }
  ```

- 在**给端口赋值**或**接收值**时，通过**指针或引用**访问 Pointcloud 实例

  ```c++
  // 从 Blackboard 获取端口 "cloud"，并自动对该条目上锁，any_locked离开作用域时自动释放
  if(auto any_locked = getLockedPortContent("cloud"))
  {
  	// 判断该端口是否还没初始化
      if(any_locked->empty())
      {
          // 初始化 Blackboard 条目，向 Blackboard 写入一个新对象，这个对象的类型是Pointcloud
          any_locked.assign(my_initial_pointcloud);
      }
      // 尝试把 Blackboard 中存储的对象 按原始类型 转换为 Pointcloud*
      else if(Pointcloud* cloud_ptr = any_locked->castPtr<Pointcloud>())
      {
      	// 成功把 Blackboard 中存储的对象 按原始类型 转换为 Pointcloud*
          // 额案后就可以对cloud_ptr进行操作
      }
  }
  ```

思考：能否使用```castPtr```搭配```shared_ptr```？ 答案是可以，但是没有必要。

- `castPtr` 搭配 `std::shared_ptr` 在技术上是可行的，但只会锁住指针本身而非对象内容（也就是说此时指针不能改变，但是指针指向的内容可以改变），既不能提升点云访问的安全性，又增加复杂度，因此在工程上没有必要。



## 3.3 子树模型与自动端口重映射

在章节2.6时，我们介绍了```<SubTree>```标签的端口重映射

我们考虑这样一种情况：当我们在多个位置使用相同的带端口的SubTree时，我们要复制粘贴多个同样的带端口的SubTree标签，这样让代码看上去很冗余。

所以为了让代码更加好看，我们引入 子树模型标签```<TreeNodesModel>``` 和 自动端口重映射属性```_autoremap```



### 子树模型 ```<TreeNodesModel>```

- ```<TreeNodesModel>```是用来给端口赋予默认值的

- 举个例子：

  我要多次引入这个ID为MoveRobot的SubTree，而且这三个 XML 属性 `target`、`frame` 和 `result`都是固定的

  ```xml
  <SubTree ID="MoveRobot" target="{move_goal}"  frame="world" result="{error_code}" />
  ```

- 那么我们就可以用```<TreeNodesModel>```包裹这个SubTree，并为端口定义默认值

  - ```<TreeNodesModel>```标签中不仅要声明端口，而且要声明该端口是输入端口还是输出端口

  - 数据流：（input和output都是相对于子树而言的）

    `input_port`：父树 -> 子树

    `output_port`：子树 -> 父树

  ```xml
    <TreeNodesModel>
      <SubTree ID="MoveRobot">
        <input_port  name="target"  default="{move_goal}"/>
        <input_port  name="frame"   default="world"/>
        <output_port name="result"  default="{error_code}"/>
      </SubTree>
    </TreeNodesModel>
  ```

- 当我们要使用```ID```为MoveRobot的子树时，就可以写：

  ```xml
  <SubTree ID="MoveRobot"/>
  ```

- 如果我们要修改子树中某个端口的值时（即不用默认值），就可以这样写：

  ```xml
  <SubTree ID="MoveRobot" frame="map" />
  ```



- 示例：

  ```xml
  <root BTCPP_format="4" main_tree_to_execute="MainTree">
      <!-- 定义TreeNodesModel标签，并赋予默认值 -->
      <TreeNodesModel>
          <SubTree ID="MoveRobot">
          <input_port  name="target"  default="{move_goal}"/>
          <input_port  name="frame"   default="world"/>
          <output_port name="result"  default="{error_code}"/>
          </SubTree>
      </TreeNodesModel>
  
      <!-- 主树 -->
      <BehaviorTree ID="MainTree">
          <SetBlackboard output_key="move_goal" value="pick_pose"/>   <!-- 创建端口并赋予初始值 -->
          <SubTree ID="MoveRobot"/>
          <SaySomething message="{error_code}"/>
      </BehaviorTree>
  
      <!-- 子树 -->
      <BehaviorTree ID="MoveRobot">
          <MoveToPose goal="{target}" frame="{frame}" result="{result}"/>
      </BehaviorTree>
  </root>
  ```



### 自动映射 ```_autoremap```

当子树中的条目名称与父树名称**相同**时，可以使用```_autoremap```

如：

```xml
<SubTree ID="MoveRobot" target="{target}"  frame="{frame}" result="{result}" />
```

可以替换为：

```xml
<SubTree ID="MoveRobot" _autoremap="true" />
```

我们也可以修改特定的端口，并自动映射其他端口：

```xml
<!-- 修改frame端口的值，并自动映射target和result端口 -->
<SubTree ID="MoveRobot" _autoremap="true" frame="world" />
```

> [!WARNING]
>
> - 属性 `_autoremap="true"` 将自动重新映射子树中的**所有**条目，除非**它们的名称以下划线（字符 "_"）开头。
> - 当树中存在```_autoremap```属性时，如果有一些变量以字符"_"开头，就代表这是**该树**的**私有条目**，此时```_autoremap="true"```并不会映射这些条目。
> - 以字符"_"开头的**条目**只在存在```_autoremap```属性时才是 **私有条目**，否则只是一个没有任何含义的 **普通条目**



## 3.4 替换规则与测试节点

### 3.4.1 替换规则

我们来看这样两种情况：

- **功能模块复用**：当行为的“语义一致”（同一种行为），但具体实现依赖于运行模式、平台或策略时（如真机架构不同 / 机器人的控制算法不同），可以通过替换规则在建树阶段注入不同的节点实现。（当然，如果你可以在ConditionNode中来判断某些条件，那我更推荐你去写ConditionNode）

  > [!NOTE]
  >
  > 如果你想“运行时根据条件选行为” -> 用 BT 控制节点
  > 如果你想“同一个行为，换一种实现” -> 用替换规则

- **项目测试**：在现实项目测试时，有时我们 **想要测试树的数据流传输（树的运行逻辑的正确与否）**，而**不想执行真实的行为节点逻辑**，那么我们可以：把某些真实节点替换成“**简单的测试节点**”（比如把一个复杂的任务节点变为只有返回 SUCCESS/FAILURE这一逻辑的节点）

因此，BT.CPP提供了```替换规则```机制，该机制让我们在c++文件创建行为树时**把指定节点换成别的节点**或**TestNode**

替换规则的使用：

```c++
factory.addSubstitutionRule(
    "要替换的节点的路径",
    一个新节点
);
```





### 3.4.2 测试节点```TestNode```

1. **概念**

   TestNode 本质上是一个 **实现了简单行为的 Action 节点**，用于替代真实节点：

   - 它可以被配置为 **返回固定的状态**（SUCCESS 或 FAILURE）
   - 可以选择 **同步** 或 **异步** 行为**（在异步情况下可以配置超时时间）**
   - 还能执行简单的“后置脚本”，比如模拟设置输出 port

2. **TestNode怎么用**

   TestNode是在C++文件中定义的

   ```c++
   // 表示一直返回 SUCCESS 的 TestNode
   TestNodeConfig(BT::NodeStatus::SUCCESS)
   ```

   ```c++
   // 模拟异步节点
   /*
   	行为：
   	第一次 tick -> 返回RUNNING
   	500ms 后 -> 返回SUCCESS
   */
   BT::TestNodeConfig cfg;
   cfg.return_status = BT::NodeStatus::SUCCESS;
   cfg.async_delay = std::chrono::milliseconds(500);
   ```

   ```c++
   // 模拟超时 / 长时间运行
   /*
   	行为：
   	第一次 tick -> 返回RUNNING
   	10s 后 -> 返回SUCCESS
   */
   BT::TestNodeConfig cfg;
   cfg.return_status = BT::NodeStatus::RUNNING;
   cfg.async_delay = std::chrono::seconds(10);
   ```

   ```c++
   // 模拟“带输出 port 的节点”
   /*
       行为：
       直接返回 SUCCESS
       往 blackboard 写入 grasp条目
   */
   BT::TestNodeConfig cfg;
   cfg.return_status = BT::NodeStatus::SUCCESS;
   cfg.post_script = R"(
       grasp := "top_grasp"
   )";
   ```

3. **使用示例**

   假设原来树中有一个执行复杂动作的节点：

   ```xml
   <MyComplexAction name="approach_object"/>
   ```

   在测试时想替换成一个简单的节点，只要在c++代码中添加替换规则：

   ```c++
   factory.addSubstitutionRule(
       "*/approach_object",                   // 匹配节点全路径
       TestNodeConfig("SUCCESS")              // 用一直返回 SUCCESS 的 TestNode替换
   );
   ```

   然后跟往常一样创建树：

   ```c++
   auto tree = factory.createTreeFromFile("my_tree.xml");
   ```

   这个时候所有名为**approach_object的节点**都被替换为**测试节点**



### 3.4.3 JSON配置

1. **JSON 配置文件的作用是：**

   **在不修改 XML 行为树、也不重新编译 C++ 的情况下，**
   **用配置文件来定义“哪些节点要被替换、替换成什么行为”。**

2. **JSON 配置文件的写法：**

   ```json
   {
     // 定义“测试节点”
     "TestNodeConfigs": {
       // TestNode 的“名字”
       "MyTest": {	
         /*
           该 TestNode 的行为，含义：
           tick 第一次 → RUNNING
           2000 ms 之后 → 返回SCCESS，并写入黑板的 msg条目
         */
         "async_delay": 2000,
         "return_status": "SUCCESS",
         "post_script": "msg ='message SUBSTITUED'"
       }
     },
   
     // 定义树中要被替换的节点
     // 统一格式： "匹配规则": "替换成的节点"
     "SubstitutionRules": {
       "mysub/action_*": "TestAction",	// 树中所有full path匹配 mysub/action_*的节点 -> 替换成名为 TestAction 的节点（在该config文件没有定义）
       "talk": "TestSaySomething",		// 树中名字叫 talk 的节点 -> 替换成 TestSaySomething（在该config文件没有定义）
       "last_action": "MyTest"			// 树中 名字叫 last_action 的节点 -> 替换成 TestNodeConfigs 里定义的 MyTest
     }
   }
   ```

3. **怎么在C++文件中使用该JSON文件**

   ```c++
   #include <behaviortree_cpp/bt_factory.h>
   
   using namespace BT;
   
   int main()
   {
       BehaviorTreeFactory factory;
   
       // 1️⃣ 注册你所有 可能会用到的节点类型
       factory.registerNodeType<DetectObject>("DetectObject");
       factory.registerNodeType<Talk>("Talk");
       factory.registerNodeType<DoSomething>("DoSomething");
       factory.registerNodeType<TestSaySomething>("TestSaySomething");
       factory.registerNodeType<TestAction>("TestAction");
       // MyTest节点在JSON文件中定义，所以这里不用定义
   
       // 2️⃣ 加载 JSON 替换规则
       factory.loadSubstitutionRules("substitution.json");
   
       // 3️⃣ 创建行为树（此时规则会自动生效）
       auto tree = factory.createTreeFromFile("tree.xml");
   
       // 4️⃣ 正常 tick
       while (true)
       {
           tree.tickWhileRunning();
       }
   }
   ```



## 3.5 全局黑板

**为什么需要一个"全局黑板"？**

- 在之前，BT.CPP强调“作用域黑板”（即每个树维护其自己的黑板）的重要性
- 然而，在某些情况下，可能需要有一个真正"全局"的黑板，可以直接从每个子树访问，而无需重新映射。例如这些情况：
  - 机器人运行状态（一个机器人同一时刻应该只有一种状态，所以理应所有节点共享数据）
  - 在外部线程写入/读取黑板的数据



### 3.5.1 黑板的层次结构

- 考虑一个包含两个子树的简单树：

  <img src="assets/tree_hierarchy-56dab79b138903144f65368898a3ad0f-1768965698080-1.png" alt="tree_hierarchy.png" style="zoom:50%;" />

  - 图中有主树MainTree，两个子树SubtreeA和SubtreeB
  - 每个树都对应了一个黑板，即MainTree的黑板是BB1，SubTreeA的黑板是BB2，SubTreeB的黑板是BB3

  - 这些独立黑板的生命周期与其各自的 Subtree 紧密相关



- 我们可以这样实现一个外部的"全局黑板"：

  <img src="assets/bb_hierarchy-c85c83b6c61464605231def7f2db1557-1768966415869-4.png" alt="bb_hierarchy.png" style="zoom:50%;" />

  ```c++
  // 创建一个独立于BT树外的全局黑板
  auto global_bb = BT::Blackboard::create();
  
  // 创建一个BT树中主树的黑板，引用全局黑板，但是生命周期归BT树管理
  auto maintree_bb = BT::Blackboard::create(global_bb);
  
  // 创建主树
  auto main_tree = factory.createTree("MainTree", maintree_bb);
  ```

  - 实例 `global_bb` 存在于行为树"外部"，如果对象 `main_tree` 被销毁，它将仍然存在。
  - 可以使用 `set` 和 `get` 方法轻松访问全局黑板。



### 3.5.2 如何从树中访问顶层黑板

> **顶层黑板**：位于根或层次结构中的黑板。在上述代码中，`global_bb` 成为顶层黑板。

自 BT.CPP 的 **4.6** 版本起，引入了一种新的语法，通过在条目名称前添加前缀 ```@```，可以无重映射地访问顶层黑板。

例如：

```xml
<!-- 端口val 将搜索顶层黑板中的 条目value，而不是本地黑板 -->
<PrintNumber val="{@value}" />
```



# 4 与ROS2集成 ```BehaviorTree.ROS2```

> [!WARNING]
>
> 请注意，BehaviorTree.ROS2仅与以下版本兼容：
>
> - **BT.CPP** 4.6 或更高版本。
> - **ROS2** Humble 或更高版本。
> - 因为BehaviorTree.ROS2难以配置，所以这里只做介绍



## 4.1 ```BehaviorTree.ROS2```概述

> [!WARNING]
>
> [BehaviorTree.ROS2网址](https://github.com/BehaviorTree/BehaviorTree.ROS2)
>
> 有些词相同，但在 **ROS** 或 **BT.CPP** 的上下文中具有不同的含义。
>
> 特别是"Action"和"Node"这两个词：
>
> - `TreeNode` vs `rclcpp::Node`
> - `BT::Action` vs `rclcpp_action`

1. **BehaviorTree.CPP 和 ROS2 的关系**

   BehaviorTree.CPP 是机器人领域里非常常用的行为树框架，在 ROS 生态中被大量使用。因此就有了BehaviorTree.ROS2

2. **BehaviorTree.ROS2 是什么？**

   官方提供了一套**现成的 ROS2 封装（wrapper）**，叫 **BehaviorTree.ROS2**，它可以让你：

   - 很快写出 **能和 ROS2 通信的 BT 节点**
   - 不用自己手写 rclcpp + BT.CPP 的胶水代码

   比如：

   - BT Action 节点 <-> ROS2 Action
   - BT Service 节点 <-> ROS2 Service
   - BT Condition 节点 <-> ROS2 Topic

3. **引入ROS2后的BT树项目的```系统架构思想```**

   - **中央大脑【只决策】**：系统中，要用作中央大脑的ROS2节点只能有一个

     该节点的功能：

     - 只负责 **决策和流程控制**
     - 用 **BehaviorTree.CPP** 来实现

   - **工具节点【只干活】**：除负责中央逻辑处理的ROS2节点外，**其他ROS2节点**都应该是辅助中央节点的“**工具人**”

     它们的特点：

     - 不做决策
     - 通过 Service / Action / Topic 被调用

   - 系统架构图，里面的每个紫色框都是一个节点

     ```mermaid
     flowchart TD
         TP["Task Planner<br/>(BehaviorTree.CPP)<br/>决策 & 行为执行"]
     
         TP -->|Action| ARM["名字：arm_controller<br/>类型：ROS2 Action<br/>描述：机械臂运动"]
         TP -->|Service| GRIP["名字：gripper_node<br/>类型：ROS2 Service<br/>描述：夹爪控制"]
         TP -->|Service| PER["名字：perception_node<br/>类型：ROS2 Service<br/>描述：目标识别"]
         TP -->|Action| PLAN["名字：motion_planner<br/>类型：ROS2 Action<br/>描述：轨迹规划"]
         TP -->|Topic| SENSE["名字：force_sensor<br/>类型：ROS2 Topic<br/>描述：力/状态反馈"]
     
         PER -->|结果| TP
         GRIP -->|夹爪状态| TP
         ARM -->|机械臂各个关节角度| TP
         PLAN -->|规划结果| TP
         SENSE -->|传感器数据数据| TP
     
     ```

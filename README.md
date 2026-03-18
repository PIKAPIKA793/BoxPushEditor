# 推箱子关卡编辑器工具 - 项目说明文档

**项目版本:**  Unreal Engine 5.5.4 **工具类型:** 游戏内运行时关卡创建与模拟测试工具

## 游戏操作方式说明

-W A S D进行移动

## 关卡编辑器使用说明

关卡编辑器分为两种模式：编辑模式和测试模式

### 编辑模式

1.支持新建关卡、及关卡数据的保存和读取（关卡数据存在项目目录下：BoxPushEditor\Saved\CustomLevels）

2.支持使用地形笔刷和放置物笔刷分别绘制基础地形和游戏机制。

#### 具体操作步骤

1.启动编辑器关卡（BoxPushEditorMap），开始编辑

2.新建关卡：可以直接通过新建关卡按钮新建一个具有预设大小基础地形的关卡

3.使用地形刷：通过对应UI按钮切换不同的绘制工具，进行关卡编辑。

快捷键：

​	1）地形绘制中1、2键切换地面\阻挡
​	2）Q键-切换绘制、擦除模式
​	3）地形绘制中：鼠标滚轮切换绘制笔刷大小
​	4）鼠标左键：进行操作
​	5）W A S D键：视角移动

4.保存文件：通过保存按钮进行关卡数据的保存

5.加载文件：点击屏幕右侧关卡列表的关卡即可加载关卡数据

### 测试模式

支持直接模拟测试游玩当前打开的关卡，完成后返回编辑模式即可



## 代码架构说明

- 关卡数据：定义FLevelData（囊括地形数据Grid和放置物数据Placement）

- 编辑工具：定义  [AGridBrushTool](vscode-file://vscode-app/e:/VSCODE/Microsoft VS Code/resources/app/out/vs/code/electron-browser/workbench/workbench.html)、[APlacementBrushTool](vscode-file://vscode-app/e:/VSCODE/Microsoft VS Code/resources/app/out/vs/code/electron-browser/workbench/workbench.html) 处理编辑网格逻辑。

- 管理系统：定义GridManager、PlaceMentManager和LevelDataManager管理对应的模块和功能处理函数

- 总控：使用UBoxPushEditorSubsystem作为测试和编辑两个关卡的执行核心类

  游玩关卡的逻辑主要由蓝图实现。
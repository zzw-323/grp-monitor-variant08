# 学期作业报告

> 本报告为中文版，内容与俄文原文 [REPORT_RU.md](REPORT_RU.md) 一致；
> 报告中的课程要求截图保留俄文原文。

**课程：** 编程技术  
**题目 08：** 燃气调压站（ГРП）  
**课题：** 燃气调压站参数采集与监控系统

---

**完成人：** Чжан Цзывэнь

**班级：** P-367  
**指导教师：** Канашев Евгений Александрович  
**年份：** 2026

---

## 目录

1. 封面
2. 任务（题目、要求）
3. 项目计划（WBS、里程碑、风险）
4. UML 模型
5. 架构：采用的设计模式
6. 实现：关键决策
7. 测试
8. 构建与文档
9. 结论与角色分工
10. 附录

## 2. 任务

### 2.1 题目 08 说明

**用途：** 将燃气压力降低并维持在给定水平，供给用户使用。

**设备：** 调压器（工作管路和备用管路）、安全阀、过滤器、切断阀、燃气流量计。

**受控参数：**

- 进口压力，MPa —— 低于 `0.3` 或高于 `0.6` 时预警；
- 出口压力，MPa —— 相对设定值偏差 `±10 %` 时预警，偏差 `±20 %` 时报警；
- 燃气流量，m³/h；
- 燃气温度，°C；
- 可燃气体浓度，% 爆炸下限（НКПР）—— 大于 `10` 时预警，大于 `20` 时报警；
- 调压器状态。

**状态与报警：**

- 正常 —— 出口压力处于设定值，无可燃气体泄漏；
- 预警 —— 压力偏差、过滤器堵塞；
- 报警 —— 压力超出设定范围、安全阀动作、可燃气体浓度超限、调压器故障。

**派生指标与报告：** 累计燃气流量，管路切换次数；报告包含调压站事件和供气情况。

### 2.2 产品要求

1. 配置对象的“传感器”集合：阈值、计量单位 —— 通过配置文件或命令行参数设置。
2. 获取参数值：模拟测量（伪随机数发生器或读取日志文件）。
3. 监控与记录：将参数值和事件记录到文本文件和/或控制台。
4. 阈值控制：区分正常、预警和报警状态；通知订阅者（日志、屏幕）。
5. 计算区间内的派生指标（平均值、最小值/最大值、累计流量）。
6. 按用户请求生成报告。

强制性技术要求：使用不少于三种设计模式，提供 UML 模型，使用 GoogleTest
编写模块测试，能够用 CMake 构建，生成 Doxygen 文档，并将代码存放在 Git 仓库中。

![产品要求与强制性技术要求](requirements/requirements_core.png)

*课程任务书摘录：产品要求与强制性技术要求。*

### 2.3 实现语言说明

任务书中规定的是 C++ 控制台应用。经与指导教师确认，本次源代码采用 **C11** 实现。
面向对象的设计思想仍然保留：接口通过带操作函数表的结构体（函数指针 vtable）
表示，Adapter、Strategy、Factory Method、Observer 和 Command 模式均不依赖类继承。
GoogleTest 测试本身需要 C++，因此测试代码使用 C++17；这不改变主要产品所用的语言。

### 2.4 报告结构要求

![报告结构要求](requirements/requirements_report_structure.png)

*课程任务书摘录：报告必须包含的结构。*

本报告按照上述结构编写，依次包含封面、任务、项目计划、UML 模型、架构与设计模式、
实现、测试、构建与文档、结论以及附录。

## 3. 项目计划

### 3.1 WBS

| 编号 | 工作 | 成果 |
|---|---|---|
| 1 | 分析题目 08 的要求 | 参数、阈值、事件清单 |
| 2 | 架构与 UML 设计 | 用例图、类图、顺序图、状态图 |
| 3 | 配置文件和配置解析 | `config.c`、`config/grp.conf` |
| 4 | 测量数据源 | PRNG 仿真、CSV 适配器、工厂、策略 |
| 5 | 监控核心 | 分类器、事件、观察者、统计 |
| 6 | 派生指标与报告 | `stats.c`、`report.c` |
| 7 | 控制台界面和命令 | `main.c`、`commands.c`、`app.c` |
| 8 | 模块测试 | 54 个 GoogleTest 测试 |
| 9 | 构建与文档 | CMake、Doxygen、README、报告 |
| 10 | 演示与答辩 | `mixed` 场景、CSV、报告 |

### 3.2 里程碑

| 里程碑 | 内容 | 完成标准 |
|---|---|---|
| M1 | 需求与领域模型 | 参数、阈值、事件达成一致 |
| M2 | 架构与 UML | 图表与所选模块一致 |
| M3 | 核心与数据源 | 仿真和 CSV 能产生测量数据，分类器工作正常 |
| M4 | 日志、统计、报告 | 能生成文本报告和事件日志 |
| M5 | 测试与构建 | CMake 构建成功，所有 GoogleTest 测试通过 |
| M6 | 文档与答辩 | Doxygen、报告和演示场景完备 |

### 3.3 风险

| 风险 | 影响 | 缓解措施 |
|---|---|---|
| 对阈值的理解不一致 | 分类错误 | 在配置中建立规则表，并测试边界值 |
| CSV 解析错误 | 丢失测量数据 | 错误信息包含行号，测试 BOM、CRLF 和字段错误 |
| C 语言实现设计模式的难度 | 代码混乱 | 统一使用 `ops` 接口风格，隔离各模块 |
| 事件不断累积 | 内存增长 | 通过 `history_limit` 限制历史长度，并统计丢弃事件数 |
| 集成错误 | 构建失败 | 使用 CMake、CI 配置和 Engine/Commands 端到端测试 |
| 仿真结果不可复现 | 结果不一致 | 使用确定性的 `xorshift32` 和固定 seed |

### 3.4 Git 组织

项目采用 `main`/`develop`/`feature/*` 分支模式，提交粒度保持原子性，使用 pull
request 模板进行审查，并在解决冲突后重新构建和运行测试。具体流程见
[GIT_WORKFLOW.md](GIT_WORKFLOW.md)，CI 配置位于 `.github/workflows/ci.yml`。
仓库已发布在 https://github.com/zzw-323/grp-monitor-variant08；完整的发布、
Actions、Pages、分支保护和 Release 设置见 [GITHUB_SETUP.md](GITHUB_SETUP.md)。

## 4. UML 模型

### 4.1 用例图

![用例图](uml/use_cases.png)

参与者：**配置人员**（阈值、单位、数据源）、**操作员**（命令、报告）、
**测量数据源**（PRNG 或 CSV）、**订阅者**（日志和控制台）。主要用例“获取测量数据”
包含状态分类；分类过程包含通知订阅者、计算指标和维护日志。生成报告包含指标计算。
调压站的外部事件（管路切换、调压器故障、安全阀动作、供气中断与恢复）在说明性注释
中单独列出。

### 4.2 类图

![类图](uml/classes.png)

类图包含四组类型：

- **数据与配置** —— `GrpConfig`、`GrpReading`、`GrpEvaluation`；
- **数据源** —— 接口 `GrpReadingSource`、适配器 `GrpSimSource` 和
  `GrpFileSource`、工厂 `GrpSourceFactory`、策略 `GrpSimStrategy` 及其四个变体；
- **核心与观察者** —— `GrpEngine`、`GrpStatistics`、`GrpEvent`、`GrpEventBus`、
  接口 `GrpObserver`、控制台和文件观察者以及工具类 `GrpReport`；
- **应用与命令** —— `GrpApplication`、`GrpCommandRegistry`、接口 `GrpCommand`
  以及具体命令。

箭头表示主要依赖关系和接口实现；类字段中标注了类型引用，以保证图表可读。
完整的函数签名见 `include/grp/*.h` 头文件。

### 4.3 顺序图

![顺序图](uml/sequence.png)

图中展示命令 `read N` 的执行循环：命令注册表将请求传给应用，应用从数据源取得
一次测量并交给核心。核心对参数分类、检测状态变化、通过 `GrpEventBus` 发布事件、
更新统计和状态。对于每个事件，事件总线调用观察者的 `on_event()`。图的下方说明了
报告生成场景：`report [file]` 调用 `GrpReport::write()`/`save()`，后者使用核心的
统计数据和事件历史。

### 4.4 状态图

![状态图](uml/states.png)

调压站状态由各传感器和设备状态的最高等级决定。图中给出正常、预警和报警状态之间的
转换，包括安全阀动作、调压器故障、可燃气体浓度超限和出口压力偏差 `±20 %` 时的
直接转换。每次测量都会记录日志，与状态是否变化无关。工作管路与备用管路的切换
属于事件 `LINE_SWITCH`，但不会使系统进入预警或报警状态。

## 5. 架构：采用的设计模式

| 模式 | 实现位置 | 作用 | 采用理由 |
|---|---|---|---|
| Adapter | `GrpFileSource`、`GrpSimSource` | 将 CSV 和 PRNG 适配为 `GrpReadingSource` | 核心不依赖数据源的格式 |
| Strategy | `GrpSimStrategy` 以及 `normal`/`warning`/`emergency`/`mixed` 配置 | 可替换的测量生成算法 | 修改仿真场景无需修改核心 |
| Factory Method | `grp_source_factory_create()`、按配置选择策略 | 按类型创建具体数据源 | 为数据源提供统一扩展点 |
| Observer | `GrpEventBus`、`GrpObserver`、`ConsoleObserver`、`FileObserver` | 通知订阅者参数值和事件 | 日志和屏幕可独立接入，新增接收者方便 |
| Command | `GrpCommandRegistry`、`GrpCommand` 以及 `read`/`report`/`reset` 等命令 | 封装用户请求 | 统一解析、帮助显示和界面扩展 |

在 C 语言中，接口用操作结构体定义。例如，数据源接口如下：

```c
typedef struct GrpReadingSourceOps {
    const char *name;
    GrpSourceResult (*next)(GrpReadingSource *source, GrpReading *out,
                            char *err, size_t errsz);
    void (*destroy)(GrpReadingSource *source);
} GrpReadingSourceOps;
```

具体实现填充操作函数表，核心只与 `GrpReadingSource *` 交互。这样在不使用继承的
情况下保留了 Adapter 模式的优势。`GrpSimStrategy`（策略）、`GrpObserver`
（包含 `on_event`/`destroy` 的表）和 `GrpCommandOps`（名称、帮助、execute）
也采用类似结构。

### 5.1 为什么选择这些模式

- 数据源必须可替换，因此使用 Adapter 和 Factory Method；
- 仿真场景需要可复现地展示正常、预警和报警状态，因此使用 Strategy；
- 控制台和文件日志不应写进业务逻辑，因此使用 Observer；
- 控制台界面应能扩展而不使 `main()` 膨胀，因此使用 Command。

项目没有显式使用 Singleton 和 State 模式：配置对象显式传递，调压站状态由各传感器
状态的最高等级计算得出；这样可以减少隐藏的全局状态并简化测试。

## 6. 实现：关键决策

### 6.1 模块

| 文件 | 用途 |
|---|---|
| `include/grp/types.h`、`src/types.c` | 领域类型及其字符串表示 |
| `include/grp/config.h`、`src/config.c` | 默认值、INI 解析、校验 |
| `include/grp/classifier.h`、`src/classifier.c` | 阈值判断和 `GrpEvaluation` 计算 |
| `include/grp/source.h`、`src/source*.c` | 数据源接口、PRNG 仿真、CSV |
| `include/grp/event.h`、`src/event.c` | 事件和 Observer 事件总线 |
| `include/grp/observer.h`、`src/observer.c` | 控制台和文件观察者 |
| `include/grp/engine.h`、`src/engine.c` | 处理核心、状态转换、日志、计数器 |
| `include/grp/stats.h`、`src/stats.c` | 平均值、最小值/最大值、流量积分 |
| `include/grp/report.h`、`src/report.c` | 文本报告 |
| `include/grp/app.h`、`src/app.c` | 数据读取、状态和统计输出 |
| `include/grp/commands.h`、`src/commands.c` | 命令注册表和参数解析 |
| `src/main.c` | CLI、REPL、配置和观察者 |
| `tests/test_*.cpp` | GoogleTest 测试集 |

### 6.2 分类与状态转换

核心调用 `grp_classify_reading()` 得到 `GrpEvaluation`：总体状态、所有传感器状态、
出口压力偏差和供气标志。随后 `grp_engine_process()` 执行以下操作：

1. 发布 `READING` 事件；
2. 将传感器状态与上一次测量比较，生成 `PARAM_CHANGE`；
3. 总体状态变化时生成 `STATE_CHANGE`；
4. 记录调压器故障、安全阀动作、管路切换；
5. 判断供气状态转换（`GAS_SUPPLY_LOST`/`RESTORED`）；
6. 更新统计并保存本次测量作为下一次的前值。

事件不仅发布给订阅者，还保存在长度受 `history_limit` 限制的历史中；早期事件被删除
时递增 `events_dropped` 计数器。报告中会显示该计数。

### 6.3 流量计算

累计流量在相邻测量之间用梯形法计算：

```text
deltaV = ((Q[i-1] + Q[i]) / 2) * (deltaT / 3600)
```

其中 `Q` 为流量，单位 m³/h；`deltaT` 为时间间隔，单位秒。零间隔和负间隔不参与
积分。六个数值参数均保存平均值、最小值和最大值。

### 6.4 仿真

`xorshift32` 保证结果具有确定性。`warning` 配置按阶段产生：低进口压力、出口压力
`+12…17 %`、过滤器堵塞、可燃气体浓度 `12…18 %`、高进口压力。`emergency` 配置
产生：出口压力 `+25…35 %`、浓度 `>20 %` 并触发安全阀、调压器故障以及多种故障
组合。`mixed` 是 24 步场景，依次出现备用管路切换、四类预警、报警和恢复正常。
题目 08 的默认阈值为 `0.3/0.6 MPa`、`±10/±20 %`、`10/20 %` 爆炸下限、`6 kPa`。

### 6.5 控制台界面

`main.c` 解析参数、加载配置、应用 `--set` 和命令行选项，创建数据源、核心和观察者。
在交互模式下，`commands.c` 对输入行进行分词并支持引号，在注册表中查找命令并调用
`execute()`。`read` 命令使用 `default_cycles`；不带参数的 `report` 将报告打印到
输出流，带参数时保存到文件。`reset` 命令清空当前统计区间，但保留最后一次测量，
以便正确检测状态转换。

## 7. 测试

测试位于 `tests/`，使用 GoogleTest 1.14.0 编译，由 CTest 运行。既有单元测试，也有
集成测试（Engine + Bus + Observer、Command + Application、CSV 数据源）。

| 测试套件 | 测试数 | 主要检查内容 |
|---|---:|---|
| `ConfigTest` | 8 | 默认值、类似 `--set` 的参数覆盖、INI、带行号的错误 |
| `ClassifierTest` | 9 | 进口/出口边界、浓度、过滤器、备用/故障、安全阀、可选阈值 |
| `SourceTest` | 11 | 4 种配置、确定性、间隔、CSV、BOM/CRLF、错误、EOF、工厂 |
| `StatsTest` | 5 | 最小值/最大值/平均值、梯形积分、非法区间、重置 |
| `EngineTest` | 9 | 事件、状态转换、管路、供气、历史、重置、NaN |
| `ReportTest` | 6 | 报告章节、保存、观察者、路径错误 |
| `CommandsTest` | 6 | 命令、引号、重置、`quit`、非法输入 |
| **合计** | **54** | **全部通过** |

输出片段：

```text
[==========] Running 54 tests from 7 test suites.
[==========] 54 tests from 7 test suites ran.
[  PASSED  ] 54 tests.
```

测试了两种构建配置：MSVC 19.52（Visual Studio 18，CMake）和 GCC 16.2。项目代码
在编译时没有警告。CI 面向 Windows/MSVC 和 Linux/GCC 配置。

测试用例覆盖了关键风险：错误阈值、边界值、CSV 格式、供气中断、重复事件、历史溢出、
统计区间重置、命令行错误和非法路径。全部 54 个测试名称见附录 10.4。

## 8. 构建与文档

### 8.1 构建

要求：CMake 3.16 及以上、C11/C++17 编译器、Doxygen（可选）。GoogleTest 1.14.0
已包含在 `third_party/googletest` 中。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Visual Studio 构建：

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

选项：`-DGRP_BUILD_TESTS=OFF` 可关闭测试；`cmake --build build --target docs`
在找到 Doxygen 时生成文档。

### 8.2 演示

```powershell
.\build\Release\grp-monitor.exe --config config\grp.conf --profile mixed --cycles 24 `
    --log logs\grp.log --report reports\grp_report.txt --quiet
```

运行后生成数值/事件日志和文本报告；在 `mixed` 场景下共有 49 条事件。示例文件位于
`docs/examples/`。

### 8.3 Doxygen

配置文件为 `docs/Doxyfile`，源代码和 Markdown 文档均纳入生成范围。HTML 输出位于
`docs/doxygen/html/index.html`。

![Doxygen 首页](screenshots/doxygen.png)

### 8.4 Git 与 GitHub

仓库已创建并公开：https://github.com/zzw-323/grp-monitor-variant08。
当前包含 `main` 和 `develop` 分支，版本由标签 `v1.0.0` 标记，已配置 remote `origin`。
项目包含以下 GitHub 基础设施和文档：

- `.github/workflows/ci.yml` —— 在 Ubuntu/GCC 和 Windows/MSVC 上执行 CMake 构建和
  54 个 GoogleTest 测试；
- `.github/workflows/docs.yml` —— Doxygen 构建并发布到 GitHub Pages；
- `.github/workflows/release.yml` —— 由 `v*` 标签触发，生成 Windows/Linux 归档、
  `SHA256SUMS.txt` 和 GitHub Release；
- `.github/dependabot.yml` —— 每周更新 GitHub Actions 版本；
- issue 表单、pull request 模板，以及 `CONTRIBUTING.md`、`SECURITY.md`、
  `CODE_OF_CONDUCT.md`、`CHANGELOG.md`；
- 发布步骤见 [GITHUB_SETUP.md](GITHUB_SETUP.md)。

`CMake CI` 工作流在两种平台上验证构建和测试，`Documentation` 将 Doxygen 发布到
GitHub Pages，`Release` 按标签生成归档。仓库和文档页面链接见附录。

## 9. 结论与角色分工

### 9.1 结论

- 实现了任务书第 3 节的全部功能：配置、两种数据源、日志记录、阈值控制、订阅者
  通知、统计和报告。
- 应用了五种设计模式；C 语言风格的接口在不使用继承的前提下保持了可扩展性，并
  避免了全局状态。
- UML 模型与模块和类型名称一致；顺序图和状态图解释了关键场景。
- CMake 构建、54 个 GoogleTest 测试和 Doxygen 文档证明项目可运行且可复现。
- 方案限制：本应用完成监控和计算，但不控制实际阀门；供气状态由安全阀和调压器
  的状态推定。若要接入真实设备，需要实现测量数据源驱动；必要时还需增加
  SCADA/OPC 适配器。

### 9.2 角色分工

| 角色 | 职责 | 执行人 |
|---|---|---|
| 分析/架构 | 需求、UML、设计模式、API | Чжан Цзывэнь |
| 核心开发 | 配置、分类器、数据源、事件、统计、报告 | Чжан Цзывэнь |
| 界面开发与测试 | CLI、命令、GoogleTest、CMake、Doxygen、文档 | Чжан Цзывэнь |

角色分工和完成人姓名见封面，并在答辩时确认。

## 10. 附录

### 10.1 仓库链接

**URL：** https://github.com/zzw-323/grp-monitor-variant08  
**GitHub Pages：** https://zzw-323.github.io/grp-monitor-variant08/  
**主分支：** `main`  
**开发分支：** `develop`  
**版本标签：** `v1.0.0`

### 10.2 交付内容

- `CMakeLists.txt` —— 构建 `grp_core` 库、`grp-monitor` 应用和测试；
- `include/grp/` —— 公共 API；
- `src/` —— 实现；
- `tests/` —— 54 个 GoogleTest 测试；
- `config/grp.conf` —— 题目 08 的配置；
- `data/readings.csv` —— CSV 日志示例；
- `docs/REPORT.md`、`docs/REPORT_RU.md`、`docs/uml/`、`docs/Doxyfile` —— 文档（中文版和俄文原文）；
- `docs/GITHUB_SETUP.md` —— 发布、Pages 和 Release 步骤；
- `docs/requirements/` —— 课程任务书原始页面及文字整理；
- `docs/LISTINGS.md` —— 源代码和测试代码完整清单；
- `.github/workflows/` —— CI、Documentation、Release；
- `CONTRIBUTING.md`、`SECURITY.md`、`CODE_OF_CONDUCT.md`、`CHANGELOG.md`；
- `tools/generate_uml.py` —— 可复现的 UML 图生成脚本；
- `third_party/googletest/` —— GoogleTest 1.14.0。

### 10.3 关键代码片段

出口压力控制：

```c
if (deviation >= config->outlet_alarm_pct) {
    evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_ALARM;
} else if (deviation >= config->outlet_warn_pct) {
    evaluation->sensor[GRP_SENSOR_PRESSURE_OUT] = GRP_STATUS_WARNING;
}
```

事件发布与订阅者通知：

```c
static bool engine_emit(GrpEngine *engine, double timestamp_s, GrpEventType type,
                        GrpStatus severity, const char *format, ...)
{
    GrpEvent event;
    /* ... 生成消息文本 ... */
    bool stored = store_event(engine, &event);
    grp_event_bus_publish(engine->bus, &event);
    return stored;
}
```

### 10.4 完整测试清单

测试源代码位于 `tests/test_config.cpp`、`tests/test_classifier.cpp`、
`tests/test_source.cpp`、`tests/test_stats.cpp`、`tests/test_engine.cpp`、
`tests/test_report.cpp`、`tests/test_commands.cpp`。

以下按测试套件列出全部 54 个测试。

- `ConfigTest`（8）：`DefaultsAreValidAndMatchVariant`、`ApplyKnownValues`、
  `RejectsUnknownKeysAndMalformedValues`、`RejectsInvalidThresholdRanges`、
  `LoadsRepositoryConfiguration`、`ReportsFileAndLineForInvalidConfiguration`、
  `RejectsUnknownSectionAndMissingEquals`、`ParsesOptionalBoundsAndComments`。
- `ClassifierTest`（9）：`NormalReadingIsNormalAndSupplied`、
  `InletPressureBoundaries`、`OutletDeviationLevels`、
  `ContaminationThresholdsAreStrict`、`FilterAndRegulatorRules`、
  `SafetyValveTriggersAlarmAndCutsSupply`、`OptionalFlowAndTemperatureBounds`、
  `OverallSeverityIsMaximumOverSensors`、`FormatsValuesWithConfiguredUnits`。
- `SourceTest`（11）：`SimulationNormalProfileStaysNormal`、
  `SimulationWarningProfileProducesWarnings`、`SimulationEmergencyProfileProducesAlarms`、
  `SimulationMixedProfileCoversNormalWarningAlarm`、
  `SimulationUsesConfiguredIntervalAndSeedDeterministically`、`ReadsRepositoryCsv`、
  `RejectsMalformedCsvRecord`、`RejectsMissingAndExtraFields`、
  `HandlesBomCrlfAndEmptyFile`、`FactoryCreatesBothSourceKinds`、`ReportsCreationErrors`。
- `StatsTest`（5）：`EmptyStatisticsAreZero`、
  `AccumulatesMinMaxAverageAndDuration`、`IntegratesFlowWithTrapezoidRule`、
  `NonPositiveIntervalsDoNotContributeVolume`、`ResetClearsAllSeries`。
- `EngineTest`（9）：`NormalReadingPublishesReadingEvent`、
  `ThresholdTransitionsPublishParameterAndStateEvents`、
  `LineSwitchesOnlyCountWorkingReserveTransitions`、
  `InitialReserveIsNotCountedAsObservedSwitch`、
  `FailureAndValveEventsCutAndRestoreGasSupply`、
  `HistoryLimitDropsOldEventsAndCountsThem`、
  `ResetIntervalPreservesCurrentStateAsBaseline`、`RejectsNonFiniteReading`、
  `IntegratesGasVolumeOverTime`。
- `ReportTest`（6）：`WritesSummaryStatisticsAndEvents`、`EmptyReportLooksValid`、
  `SavesToFileAndReportsErrors`、`FileObserverWritesReadingsAndEvents`、
  `ConsoleObserverHonorsReadingFilter`、`ObserverCreationFailsOnBadPath`。
- `CommandsTest`（6）：`RegistersExpectedCommandCount`、
  `ReadAndReportOperateOnApplication`、`ReportSavesFileAndHandlesQuotedPath`、
  `ResetClearsIntervalAndQuitStopsApplication`、`RejectsUnknownAndMalformedCommands`、
  `IgnoresBlankInput`。

### 10.5 任务书原始页面

以下为完成题目 08 时使用的 `variant_08.pdf` 页面。

![任务书第 1 页](requirements/variant_08_page1.png)

*第 1 页：题目说明、目标、形式以及产品要求的开头部分。*

![任务书第 2 页](requirements/variant_08_page2.png)

*第 2 页：产品要求续篇、报告结构要求和评分标准。*

![任务书第 3 页](requirements/variant_08_page3.png)

*第 3 页：评分标准续篇、团队成员贡献评价和折算方式。*

### 10.6 完整代码清单

所有源文件与测试代码的完整清单见 [LISTINGS.md](LISTINGS.md)。

清单包含 `CMakeLists.txt`、`include/grp/*.h`、`src/*.c`、`tests/test_*.cpp`
以及辅助文件 `tests/test_support.h`。
